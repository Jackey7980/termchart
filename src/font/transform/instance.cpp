// instance.cpp —— L06 字体写侧：可变字体静态实例固化（P6）
//
// glyf 路径：LoadOptions.variations 加载（gvar 简单/复合 + HVAR 由读侧真源施加）
// → 保留曲线通道 → 重建 glyf/loca/head/maxp/hmtx；CFF2 路径：CffBackend blend
// → 重建 CFF1。全部可变表与 hinting 表丢弃并入报告。
#include "termchart/font/transform/instance.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "src/font/parse/cff_font.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/variation_font.hpp"
#include "src/font/transform/sfnt_builders.hpp"
#include "termchart/font/parse/glyph_curve.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"

namespace termchart::font::transform {

namespace {

using detail::build_cff_table;
using detail::build_glyf_tables;
using detail::build_hmtx;
using detail::build_maxp_cff;
using detail::build_maxp_tt;
using detail::build_name_table;
using detail::find_src_table;
using detail::glyph_curve_to_glyf;
using detail::GlyphBox;
using detail::is_hinting_or_var_table;
using detail::kFlavorOtto;
using detail::kFlavorTrueType;
using detail::make_head;

namespace parse = termchart::font::parse;
namespace pd = parse::detail;

/// 校验 coords 与 fvar 轴一一对应；pinned 按输入顺序回填。
[[nodiscard]] ErrorCode check_coords(const std::vector<pd::VarAxis>& axes,
                                     const parse::VariationCoords& coords,
                                     std::vector<std::uint32_t>& pinned) noexcept {
    for (const auto& [tag, value] : coords) {
        const bool known =
            std::any_of(axes.begin(), axes.end(),
                        [tag](const pd::VarAxis& a) { return a.tag == tag; });
        if (!known) {
            return ErrorCode::InvalidArgument;  // 多轴
        }
        if (!std::isfinite(value)) {
            return ErrorCode::InvalidArgument;
        }
        pinned.push_back(tag);
    }
    for (const pd::VarAxis& a : axes) {
        const bool pinned_axis =
            std::any_of(coords.begin(), coords.end(),
                        [&a](const auto& c) { return c.first == a.tag; });
        if (!pinned_axis) {
            return ErrorCode::InvalidArgument;  // 缺轴
        }
    }
    return ErrorCode::Ok;
}

/// CFF 路径：从保留曲线取 xMin 作为 lsb（曲线为字体单位、y 向上）。
[[nodiscard]] long curve_xmin(const parse::GlyphCurve& curve) noexcept {
    long xmin = 0;
    bool first = true;
    for (const parse::CurveContour& c : curve.contours) {
        for (const parse::CurveSegment& s : c.segments) {
            const double xs[] = {s.x, s.x1, s.x2};
            for (const double x : xs) {
                if (!std::isfinite(x)) {
                    continue;
                }
                const long v = detail::round_to_long(x);
                if (first || v < xmin) {
                    xmin = v;
                    first = false;
                }
            }
        }
    }
    return first ? 0 : xmin;
}

/// 把 reader 中除重建表之外的表拷贝进输出；被替换/丢弃的进 dropped 列表。
/// glyf 路径重建 head/maxp/hmtx/glyf/loca（重建表不进 dropped）；CFF 路径重建
/// head/maxp/hmtx 并丢弃 CFF/CFF2/VORG（进 dropped）。name 被替换时跳过。
void copy_source_tables(const pd::SfntReader& reader, std::vector<SfntTable>& out,
                        std::vector<std::uint32_t>& dropped, bool keep_name,
                        bool cff_path) noexcept {
    for (const std::uint32_t tag : reader.tags()) {
        if (tag == font_tag("head") || tag == font_tag("maxp") ||
            tag == font_tag("hmtx")) {
            continue;  // 一律重建，不计入 dropped
        }
        if (cff_path && (tag == font_tag("CFF ") || tag == font_tag("CFF2") ||
                         tag == font_tag("VORG"))) {
            dropped.push_back(tag);
            continue;
        }
        if (!cff_path && (tag == font_tag("glyf") || tag == font_tag("loca"))) {
            continue;  // 重建，不计入 dropped
        }
        if (is_hinting_or_var_table(tag) || (tag == font_tag("name") && !keep_name)) {
            dropped.push_back(tag);
            continue;
        }
        const auto view = reader.table(tag);
        if (!view.valid()) {
            continue;
        }
        out.push_back(SfntTable{tag, std::vector<std::uint8_t>(view.data, view.data + view.length)});
    }
}

}  // namespace

Result<std::vector<std::uint8_t>> instantiate_font(const std::uint8_t* data, std::size_t size,
                                                   const InstanceRequest& request,
                                                   InstanceReport* report) noexcept {
    if ((data == nullptr && size != 0) || size == 0) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    const parse::LoadOptions load_options{request.face_index, request.variations};
    auto reader_res = pd::SfntReader::open(data, size, request.face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const pd::SfntReader& reader = *reader_res;
    auto variation = pd::VariationStore::load(reader, load_options);
    if (!variation) {
        return Unexpected<ErrorCode>(variation.error());
    }
    if (!variation->variable()) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);  // 非可变字体
    }
    std::vector<std::uint32_t> pinned;
    if (const ErrorCode ec = check_coords(variation->axes(), request.variations, pinned);
        ec != ErrorCode::Ok) {
        return Unexpected<ErrorCode>(ec);
    }
    if (!request.family_name.empty()) {
        bool utf_ok = true;
        static_cast<void>(detail::to_utf16be_strict(request.family_name, utf_ok));
        if (!utf_ok) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
    }

