// font_convert.cpp —— L06 字体写侧：跨格式转换（P5）
#include "termchart/font/transform/font_convert.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "src/font/parse/cff_font.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/ufo_font.hpp"
#include "src/font/parse/woff2_font.hpp"
#include "src/font/parse/woff_font.hpp"
#include "src/font/transform/sfnt_builders.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/ufo_writer.hpp"

namespace termchart::font::transform {
namespace {

namespace parse = termchart::font::parse;
namespace pd = termchart::font::parse::detail;

using parse::CurveContour;
using parse::CurveSegment;
using parse::CurveSegmentKind;
using parse::GlyphCurve;

// 表构建构件的唯一实现来自 sfnt_builders（P6 抽出），此处整批引入保持原调用点不变。
using namespace detail;


// ---------------------------------------------------------------------------
// TrueType → CFF
// ---------------------------------------------------------------------------

Result<std::vector<std::uint8_t>> convert_to_cff(const std::uint8_t* base,
                                                 std::size_t base_size,
                                                 std::uint32_t face_index,
                                                 const std::vector<SfntTable>& src,
                                                 ConvertReport& report) {
    auto ttf_res = parse::TtfFont::load(base, base_size, face_index);
    if (!ttf_res) {
        return Unexpected<ErrorCode>(ttf_res.error());
    }
    parse::TtfFont& ttf = *ttf_res;
    auto reader_res = parse::detail::SfntReader::open(base, base_size, face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const parse::detail::SfntReader reader = *reader_res;
    const std::uint16_t n = ttf.glyph_count();
    if (n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }

    std::vector<GlyphCurve> curves;
    curves.reserve(n);
    for (std::uint16_t g = 0; g < n; ++g) {
        auto cr = ttf.glyph_curve_by_id(g);
        if (!cr) {
            return Unexpected<ErrorCode>(cr.error());
        }
        curves.push_back(std::move(*cr));
    }
    std::vector<std::uint8_t> cff = build_cff_table(curves);
    if (cff.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }

    std::vector<SfntTable> out;
    out.reserve(src.size() + 2);
    for (const SfntTable& t : src) {
        if (t.tag == font_tag("head") || t.tag == font_tag("maxp")) {
            continue;  // 重建
        }
        if (t.tag == font_tag("glyf") || t.tag == font_tag("loca") ||
            is_hinting_or_var_table(t.tag)) {
            report.dropped_tables.push_back(t.tag);
            continue;
        }
        out.push_back(t);
    }
    const std::uint16_t upem =
        static_cast<std::uint16_t>(round_to_long(reader.units_per_em() > 0 ? reader.units_per_em() : 1000.0));
    out.push_back(SfntTable{font_tag("head"),
                            make_head(find_src_table(src, font_tag("head")), upem, GlyphBox{}, 0)});
    out.push_back(SfntTable{font_tag("maxp"), build_maxp_cff(n)});
    out.push_back(SfntTable{font_tag("CFF "), std::move(cff)});
    append_missing_companion_tables(out, src, reader, "Converted");
    auto bytes = write_sfnt(font_tag("OTTO"), out);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    report.target_format = "OpenType-CFF";
    return *bytes;
}

void box_add_point(GlyphBox& box, long x, long y) {
    if (!box.valid) {
        box.xmin = box.xmax = x;
        box.ymin = box.ymax = y;
        box.valid = true;
    } else {
        box.xmin = std::min(box.xmin, x);
        box.xmax = std::max(box.xmax, x);
        box.ymin = std::min(box.ymin, y);
        box.ymax = std::max(box.ymax, y);
    }
}

GlyphBox curves_box(const std::vector<GlyphCurve>& curves) {
    GlyphBox box;
    for (const GlyphCurve& curve : curves) {
        for (const CurveContour& contour : curve.contours) {
            for (const CurveSegment& seg : contour.segments) {
                if (seg.kind == CurveSegmentKind::Move || seg.kind == CurveSegmentKind::Line ||
                    seg.kind == CurveSegmentKind::Quadratic ||
                    seg.kind == CurveSegmentKind::Cubic) {
                    box_add_point(box, round_to_long(seg.x), round_to_long(seg.y));
                }
                if (seg.kind == CurveSegmentKind::Quadratic ||
                    seg.kind == CurveSegmentKind::Cubic) {
                    box_add_point(box, round_to_long(seg.x1), round_to_long(seg.y1));
                }
                if (seg.kind == CurveSegmentKind::Cubic) {
                    box_add_point(box, round_to_long(seg.x2), round_to_long(seg.y2));
                }
            }
        }
    }
    return box;
}

// ---------------------------------------------------------------------------
// CFF → TrueType
// ---------------------------------------------------------------------------

Result<std::vector<std::uint8_t>> convert_to_tt(const std::uint8_t* base, std::size_t base_size,
                                                std::uint32_t face_index,
                                                const std::vector<SfntTable>& src,
                                                ConvertReport& report, double tolerance) {
    auto reader_res = parse::detail::SfntReader::open(base, base_size, face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const parse::detail::SfntReader reader = *reader_res;
    parse::detail::CffBackend backend(reader);
    if (!backend.valid()) {
        return Unexpected<ErrorCode>(backend.last_error());
    }
    const std::uint16_t n = reader.glyph_count();
    if (n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const double tol = (std::isfinite(tolerance) && tolerance > 0.0) ? tolerance : 0.5;
    std::vector<std::vector<GContour>> glyphs;
    glyphs.reserve(n);
    std::uint32_t approx = 0;
    for (std::uint16_t g = 0; g < n; ++g) {
        auto cr = backend.outline_curve(g);
        if (!cr) {
            return Unexpected<ErrorCode>(cr.error());
        }
        bool had_cubic = false;
        std::vector<GContour> gs = glyph_curve_to_glyf(*cr, tol, had_cubic);
        if (had_cubic) {
            ++approx;
        }
        glyphs.push_back(std::move(gs));
    }
    report.approximated_glyphs = approx;
    BuiltGlyf built = build_glyf_tables(glyphs);
    if (built.loca.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    std::vector<SfntTable> out;
    out.reserve(src.size() + 4);
    for (const SfntTable& t : src) {
        if (t.tag == font_tag("head") || t.tag == font_tag("maxp")) {
            continue;  // 重建
        }
        if (t.tag == font_tag("CFF ") || t.tag == font_tag("CFF2") ||
            t.tag == font_tag("VORG") || is_hinting_or_var_table(t.tag)) {
            report.dropped_tables.push_back(t.tag);
            continue;
        }
        out.push_back(t);
    }
    const std::uint16_t upem = static_cast<std::uint16_t>(
        round_to_long(reader.units_per_em() > 0.0 ? reader.units_per_em() : 1000.0));
    out.push_back(SfntTable{
        font_tag("head"),
        make_head(find_src_table(src, font_tag("head")), upem, built.global, 1)});
    out.push_back(SfntTable{font_tag("maxp"),
                            build_maxp_tt(n, built.max_points, built.max_contours)});
    out.push_back(SfntTable{font_tag("glyf"), std::move(built.glyf)});
    out.push_back(SfntTable{font_tag("loca"), std::move(built.loca)});
    append_missing_companion_tables(out, src, reader, "Converted");
    auto bytes = write_sfnt(0x00010000u, out);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    report.target_format = "TrueType";
    return *bytes;
}

// 原格式直通：仅解包容器与重排表，按 writer 默认丢弃 DSIG。
Result<std::vector<std::uint8_t>> passthrough_sfnt(const std::vector<SfntTable>& src,
                                                   std::uint32_t flavor, ConvertReport& report) {
    if (find_src_table(src, font_tag("DSIG")) != nullptr) {
        report.dropped_tables.push_back(font_tag("DSIG"));
    }
    auto bytes = write_sfnt(flavor, src);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    report.target_format = (flavor == font_tag("OTTO")) ? "OpenType-CFF" : "TrueType";
    return *bytes;
}

// 用一组三次曲线重建 CFF 输出（复用于 CFF2 → CFF1 与 UFO → CFF）。
Result<std::vector<std::uint8_t>> assemble_cff_output(const std::vector<GlyphCurve>& curves,
                                                      const std::vector<SfntTable>& src,
                                                      const parse::detail::SfntReader& reader,
                                                      ConvertReport& report) {
    const std::uint16_t n = static_cast<std::uint16_t>(curves.size());
    if (n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::uint8_t> cff = build_cff_table(curves);
    if (cff.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<SfntTable> out;
    out.reserve(src.size() + 2);
    for (const SfntTable& t : src) {
        if (t.tag == font_tag("head") || t.tag == font_tag("maxp")) {
            continue;
        }
        if (t.tag == font_tag("glyf") || t.tag == font_tag("loca") ||
            t.tag == font_tag("CFF2") || is_hinting_or_var_table(t.tag)) {
            report.dropped_tables.push_back(t.tag);
            continue;
        }
        out.push_back(t);
    }
    const std::uint16_t upem = static_cast<std::uint16_t>(
        round_to_long(reader.units_per_em() > 0.0 ? reader.units_per_em() : 1000.0));
    out.push_back(SfntTable{
        font_tag("head"),
        make_head(find_src_table(src, font_tag("head")), upem, GlyphBox{}, 0)});
    out.push_back(SfntTable{font_tag("maxp"), build_maxp_cff(n)});
    out.push_back(SfntTable{font_tag("CFF "), std::move(cff)});
    append_missing_companion_tables(out, src, reader, "Converted");
    auto bytes = write_sfnt(font_tag("OTTO"), out);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    report.target_format = "OpenType-CFF";
    return *bytes;
}

// CFF2 → CFF1：取默认实例曲线重建 CFF 表。
Result<std::vector<std::uint8_t>> convert_cff2_to_cff1(const std::uint8_t* base,
                                                       std::size_t base_size,
                                                       std::uint32_t face_index,
                                                       const std::vector<SfntTable>& src,
                                                       ConvertReport& report) {
    auto reader_res = parse::detail::SfntReader::open(base, base_size, face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const parse::detail::SfntReader reader = *reader_res;
    parse::detail::CffBackend backend(reader);
    if (!backend.valid()) {
        return Unexpected<ErrorCode>(backend.last_error());
    }
    const std::uint16_t n = reader.glyph_count();
    if (n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<GlyphCurve> curves;
    curves.reserve(n);
    for (std::uint16_t g = 0; g < n; ++g) {
        auto cr = backend.outline_curve(g);
        if (!cr) {
            return Unexpected<ErrorCode>(cr.error());
        }
        curves.push_back(std::move(*cr));
    }
    return assemble_cff_output(curves, src, reader, report);
}

}  // namespace

Result<std::vector<std::uint8_t>> convert_font(const std::uint8_t* data, std::size_t size,
                                               const ConvertRequest& request,
                                               ConvertReport* report) noexcept {
    try {
        ConvertReport local;
        ConvertReport& rep = report != nullptr ? *report : local;
        rep = ConvertReport{};
        if (data == nullptr || size < 4) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        const std::uint32_t magic = read_be32(data);
        std::vector<std::uint8_t> unpacked;
        const std::uint8_t* base = data;
        std::size_t base_size = size;
        if (magic == font_tag("wOFF")) {
            auto r = parse::detail::unwoff(data, size);
            if (!r) return Unexpected<ErrorCode>(r.error());
            unpacked = std::move(*r);
            base = unpacked.data();
            base_size = unpacked.size();
            rep.source_format = "WOFF";
        } else if (magic == font_tag("wOF2")) {
            auto r = parse::detail::unwoff2(data, size);
            if (!r) return Unexpected<ErrorCode>(r.error());
            unpacked = std::move(*r);
            base = unpacked.data();
            base_size = unpacked.size();
            rep.source_format = "WOFF2";
        } else if (magic == font_tag("ttcf")) {
            rep.source_format = "TTC";
        } else if (!(magic == 0x00010000u || magic == font_tag("true") ||
                     magic == font_tag("OTTO"))) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }

        auto tables_res = read_tables(base, base_size, request.face_index);
        if (!tables_res) return Unexpected<ErrorCode>(tables_res.error());
        const std::vector<SfntTable> src = std::move(*tables_res);
        auto reader_res = parse::detail::SfntReader::open(base, base_size, request.face_index);
        if (!reader_res) return Unexpected<ErrorCode>(reader_res.error());
        const std::uint32_t flavor = reader_res->flavor();
        const bool is_otto = flavor == font_tag("OTTO");
        if (!is_otto && flavor != 0x00010000u && flavor != font_tag("true")) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        if (rep.source_format.empty()) {
            rep.source_format = is_otto ? "OpenType-CFF" : "TrueType";
        }

        const bool has_glyf = find_src_table(src, font_tag("glyf")) != nullptr &&
                              find_src_table(src, font_tag("loca")) != nullptr;
        const bool has_cff2 = find_src_table(src, font_tag("CFF2")) != nullptr;
        const bool has_cff = find_src_table(src, font_tag("CFF ")) != nullptr;
        // 0=none 1=TrueType 2=CFF1 3=CFF2
        int outline = 0;
        if (is_otto) {
            outline = has_cff2 ? 3 : (has_cff ? 2 : 0);
        } else {
            outline = has_glyf ? 1 : 0;
        }
        if (outline == 0) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }

        if (request.target == OutlineFormat::Auto) {
            return passthrough_sfnt(src, flavor, rep);
        }
        if (request.target == OutlineFormat::TrueType) {
            if (outline == 1) return passthrough_sfnt(src, flavor, rep);
            return convert_to_tt(base, base_size, request.face_index, src, rep,
                                 request.cubic_tolerance);
        }
        // target == OutlineFormat::Cff
        if (outline == 2) return passthrough_sfnt(src, flavor, rep);
        if (outline == 3) return convert_cff2_to_cff1(base, base_size, request.face_index, src, rep);
        return convert_to_cff(base, base_size, request.face_index, src, rep);
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> convert_ufo_to_sfnt(const std::filesystem::path& directory,
                                                      const ConvertRequest& request,
                                                      ConvertReport* report) noexcept {
    try {
        ConvertReport local;
        ConvertReport& rep = report != nullptr ? *report : local;
        rep = ConvertReport{};
        parse::detail::UfoBackend ufo(directory);
        if (!ufo.valid()) {
            ErrorCode ec = ufo.last_error();
            if (ec == ErrorCode::Ok) ec = ErrorCode::IoError;
            return Unexpected<ErrorCode>(ec);
        }
        const std::uint16_t n = ufo.glyph_count();
        if (n == 0) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        rep.source_format = "UFO";

        std::vector<GlyphCurve> curves;
        curves.reserve(n);
        for (std::uint16_t g = 0; g < n; ++g) {
            auto cr = ufo.outline_curve(g);
            if (!cr) return Unexpected<ErrorCode>(cr.error());
            curves.push_back(std::move(*cr));
        }

        const double upem_d = ufo.units_per_em() > 0.0 ? ufo.units_per_em() : 1000.0;
        const std::uint16_t upem = static_cast<std::uint16_t>(round_to_long(upem_d));
        const double asc = ufo.ascender_units();
        const double desc = ufo.descender_units();
        const std::string family = ufo.family_name();

        std::vector<std::uint16_t> advances(n, 0);
        std::uint32_t adv_sum = 0;
        std::uint16_t adv_max = 0;
        for (std::uint16_t g = 0; g < n; ++g) {
            const std::uint16_t aw = ufo.advance_units(g);
            advances[g] = aw;
            adv_sum += aw;
            adv_max = std::max(adv_max, aw);
        }
        const std::uint16_t x_avg = n > 0 ? static_cast<std::uint16_t>(adv_sum / n) : 500;

        std::vector<std::pair<char32_t, std::uint16_t>> pairs;
        pairs.reserve(ufo.cmap_map().size());
        for (const auto& [cp, gid] : ufo.cmap_map()) pairs.emplace_back(cp, gid);
        std::sort(pairs.begin(), pairs.end());
        const std::uint32_t first_cp =
            pairs.empty() ? 0u : static_cast<std::uint32_t>(pairs.front().first);
        const std::uint32_t last_cp =
            pairs.empty() ? 0u : static_cast<std::uint32_t>(pairs.back().first);

        std::vector<SfntTable> out;
        out.push_back(SfntTable{font_tag("cmap"), build_cmap_table(pairs)});
        out.push_back(SfntTable{font_tag("name"), build_name_table(family)});
        out.push_back(SfntTable{font_tag("OS/2"), build_os2_table(x_avg, asc, desc, first_cp, last_cp)});
        out.push_back(SfntTable{font_tag("post"), build_post_v3()});

        const OutlineFormat target =
            request.target == OutlineFormat::Auto ? OutlineFormat::TrueType : request.target;
        if (target == OutlineFormat::Cff) {
            const GlyphBox box = curves_box(curves);
            std::vector<std::uint8_t> cff = build_cff_table(curves);
            if (cff.empty()) return Unexpected<ErrorCode>(ErrorCode::ParseError);
            out.push_back(SfntTable{font_tag("head"), build_head(upem, box, 0)});
            out.push_back(SfntTable{font_tag("hhea"),
                                    build_hhea(asc, desc, 0, adv_max, 0, 0, 0, n)});
            out.push_back(SfntTable{font_tag("hmtx"),
                                    build_hmtx(advances, std::vector<long>(n, 0))});
            out.push_back(SfntTable{font_tag("maxp"), build_maxp_cff(n)});
            out.push_back(SfntTable{font_tag("CFF "), std::move(cff)});
            auto bytes = write_sfnt(font_tag("OTTO"), out);
            if (!bytes) return Unexpected<ErrorCode>(bytes.error());
            rep.target_format = "OpenType-CFF";
            return *bytes;
        }

        const double tol =
            (std::isfinite(request.cubic_tolerance) && request.cubic_tolerance > 0.0)
                ? request.cubic_tolerance
                : 0.5;
        std::vector<std::vector<GContour>> glyphs;
        glyphs.reserve(n);
        std::uint32_t approx = 0;
        for (const GlyphCurve& c : curves) {
            bool had_cubic = false;
            std::vector<GContour> gs = glyph_curve_to_glyf(c, tol, had_cubic);
            if (had_cubic) ++approx;
            glyphs.push_back(std::move(gs));
        }
        rep.approximated_glyphs = approx;
        BuiltGlyf built = build_glyf_tables(glyphs);
        if (built.loca.empty()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);

        std::vector<long> lsbs(n, 0);
        long min_lsb = 0;
        long min_rsb = 0;
        long x_max_extent = 0;
        for (std::uint16_t g = 0; g < n; ++g) {
            long lsb = 0;
            long extent = 0;
            long rsb = static_cast<long>(advances[g]);
            if (built.boxes[g].valid) {
                lsb = built.boxes[g].xmin;
                extent = built.boxes[g].xmax;
                rsb = static_cast<long>(advances[g]) - built.boxes[g].xmax;
            }
            lsbs[g] = lsb;
            if (g == 0) {
                min_lsb = lsb;
                min_rsb = rsb;
                x_max_extent = extent;
            } else {
                min_lsb = std::min(min_lsb, lsb);
                min_rsb = std::min(min_rsb, rsb);
                x_max_extent = std::max(x_max_extent, extent);
            }
        }

        out.push_back(SfntTable{font_tag("head"), build_head(upem, built.global, 1)});
        out.push_back(SfntTable{font_tag("hhea"), build_hhea(asc, desc, 0, adv_max, min_lsb,
                                                             min_rsb, x_max_extent, n)});
        out.push_back(SfntTable{font_tag("hmtx"), build_hmtx(advances, lsbs)});
        out.push_back(SfntTable{font_tag("maxp"),
                                build_maxp_tt(n, built.max_points, built.max_contours)});
        out.push_back(SfntTable{font_tag("glyf"), std::move(built.glyf)});
        out.push_back(SfntTable{font_tag("loca"), std::move(built.loca)});
        auto bytes = write_sfnt(0x00010000u, out);
        if (!bytes) return Unexpected<ErrorCode>(bytes.error());
        rep.target_format = "TrueType";
        return *bytes;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

// ---------------------------------------------------------------------------
// sfnt → UFO 写回（P5）
// ---------------------------------------------------------------------------

namespace {

inline std::uint16_t read_be16_at(const std::uint8_t* p) {
    return static_cast<std::uint16_t>((static_cast<std::uint32_t>(p[0]) << 8) |
                                      static_cast<std::uint32_t>(p[1]));
}

std::string decode_utf16be(const std::uint8_t* p, std::size_t n) {
    std::string out;
    out.reserve(n / 2);
    auto push_cp = [&out](std::uint32_t u) {
        if (u < 0x80u) {
            out.push_back(static_cast<char>(u));
        } else if (u < 0x800u) {
            out.push_back(static_cast<char>(0xC0u | (u >> 6)));
            out.push_back(static_cast<char>(0x80u | (u & 0x3Fu)));
        } else if (u < 0x10000u) {
            out.push_back(static_cast<char>(0xE0u | (u >> 12)));
            out.push_back(static_cast<char>(0x80u | ((u >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (u & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (u >> 18)));
            out.push_back(static_cast<char>(0x80u | ((u >> 12) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((u >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (u & 0x3Fu)));
        }
    };
    for (std::size_t i = 0; i + 1 < n; i += 2) {
        std::uint32_t u = (static_cast<std::uint32_t>(p[i]) << 8) | p[i + 1];
        if (u >= 0xD800u && u <= 0xDBFFu && i + 3 < n) {
            const std::uint32_t lo =
                (static_cast<std::uint32_t>(p[i + 2]) << 8) | p[i + 3];
            if (lo >= 0xDC00u && lo <= 0xDFFFu) {
                u = 0x10000u + ((u - 0xD800u) << 10) + (lo - 0xDC00u);
                i += 2;
            }
        }
        if (u >= 0xD800u && u <= 0xDFFFu) continue;  // 孤立代理项丢弃
        push_cp(u);
    }
    return out;
}

// name 表读取 familyName（nameID 1 优先，其次 typographic family 16）。
std::string read_family_name(const std::vector<SfntTable>& src) {
    const SfntTable* t = find_src_table(src, font_tag("name"));
    if (t == nullptr || t->data.size() < 6) return {};
    const std::uint8_t* d = t->data.data();
    const std::uint16_t record_count = read_be16_at(d + 2);
    const std::uint16_t string_offset = read_be16_at(d + 4);
    const std::size_t record_base = 6;
    if (record_base + static_cast<std::size_t>(record_count) * 12 > t->data.size()) return {};
    if (string_offset > t->data.size()) return {};
    int best_score = -1;
    std::string best;
    for (std::size_t i = 0; i < record_count; ++i) {
        const std::uint8_t* r = d + record_base + i * 12;
        const std::uint16_t platform = read_be16_at(r);
        const std::uint16_t encoding = read_be16_at(r + 2);
        const std::uint16_t language = read_be16_at(r + 4);
        const std::uint16_t name_id = read_be16_at(r + 6);
        const std::uint16_t length = read_be16_at(r + 8);
        const std::uint16_t offset = read_be16_at(r + 10);
        int score = -1;
        if (name_id == 1) {
            score = 1000;
        } else if (name_id == 16) {
            score = 500;
        } else {
            continue;
        }
        bool utf16 = false;
        if (platform == 3 && (encoding == 1 || encoding == 10)) {
            score += 100;
            if (language == 0x0409) score += 50;
            utf16 = true;
        } else if (platform == 0) {
            score += 80;
            utf16 = true;
        } else if (platform == 1 && encoding == 0) {
            score += 60;
            utf16 = false;
        } else {
            continue;
        }
        const std::size_t start = static_cast<std::size_t>(string_offset) + offset;
        if (start + length > t->data.size()) continue;
        std::string value;
        if (utf16) {
            value = decode_utf16be(d + start, length);
        } else {
            value.assign(reinterpret_cast<const char*>(d + start), length);
            for (char& c : value) {
                const unsigned char u = static_cast<unsigned char>(c);
                if (u < 0x20 || u >= 0x7F) c = '_';
            }
            while (!value.empty() && (value.back() == ' ' || value.back() == '_')) value.pop_back();
        }
        if (value.empty()) continue;
        if (score > best_score) {
            best_score = score;
            best = std::move(value);
        }
    }
    return best;
}

const char* mac_glyph_name(std::size_t idx) {
    static const char* const kNames[258] = {
        ".notdef", ".null", "nonmarkingreturn", "space", "exclam", "quotedbl", "numbersign",
        "dollar", "percent", "ampersand", "quotesingle", "parenleft", "parenright", "asterisk",
        "plus", "comma", "hyphen", "period", "slash", "zero", "one", "two", "three", "four",
        "five", "six", "seven", "eight", "nine", "colon", "semicolon", "less", "equal",
        "greater", "question", "at", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K",
        "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
        "bracketleft", "backslash", "bracketright", "asciicircum", "underscore", "grave", "a",
        "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r",
        "s", "t", "u", "v", "w", "x", "y", "z", "braceleft", "bar", "braceright", "asciitilde",
        "Adieresis", "Aring", "Ccedilla", "Eacute", "Ntilde", "Odieresis", "Udieresis",
        "aacute", "agrave", "acircumflex", "adieresis", "atilde", "aring", "ccedilla",
        "eacute", "egrave", "ecircumflex", "edieresis", "iacute", "igrave", "icircumflex",
        "idieresis", "ntilde", "oacute", "ograve", "ocircumflex", "odieresis", "otilde",
        "uacute", "ugrave", "ucircumflex", "udieresis", "dagger", "degree", "cent", "sterling",
        "section", "bullet", "paragraph", "germandbls", "registered", "copyright", "trademark",
        "acute", "dieresis", "notequal", "AE", "Oslash", "infinity", "plusminus", "lessequal",
        "greaterequal", "yen", "mu", "partialdiff", "summation", "product", "pi", "integral",
        "ordfeminine", "ordmasculine", "Omega", "ae", "oslash", "questiondown", "exclamdown",
        "logicalnot", "radical", "florin", "approxequal", "Delta", "guillemotleft",
        "guillemotright", "ellipsis", "nonbreakingspace", "Agrave", "Atilde", "Otilde", "OE",
        "oe", "endash", "emdash", "quotedblleft", "quotedblright", "quoteleft", "quoteright",
        "divide", "lozenge", "ydieresis", "Ydieresis", "fraction", "currency", "guilsinglleft",
        "guilsinglright", "fi", "fl", "daggerdbl", "periodcentered", "quotesinglbase",
        "quotedblbase", "perthousand", "Acircumflex", "Ecircumflex", "Aacute", "Edieresis",
        "Egrave", "Iacute", "Icircumflex", "Idieresis", "Igrave", "Oacute", "Ocircumflex",
        "apple", "Ograve", "Uacute", "Ucircumflex", "Ugrave", "dotlessi", "circumflex", "tilde",
        "macron", "breve", "dotaccent", "ring", "cedilla", "hungarumlaut", "ogonek", "caron",
        "Lslash", "lslash", "Scaron", "scaron", "Zcaron", "zcaron", "brokenbar", "Eth", "eth",
        "Yacute", "yacute", "Thorn", "thorn", "minus", "multiply", "onesuperior", "twosuperior",
        "threesuperior", "onehalf", "onequarter", "threequarters", "franc", "Gbreve", "gbreve",
        "Idotaccent", "Scedilla", "scedilla", "Cacute", "cacute", "Ccaron", "ccaron", "dcroat"};
    if (idx >= 258) return "";
    return kNames[idx];
}

// post format 2 自定义字形名；无 post/format 3 或损坏时返回空的名字表。
std::vector<std::string> read_post_glyph_names(const std::vector<SfntTable>& src,
                                               std::size_t count) {
    std::vector<std::string> names(count);
    const SfntTable* t = find_src_table(src, font_tag("post"));
    if (t == nullptr || t->data.size() < 34) return names;
    const std::uint8_t* d = t->data.data();
    if (read_be32(d) != 0x00020000u) return names;
    const std::size_t num = read_be16_at(d + 32);
    if (34 + num * 2 > t->data.size()) return names;
    std::vector<std::string> custom;
    std::size_t p = 34 + num * 2;
    while (p < t->data.size()) {
        const std::size_t len = d[p++];
        if (p + len > t->data.size()) break;
        std::string s(reinterpret_cast<const char*>(d + p), len);
        p += len;
        for (char& c : s) {
            const unsigned char u = static_cast<unsigned char>(c);
            const bool bad = u <= 0x20 || u >= 0x7F || c == '(' || c == ')' || c == '/' ||
                             c == '%' || c == '<' || c == '>' || c == '[' || c == ']' ||
                             c == '{' || c == '}';
            if (bad) c = '_';
        }
        custom.push_back(std::move(s));
    }
    const std::size_t limit = std::min(count, num);
    for (std::size_t g = 0; g < limit; ++g) {
        const std::size_t idx = read_be16_at(d + 34 + g * 2);
        if (idx < 258) {
            names[g] = mac_glyph_name(idx);
        } else if (idx - 258 < custom.size()) {
            names[g] = custom[idx - 258];
        }
    }
    return names;
}

}  // namespace

Status convert_font_to_ufo(const std::uint8_t* data, std::size_t size,
                           const std::filesystem::path& directory, const ConvertRequest& request,
                           ConvertReport* report) noexcept {
    try {
        ConvertReport local;
        ConvertReport& rep = report != nullptr ? *report : local;
        rep = ConvertReport{};
        if (data == nullptr || size < 4) return ErrorCode::Unsupported;
        const std::uint32_t magic = read_be32(data);
        std::vector<std::uint8_t> unpacked;
        const std::uint8_t* base = data;
        std::size_t base_size = size;
        if (magic == font_tag("wOFF")) {
            auto r = parse::detail::unwoff(data, size);
            if (!r) return r.error();
            unpacked = std::move(*r);
            base = unpacked.data();
            base_size = unpacked.size();
            rep.source_format = "WOFF";
        } else if (magic == font_tag("wOF2")) {
            auto r = parse::detail::unwoff2(data, size);
            if (!r) return r.error();
            unpacked = std::move(*r);
            base = unpacked.data();
            base_size = unpacked.size();
            rep.source_format = "WOFF2";
        } else if (magic == font_tag("ttcf")) {
            rep.source_format = "TTC";
        } else if (!(magic == 0x00010000u || magic == font_tag("true") ||
                     magic == font_tag("OTTO"))) {
            return ErrorCode::Unsupported;
        }

        auto tables_res = read_tables(base, base_size, request.face_index);
        if (!tables_res) return tables_res.error();
        const std::vector<SfntTable> src = std::move(*tables_res);
        auto reader_res = parse::detail::SfntReader::open(base, base_size, request.face_index);
        if (!reader_res) return reader_res.error();
        const parse::detail::SfntReader& reader = *reader_res;
        const std::uint32_t flavor = reader.flavor();
        const bool is_otto = flavor == font_tag("OTTO");
        if (!is_otto && flavor != 0x00010000u && flavor != font_tag("true")) {
            return ErrorCode::Unsupported;
        }
        if (rep.source_format.empty()) {
            rep.source_format = is_otto ? "OpenType-CFF" : "TrueType";
        }

        const bool has_glyf = find_src_table(src, font_tag("glyf")) != nullptr &&
                              find_src_table(src, font_tag("loca")) != nullptr;
        const bool has_cff2 = find_src_table(src, font_tag("CFF2")) != nullptr;
        const bool has_cff = find_src_table(src, font_tag("CFF ")) != nullptr;
        int outline = 0;  // 0=none 1=TrueType 2=CFF1 3=CFF2
        if (is_otto) {
            outline = has_cff2 ? 3 : (has_cff ? 2 : 0);
        } else {
            outline = has_glyf ? 1 : 0;
        }
        if (outline == 0) return ErrorCode::Unsupported;

        const std::uint16_t n = reader.glyph_count();
        if (n == 0) return ErrorCode::ParseError;
        std::vector<GlyphCurve> curves;
        curves.reserve(n);
        if (outline == 1) {
            auto ttf_res = parse::TtfFont::load(base, base_size, request.face_index);
            if (!ttf_res) return ttf_res.error();
            for (std::uint16_t g = 0; g < n; ++g) {
                auto cr = ttf_res->glyph_curve_by_id(g);
                if (!cr) return cr.error();
                curves.push_back(std::move(*cr));
            }
        } else {
            parse::detail::CffBackend backend(reader);
            if (!backend.valid()) {
                const ErrorCode ec = backend.last_error();
                return ec == ErrorCode::Ok ? ErrorCode::ParseError : ec;
            }
            for (std::uint16_t g = 0; g < n; ++g) {
                auto cr = backend.outline_curve(g);
                if (!cr) return cr.error();
                curves.push_back(std::move(*cr));
            }
        }

        // 字体度量：度量以 em 归一化存储，乘回 upem 得字体单位。
        const double upem = reader.units_per_em() > 0.0 ? reader.units_per_em() : 1000.0;
        const parse::TtfMetrics m = reader.metrics();
        double ascender = m.ascent * upem;
        double descender = m.descent * upem;
        if (!std::isfinite(ascender) || !std::isfinite(descender) ||
            (ascender == 0.0 && descender == 0.0)) {
            ascender = 0.8 * upem;
            descender = -0.2 * upem;
        }

        // 码点反向映射（支持一个字形对多码点）。
        std::vector<std::vector<char32_t>> unicodes(n);
        for (const auto& [cp, gid] : reader.cmap_map()) {
            if (gid < n && cp <= 0x10FFFFu) {
                unicodes[gid].push_back(static_cast<char32_t>(cp));
            }
        }
        for (std::vector<char32_t>& list : unicodes) {
            std::sort(list.begin(), list.end());
            list.erase(std::unique(list.begin(), list.end()), list.end());
        }

        // 字形名：post v2 名字优先，其次 uniXXXX / uXXXXX，再次 glyphNNNNN。
        std::vector<std::string> post_names = read_post_glyph_names(src, n);
        std::vector<UfoGlyphData> glyphs;
        glyphs.reserve(n);
        std::unordered_set<std::string> used_names;
        for (std::uint16_t g = 0; g < n; ++g) {
            std::string name;
            if (g == 0) {
                name = ".notdef";
            } else if (g < post_names.size() && !post_names[g].empty()) {
                name = post_names[g];
            } else if (!unicodes[g].empty()) {
                char buf[16];
                const char32_t cp = unicodes[g].front();
                if (cp <= 0xFFFFu) {
                    std::snprintf(buf, sizeof(buf), "uni%04X", static_cast<unsigned>(cp));
                } else {
                    std::snprintf(buf, sizeof(buf), "u%05X", static_cast<unsigned>(cp));
                }
                name = buf;
            } else {
                char buf[16];
                std::snprintf(buf, sizeof(buf), "glyph%05u", static_cast<unsigned>(g));
                name = buf;
            }
            const std::string base_name = name;
            int suffix = 1;
            while (!used_names.insert(name).second) {
                name = base_name + "." + std::to_string(suffix++);
            }
            UfoGlyphData gd;
            gd.name = std::move(name);
            gd.unicodes = std::move(unicodes[g]);
            gd.advance = static_cast<double>(reader.advance_units(g));
            gd.outline = std::move(curves[g]);
            glyphs.push_back(std::move(gd));
        }

        UfoFontInfo info;
        info.units_per_em = upem;
        info.ascender = ascender;
        info.descender = descender;
        const std::string family = read_family_name(src);
        info.family_name = family.empty() ? "Converted" : family;
        info.format_version = 3;
        rep.target_format = "UFO";

        const Status st = write_ufo(directory, info, glyphs);
        if (st != ErrorCode::Ok) return st;
        return ErrorCode::Ok;
    } catch (...) {
        return ErrorCode::ParseError;
    }
}

}  // namespace termchart::font::transform
