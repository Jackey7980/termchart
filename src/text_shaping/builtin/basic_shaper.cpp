// basic_shaper.cpp —— 一比一整形（cmap + hmtx）
#include "termchart/text_shaping/builtin/basic_shaper.hpp"

#include <algorithm>
#include <cstdint>

#include "termchart/text_shaping/core/script.hpp"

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

    // RTL 视觉顺序：字形序列反转，cluster 保留逻辑下标（渲染侧据此做选择/命中）。
    if (input.direction == Direction::RightToLeft) {
        std::reverse(out.glyphs.begin(), out.glyphs.end());
    }
    return out;
}

}  // namespace termchart::text_shaping