    std::vector<std::uint32_t> dropped;
    std::string source_format;
    std::vector<SfntTable> out;
    std::uint32_t out_flavor = kFlavorTrueType;

    const bool has_glyf = reader.table(font_tag("glyf")).valid();
    const bool has_cff2 = reader.table(font_tag("CFF2")).valid();
    const double upem_d = reader.units_per_em() > 0.0 ? reader.units_per_em() : 1000.0;
    const auto upem_l = detail::round_to_long(upem_d);
    const std::uint16_t upem = static_cast<std::uint16_t>(
        upem_l < 16 ? 1000 : (upem_l > 16384 ? 16384 : upem_l));
    const std::uint16_t n = reader.glyph_count();

    if (has_glyf) {
        source_format = "TrueType-glyf";
        auto ttf_res = parse::TtfFont::load(data, size, load_options);
        if (!ttf_res) {
            return Unexpected<ErrorCode>(ttf_res.error());
        }
        const parse::TtfFont& ttf = *ttf_res;
        if (n == 0) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        std::vector<std::vector<detail::GContour>> glyphs;
        glyphs.reserve(n);
        for (std::uint16_t g = 0; g < n; ++g) {
            auto cr = ttf.glyph_curve_by_id(g);
            if (!cr) {
                return Unexpected<ErrorCode>(cr.error());
            }
            bool approx = false;
            glyphs.push_back(glyph_curve_to_glyf(*cr, 0.5, approx));
        }
        detail::BuiltGlyf built = build_glyf_tables(glyphs);
        if (built.loca.empty()) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }
        copy_source_tables(reader, out, dropped, /*keep_name=*/request.family_name.empty(),
                           /*cff_path=*/false);
        std::vector<std::uint16_t> advances;
        std::vector<long> lsbs;
        advances.reserve(n);
        lsbs.reserve(n);
        for (std::uint16_t g = 0; g < n; ++g) {
            advances.push_back(ttf.advance_units(g));  // 已含 HVAR / phantom 增量
            lsbs.push_back(built.boxes[g].valid ? built.boxes[g].xmin : 0);
        }
        SfntTable src_head{};
        src_head.tag = font_tag("head");
        if (const auto view = reader.table(font_tag("head")); view.valid()) {
            src_head.data.assign(view.data, view.data + view.length);
        }
        out.push_back(SfntTable{font_tag("head"),
                                make_head(src_head.data.empty() ? nullptr : &src_head, upem,
                                          built.global, 1)});
        out.push_back(
            SfntTable{font_tag("maxp"),
                      build_maxp_tt(n, built.max_points, built.max_contours)});
        out.push_back(SfntTable{font_tag("hmtx"), build_hmtx(advances, lsbs)});
        out.push_back(SfntTable{font_tag("glyf"), std::move(built.glyf)});
        out.push_back(SfntTable{font_tag("loca"), std::move(built.loca)});
        if (!request.family_name.empty()) {
            out.push_back(SfntTable{font_tag("name"), build_name_table(request.family_name)});
        }
        out_flavor = kFlavorTrueType;
    } else if (has_cff2) {
        source_format = "OpenType-CFF2";
        pd::CffBackend backend(reader, load_options);
        if (!backend.valid()) {
            return Unexpected<ErrorCode>(backend.last_error());
        }
        if (n == 0) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        std::vector<parse::GlyphCurve> curves;
        curves.reserve(n);
        for (std::uint16_t g = 0; g < n; ++g) {
            auto cr = backend.outline_curve(g);
            if (!cr) {
                return Unexpected<ErrorCode>(cr.error());
            }
            curves.push_back(std::move(*cr));
        }
        std::vector<std::uint8_t> cff = build_cff_table(curves);
        if (cff.empty()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        copy_source_tables(reader, out, dropped, /*keep_name=*/request.family_name.empty(),
                           /*cff_path=*/true);
        std::vector<std::uint16_t> advances;
        std::vector<long> lsbs;
        advances.reserve(n);
        lsbs.reserve(n);
        for (std::uint16_t g = 0; g < n; ++g) {
            // hmtx 原始值 + HVAR 增量（VariationStore 已按 coords 就绪）。
            const double adv =
                static_cast<double>(reader.advance_units(g)) + variation->advance_delta(g);
            const long clamped =
                adv < 0.0 ? 0 : (adv > 65535.0 ? 65535 : detail::round_to_long(adv));
            advances.push_back(static_cast<std::uint16_t>(clamped));
            lsbs.push_back(curve_xmin(curves[g]));
        }
        SfntTable src_head{};
        src_head.tag = font_tag("head");
        if (const auto view = reader.table(font_tag("head")); view.valid()) {
            src_head.data.assign(view.data, view.data + view.length);
        }
        out.push_back(SfntTable{font_tag("head"),
                                make_head(src_head.data.empty() ? nullptr : &src_head, upem,
                                          GlyphBox{}, 0)});
        out.push_back(SfntTable{font_tag("maxp"), build_maxp_cff(n)});
        out.push_back(SfntTable{font_tag("CFF "), std::move(cff)});
        out.push_back(SfntTable{font_tag("hmtx"), build_hmtx(advances, lsbs)});
        if (!request.family_name.empty()) {
            out.push_back(SfntTable{font_tag("name"), build_name_table(request.family_name)});
        }
        out_flavor = kFlavorOtto;
    } else {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);  // 既无 glyf 也无 CFF2
    }

    auto bytes = write_sfnt(out_flavor, out);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    if (report != nullptr) {
        report->source_format = std::move(source_format);
        report->pinned_axes = std::move(pinned);
        report->dropped_tables = std::move(dropped);
        report->approximated_glyphs = 0;
    }
    return *bytes;
}

}  // namespace termchart::font::transform
