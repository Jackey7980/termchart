// basic_shaper.cpp —— 一比一整形（cmap + hmtx）
#include "termchart/text_shaping/builtin/basic_shaper.hpp"

#include <algorithm>
#include <cstdint>

#include "termchart/text_shaping/core/script.hpp"
#include "termchart/text_shaping/cluster_width.hpp"

namespace termchart::text_shaping {

std::string_view BasicShaper::name() const noexcept { return "basic"; }

std::uint64_t BasicShaper::coverage() const noexcept { return kAllScriptsCovered; }

Result<ShapeOutput> BasicShaper::shape(const ShapeInput& input, GlyphResource* alloc) {
    if (input.fonts == nullptr || input.fonts->empty()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    if (alloc == nullptr) {
        alloc = default_glyph_resource();
    }

    ShapeOutput out(alloc);
    out.direction = input.direction;
    out.glyphs.reserve(input.text.size());

    std::uint32_t previous_cluster = UINT32_MAX;
    for (std::size_t i = 0; i < input.text.size(); ++i) {
        const char32_t cp = input.text[i];
        const font::FontFace* face = input.fonts->resolve_or_primary(cp);

        GlyphInfo info{};
        info.cluster = input.clusters.empty()
                           ? static_cast<std::uint32_t>(i)
                           : input.clusters[std::min(i, input.clusters.size() - 1)];
        info.font = face != nullptr ? face->identity() : 0;

        if (face != nullptr) {
            info.glyph = face->glyph_index(cp);
            info.advance_x = face->advance_units(info.glyph);
        }

        if (info.glyph == 0) {
            info.flags |= kGlyphMissing;
            out.missing_glyphs = true;
        }
        if (info.cluster != previous_cluster) {
            info.flags |= kGlyphClusterStart;
            previous_cluster = info.cluster;
        }
        if (input.direction == Direction::RightToLeft) {
            info.flags |= kGlyphRtl;
        }

        out.glyphs.push_back(info);
    }

    // ---- 簇度量（规格 1.5.6 / 1.5.7）-------------------------------------
    // 分组按 **cluster 下标**而不是 kGlyphClusterStart 位：RTL 反转后簇内字形的
    // 相邻性不变，但"首字形"位会跑到簇尾，按位分组会把簇拆错。
    const std::size_t glyph_total = out.glyphs.size();
    std::size_t begin = 0;
    while (begin < glyph_total) {
        const std::uint32_t cluster_id = out.glyphs[begin].cluster;
        std::size_t end = begin + 1;
        while (end < glyph_total && out.glyphs[end].cluster == cluster_id) {
            ++end;
        }

        ClusterInfo info{};
        info.first_glyph = static_cast<std::uint32_t>(begin);
        info.glyph_count = static_cast<std::uint32_t>(end - begin);
        info.codepoint = cluster_id;
        bool missing = false;
        for (std::size_t g = begin; g < end; ++g) {
            info.advance_x += out.glyphs[g].advance_x;
            missing = missing || (out.glyphs[g].flags & kGlyphMissing) != 0;
        }

        // 调用方给的 cluster 下标理论上落在文本内；越界时只取合法部分，
        // 绝不让非法输入把 subspan 的契约破掉。
        const std::size_t cp_begin = cluster_id < input.text.size() ? cluster_id : input.text.size();
        const std::size_t cp_end = std::min(input.text.size(), cp_begin + (end - begin));
        const std::span<const char32_t> cluster_text =
            input.text.subspan(cp_begin, cp_end - cp_begin);

        const ClusterWidth width = cluster_cell_width(cluster_text, missing);
        info.cell_width = width.cell_width;
        info.flags = width.flags;

        // 断行候选（UAX #14 的粗粒度近似）：簇后接空白或已到末尾才可断；
        // emoji 序列本身永不作为断点，避免把 ZWJ 家族劈成两半。
        const bool at_end = cp_end >= input.text.size();
        const bool next_is_space =
            !at_end && (input.text[cp_end] == U' ' || input.text[cp_end] == U'\t');
        if ((at_end || next_is_space) && (width.flags & kClusterEmoji) == 0) {
            info.flags |= kClusterCanBreak;
        }

        out.clusters.push_back(info);
        begin = end;
    }

    // RTL 视觉顺序：字形序列反转，cluster 保留逻辑下标（渲染侧据此做选择/命中）。
    if (input.direction == Direction::RightToLeft) {
        std::reverse(out.glyphs.begin(), out.glyphs.end());
        // first_glyph 是"在 glyphs 里的下标"，反转后必须同步重映射，
        // 否则 RTL 文本的簇度量会指到别的簇。
        for (ClusterInfo& info : out.clusters) {
            info.first_glyph = static_cast<std::uint32_t>(
                glyph_total - info.first_glyph - info.glyph_count);
        }
    }
    return out;
}

}  // namespace termchart::text_shaping
