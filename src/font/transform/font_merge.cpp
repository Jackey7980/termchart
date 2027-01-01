// font_merge.cpp —— L06 字体写侧：glyf 字体合并（P6）
//
// 字形号顺序拼接 + 复合分量重定基 + cmap 碰撞策略 + 度量表重建。
// 简单字形原始字节原样拷贝；解析复用 SfntReader 唯一真源，打包复用 sfnt_writer。
#include "termchart/font/transform/font_merge.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/transform/sfnt_builders.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"

namespace termchart::font::transform {

namespace {

using detail::build_hhea;
using detail::build_hmtx;
using detail::build_maxp_tt;
using detail::build_name_table;
using detail::build_post_v3;
using detail::encode_cmap_format12;
using detail::encode_cmap_format4;
using detail::GlyphBox;
using detail::make_head;
using detail::merge_box;
using detail::put16;
using detail::put32;
using detail::read_be16;
using detail::read_be32;

namespace parse = termchart::font::parse;

constexpr std::uint32_t kFlavorTrueType = detail::kFlavorTrueType;
constexpr std::uint32_t kFlavorApple = 0x74727565u;  // 'true'

constexpr std::size_t kMaxInputs = 64;

/// 保留（重建或原样继承）的表集合；其余全部丢弃并入报告。
bool is_kept_tag(std::uint32_t tag) noexcept {
    return tag == font_tag("cmap") || tag == font_tag("glyf") || tag == font_tag("loca") ||
           tag == font_tag("head") || tag == font_tag("maxp") || tag == font_tag("hhea") ||
           tag == font_tag("hmtx") || tag == font_tag("OS/2") || tag == font_tag("name") ||
           tag == font_tag("post");
}

/// 一个输入 face 的合并视图（源表字节全部拷贝自持，reader 生命周期无关）。
struct FaceSource {
    std::size_t glyph_count = 0;
    std::uint16_t upem = 0;
    double metrics_ascent = 0.0;
    double metrics_descent = 0.0;
    double metrics_line_gap = 0.0;
    std::uint16_t max_points = 0;
    std::uint16_t max_contours = 0;
    std::vector<std::uint16_t> advances{};
    std::map<std::uint32_t, std::uint16_t> cmap{};
    std::vector<std::vector<std::uint8_t>> glyph_bytes{};
    std::vector<GlyphBox> boxes{};
    std::vector<std::uint8_t> head{};
    std::vector<std::uint8_t> hhea{};
    std::vector<std::uint8_t> os2{};
    std::vector<std::uint8_t> name{};
};

/// 从 reader 拷贝一张表；缺失返回空。
[[nodiscard]] std::vector<std::uint8_t> copy_table(const parse::detail::SfntReader& reader,
                                                   std::uint32_t tag) {
    const auto view = reader.table(tag);
    if (!view.valid()) {
        return {};
    }
    return std::vector<std::uint8_t>(view.data, view.data + view.length);
}

/// 解析 loca 与逐字形原始字节（4 字节对齐前）；复合字形在此不做重定基。
[[nodiscard]] ErrorCode collect_glyph_bytes(const parse::detail::SfntReader& reader,
                                            FaceSource& out) noexcept {
    const auto glyf = reader.table(font_tag("glyf"));
    const auto loca = reader.table(font_tag("loca"));
    const auto head = reader.table(font_tag("head"));
    if (!glyf.valid() || !loca.valid() || !head.valid() || head.length < 54) {
        return ErrorCode::ParseError;
    }
    const std::uint16_t loc_format = read_be16(head.data + 50);
    const std::size_t entries = static_cast<std::size_t>(out.glyph_count) + 1;
    std::vector<std::uint64_t> offsets(entries);
    if (loc_format == 0) {
        if (loca.length < entries * 2) {
            return ErrorCode::ParseError;
        }
        for (std::size_t i = 0; i < entries; ++i) {
            offsets[i] = static_cast<std::uint64_t>(read_be16(loca.data + i * 2)) * 2u;
        }
    } else if (loc_format == 1) {
        if (loca.length < entries * 4) {
            return ErrorCode::ParseError;
        }
        for (std::size_t i = 0; i < entries; ++i) {
            offsets[i] = read_be32(loca.data + i * 4);
        }
    } else {
        return ErrorCode::ParseError;
    }
    out.glyph_bytes.resize(out.glyph_count);
    out.boxes.resize(out.glyph_count);
    for (std::size_t g = 0; g < out.glyph_count; ++g) {
        const std::uint64_t from = offsets[g];
        const std::uint64_t to = offsets[g + 1];
        if (from > to || to > glyf.length) {
            return ErrorCode::ParseError;
        }
        if (to == from) {
            continue;
        }
        const std::size_t len = static_cast<std::size_t>(to - from);
        if (len < 10) {
            return ErrorCode::ParseError;
        }
        GlyphBox box;
        box.xmin = static_cast<std::int16_t>(read_be16(glyf.data + from + 2));
        box.ymin = static_cast<std::int16_t>(read_be16(glyf.data + from + 4));
        box.xmax = static_cast<std::int16_t>(read_be16(glyf.data + from + 6));
        box.ymax = static_cast<std::int16_t>(read_be16(glyf.data + from + 8));
        box.valid = true;
        out.boxes[g] = box;
        out.glyph_bytes[g].assign(glyf.data + from, glyf.data + to);
    }
    return ErrorCode::Ok;
}

/// 复合字形分量重定基：child_index += base（原字节就地修补，其余位不动）。
[[nodiscard]] ErrorCode remap_composite(std::vector<std::uint8_t>& glyph,
                                        std::uint32_t base,
                                        std::uint16_t new_num_glyphs) noexcept {
    if (glyph.size() < 10) {
        return ErrorCode::ParseError;
    }
    const std::int16_t contours =
        static_cast<std::int16_t>(read_be16(glyph.data()));
    if (contours >= 0) {
        return ErrorCode::Ok;  // 简单字形无需处理
    }
    const std::uint32_t glyf_len = glyph.size();
    std::size_t cursor = 10;
    std::uint32_t component_count = 0;
    for (int guard = 0; guard < 512; ++guard) {
        if (cursor + 4 > glyf_len) {
            return ErrorCode::ParseError;
        }
        const std::uint16_t flags = read_be16(glyph.data() + cursor);
        const std::size_t child_at = cursor + 2;
        const std::uint16_t child = read_be16(glyph.data() + child_at);
        const std::uint32_t mapped = child + base;
        if (mapped > 0xFFFFu || mapped >= new_num_glyphs) {
            return ErrorCode::OutOfRange;
        }
        glyph[child_at] = static_cast<std::uint8_t>((mapped >> 8) & 0xFFu);
        glyph[child_at + 1] = static_cast<std::uint8_t>(mapped & 0xFFu);
        cursor += 4;
        cursor += (flags & 0x0001u) != 0 ? 4u : 2u;  // 字参数 / 字节参数
        if ((flags & 0x0008u) != 0) {
            cursor += 2;  // SCALE (F2Dot14)
        } else if ((flags & 0x0040u) != 0) {
            cursor += 4;  // X_AND_Y_SCALE
        } else if ((flags & 0x0080u) != 0) {
            cursor += 8;  // TWO_BY_TWO
        }
        ++component_count;
        if ((flags & 0x0020u) == 0) {
            break;  // MORE_COMPONENTS 清零：最后分量
        }
    }
    if (component_count == 0) {
        return ErrorCode::ParseError;
    }
    // WE_HAVE_INSTRUCTIONS：指令区原样保留（不做字节改动）。
    return ErrorCode::Ok;
}

}  // namespace

Result<std::vector<std::uint8_t>> merge_fonts(const std::vector<MergeInput>& inputs,
                                              const MergeOptions& options,
                                              MergeReport* report) noexcept {
    if (inputs.size() < 2) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    if (inputs.size() > kMaxInputs) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    for (const MergeInput& in : inputs) {
        if (in.data == nullptr && in.size != 0) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
        if (in.size == 0) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
    }
    if (!options.family_name.empty()) {
        bool utf_ok = true;
        static_cast<void>(detail::to_utf16be_strict(options.family_name, utf_ok));
        if (!utf_ok) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
    }

    std::vector<FaceSource> faces;
    faces.reserve(inputs.size());
    std::uint16_t ref_upem = 0;
    std::vector<std::uint32_t> dropped;
    for (const MergeInput& in : inputs) {
        auto reader_res = parse::detail::SfntReader::open(in.data, in.size, in.face_index);
        if (!reader_res) {
            return Unexpected<ErrorCode>(reader_res.error());
        }
        const parse::detail::SfntReader& reader = *reader_res;
        const std::uint32_t flavor = reader.flavor();
        if (flavor != kFlavorTrueType && flavor != kFlavorApple) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        if (!reader.table(font_tag("glyf")).valid() ||
            !reader.table(font_tag("loca")).valid()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        FaceSource src;
        src.glyph_count = reader.glyph_count();
        if (src.glyph_count == 0) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const double upem_d = reader.units_per_em();
        if (upem_d <= 0.0) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
        const auto upem_l = detail::round_to_long(upem_d);
        if (upem_l < 16 || upem_l > 16384) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        src.upem = static_cast<std::uint16_t>(upem_l);
        if (ref_upem == 0) {
            ref_upem = src.upem;
        } else if (src.upem != ref_upem) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
        const parse::TtfMetrics m = reader.metrics();
        src.metrics_ascent = m.ascent;
        src.metrics_descent = m.descent;
        src.metrics_line_gap = m.line_gap;
        src.advances.resize(src.glyph_count);
        for (std::size_t g = 0; g < src.glyph_count; ++g) {
            src.advances[g] = reader.advance_units(static_cast<std::uint16_t>(g));
        }
        for (const auto& [cp, gid] : reader.cmap_map()) {
            src.cmap.emplace(cp, gid);
        }
        src.head = copy_table(reader, font_tag("head"));
        src.hhea = copy_table(reader, font_tag("hhea"));
        src.os2 = copy_table(reader, font_tag("OS/2"));
        src.name = copy_table(reader, font_tag("name"));
        if (const auto maxp = reader.table(font_tag("maxp"));
            maxp.valid() && maxp.length >= 32 &&
            read_be32(maxp.data) == 0x00010000u) {
            src.max_points = read_be16(maxp.data + 6);
            src.max_contours = read_be16(maxp.data + 8);
        }
        if (const ErrorCode ec = collect_glyph_bytes(reader, src); ec != ErrorCode::Ok) {
            return Unexpected<ErrorCode>(ec);
        }
        for (const std::uint32_t tag : reader.tags()) {
            if (!is_kept_tag(tag)) {
                dropped.push_back(tag);
            }
        }
        faces.push_back(std::move(src));
    }

    std::uint64_t total64 = 0;
    std::vector<std::uint16_t> counts(inputs.size());
    std::vector<std::uint32_t> bases(inputs.size());
    for (std::size_t i = 0; i < faces.size(); ++i) {
        counts[i] = static_cast<std::uint16_t>(faces[i].glyph_count);
        bases[i] = static_cast<std::uint32_t>(total64);
        total64 += faces[i].glyph_count;
    }
    if (total64 > 0xFFFFu) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    const std::uint16_t new_n = static_cast<std::uint16_t>(total64);

    // cmap 合并（碰撞按策略）。
    std::map<std::uint32_t, std::uint16_t> merged_cmap;
    std::uint32_t conflicts = 0;
    for (std::size_t i = 0; i < faces.size(); ++i) {
        for (const auto& [cp, gid] : faces[i].cmap) {
            const std::uint32_t mapped = static_cast<std::uint32_t>(gid) + bases[i];
            if (mapped > 0xFFFFu) {
                return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
            }
            const auto [it, inserted] =
                merged_cmap.emplace(cp, static_cast<std::uint16_t>(mapped));
            if (!inserted) {
                if (options.cmap_collisions == MergeOptions::CollisionPolicy::Error) {
                    return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
                }
                ++conflicts;
            }
        }
    }

    // glyf 拼接（4 字节对齐）+ 复合重定基 + loca（长格式）。
    std::vector<std::uint8_t> glyf;
    std::vector<std::uint8_t> loca;
    loca.reserve((static_cast<std::size_t>(new_n) + 1) * 4);
    put32(loca, 0);
    std::size_t offset = 0;
    GlyphBox global;
    std::uint16_t max_points = 0;
    std::uint16_t max_contours = 0;
    std::vector<std::uint16_t> advances;
    std::vector<long> lsbs;
    advances.reserve(new_n);
    lsbs.reserve(new_n);
    for (std::size_t i = 0; i < faces.size(); ++i) {
        const FaceSource& src = faces[i];
        max_points = std::max(max_points, src.max_points);
        max_contours = std::max(max_contours, src.max_contours);
        for (std::size_t g = 0; g < src.glyph_count; ++g) {
            std::vector<std::uint8_t> bytes = src.glyph_bytes[g];
            if (!bytes.empty()) {
                if (const ErrorCode ec =
                        remap_composite(bytes, bases[i], new_n);
                    ec != ErrorCode::Ok) {
                    return Unexpected<ErrorCode>(ec);
                }
                while ((bytes.size() & 3u) != 0) {
                    bytes.push_back(0);
                }
                glyf.insert(glyf.end(), bytes.begin(), bytes.end());
                offset += bytes.size();
                merge_box(global, src.boxes[g]);
            }
            put32(loca, static_cast<std::uint32_t>(offset));
            advances.push_back(src.advances[g]);
            lsbs.push_back(src.boxes[g].valid ? src.boxes[g].xmin : 0);
        }
    }

    // 产物表集合。
    std::vector<SfntTable> out;
    out.reserve(12);

    // cmap：恒有 format 12（platform 3,10）；全 BMP 时另产 format 4（platform 3,1）。
    {
        std::vector<std::pair<std::uint32_t, std::uint16_t>> pairs(merged_cmap.begin(),
                                                                   merged_cmap.end());
        bool all_bmp = true;
        for (const auto& [cp, gid] : pairs) {
            (void)gid;
            if (cp > 0xFFFFu) {
                all_bmp = false;
                break;
            }
        }
        std::vector<std::uint8_t> cmap;
        put16(cmap, 0);  // version
        const std::uint16_t num_tables = all_bmp ? 2u : 1u;
        put16(cmap, num_tables);
        // 记录区按 (platformID, platEncID) 升序：format 4 (3,1) 在前。
        std::size_t off = 4 + 8 * num_tables;
        if (all_bmp) {
            put16(cmap, 3);
            put16(cmap, 1);
            put32(cmap, static_cast<std::uint32_t>(off));
            const std::vector<std::uint8_t> sub = encode_cmap_format4(pairs);
            off += sub.size();
        }
        put16(cmap, 3);
        put16(cmap, 10);
        put32(cmap, static_cast<std::uint32_t>(off));
        std::vector<std::uint8_t> sub12 = encode_cmap_format12(pairs);
        if (all_bmp) {
            std::vector<std::uint8_t> sub4 = encode_cmap_format4(pairs);
            cmap.insert(cmap.end(), sub4.begin(), sub4.end());
        }
        cmap.insert(cmap.end(), sub12.begin(), sub12.end());
        out.push_back(SfntTable{font_tag("cmap"), std::move(cmap)});
    }

    // head / maxp / hhea / hmtx / glyf / loca。
    const FaceSource& first = faces.front();
    const std::uint32_t upem_out = first.upem;
    {
        SfntTable src_head{};
        src_head.tag = font_tag("head");
        src_head.data = first.head;
        out.push_back(SfntTable{font_tag("head"),
                                make_head(first.head.empty() ? nullptr : &src_head,
                                          static_cast<std::uint16_t>(upem_out), global, 1)});
    }
    out.push_back(SfntTable{font_tag("maxp"), build_maxp_tt(new_n, max_points, max_contours)});
    if (first.hhea.size() >= 36) {
        std::vector<std::uint8_t> hhea = first.hhea;
        hhea[34] = static_cast<std::uint8_t>((new_n >> 8) & 0xFFu);
        hhea[35] = static_cast<std::uint8_t>(new_n & 0xFFu);
        out.push_back(SfntTable{font_tag("hhea"), std::move(hhea)});
    } else {
        std::uint16_t adv_max = 0;
        for (const std::uint16_t a : advances) {
            adv_max = std::max(adv_max, a);
        }
        out.push_back(SfntTable{
            font_tag("hhea"),
            build_hhea(first.metrics_ascent * upem_out, first.metrics_descent * upem_out,
                       first.metrics_line_gap * upem_out, adv_max, 0, 0, 0, new_n)});
    }
    out.push_back(SfntTable{font_tag("hmtx"), build_hmtx(advances, lsbs)});
    out.push_back(SfntTable{font_tag("glyf"), std::move(glyf)});
    out.push_back(SfntTable{font_tag("loca"), std::move(loca)});

    // OS/2 / post / name。
    if (!first.os2.empty()) {
        out.push_back(SfntTable{font_tag("OS/2"), first.os2});
    }
    out.push_back(SfntTable{font_tag("post"), build_post_v3()});
    if (!options.family_name.empty()) {
        out.push_back(SfntTable{font_tag("name"), build_name_table(options.family_name)});
    } else if (!first.name.empty()) {
        out.push_back(SfntTable{font_tag("name"), first.name});
    } else {
        out.push_back(SfntTable{font_tag("name"), build_name_table({})});
    }

    auto bytes = write_sfnt(kFlavorTrueType, out);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }

    if (report != nullptr) {
        report->input_faces = faces.size();
        report->glyph_counts = counts;
        report->codepoint_conflicts = conflicts;
        std::sort(dropped.begin(), dropped.end());
        dropped.erase(std::unique(dropped.begin(), dropped.end()), dropped.end());
        report->dropped_tables = std::move(dropped);
        report->num_glyphs = new_n;
    }
    return *bytes;
}

}  // namespace termchart::font::transform
