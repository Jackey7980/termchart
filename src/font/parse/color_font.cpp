// color_font.cpp —— COLR v0 + CPAL 图层解析与 source-over 合成
#include "src/font/parse/color_font.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kColr = 0x434F4C52u;  // COLR
constexpr std::uint32_t kCpal = 0x4350414Cu;  // CPAL

bool in_bounds(std::uint64_t off, std::uint64_t count, std::size_t size) noexcept {
    return off <= size && count <= size - off;
}

std::uint16_t rd16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::uint32_t rd32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

}  // namespace

ColorBackend::ColorBackend(FontBackendPtr inner, const SfntReader& reader) noexcept
    : inner_(std::move(inner)) {
    if (!inner_ || !reader.has(kColr) || !reader.has(kCpal)) {
        return;
    }
    const SfntTable colr = reader.table(kColr);
    const SfntTable cpal = reader.table(kCpal);
    if (!in_bounds(0, 14, colr.length) || rd16(colr.data) != 0 ||
        !in_bounds(0, 12, cpal.length)) {
        return;
    }
    const std::uint16_t num_bases = rd16(colr.data + 2);
    const std::uint32_t base_off = rd32(colr.data + 4);
    const std::uint32_t layer_off = rd32(colr.data + 8);
    const std::uint16_t num_layers = rd16(colr.data + 12);
    if (!in_bounds(base_off, 6ULL * num_bases, colr.length) ||
        !in_bounds(layer_off, 4ULL * num_layers, colr.length)) {
        return;
    }
    const std::uint16_t num_entries = rd16(cpal.data + 2);
    const std::uint16_t num_palettes = rd16(cpal.data + 4);
    const std::uint16_t num_colors = rd16(cpal.data + 6);
    const std::uint32_t colors_off = rd32(cpal.data + 8);
    if (num_palettes == 0 || !in_bounds(12, 2ULL * num_palettes, cpal.length) ||
        !in_bounds(colors_off, 4ULL * num_colors, cpal.length)) {
        return;
    }
    const std::uint16_t palette_index = rd16(cpal.data + 12);  // 默认调色板 0
    if (palette_index >= num_palettes) {
        return;
    }
    const std::uint16_t record_base = rd16(cpal.data + 12 + 2 * palette_index);
    if (record_base > num_colors) {
        return;
    }
    for (std::uint32_t i = 0; i < num_bases; ++i) {
        const std::uint8_t* b = colr.data + base_off + 6 * i;
        const std::uint16_t gid = rd16(b);
        const std::uint16_t first = rd16(b + 2);
        const std::uint16_t count = rd16(b + 4);
        if (first > num_layers || count > num_layers - first) {
            return;
        }
        std::vector<std::pair<std::uint16_t, Color>> list;
        for (std::uint32_t k = 0; k < count; ++k) {
            const std::uint8_t* l = colr.data + layer_off + 4 * (first + k);
            const std::uint16_t layer_gid = rd16(l);
            const std::uint16_t pi = rd16(l + 2);
            if (pi == 0xFFFFu) {
                continue;  // 前景色由调用方着色，本层不输出
            }
            if (pi >= num_entries) {
                return;
            }
            const std::uint32_t index = static_cast<std::uint32_t>(record_base) + pi;
            if (index >= num_colors) {
                return;
            }
            const std::uint8_t* c = cpal.data + colors_off + 4 * index;
            list.emplace_back(layer_gid, Color{c[2], c[1], c[0], c[3]});
        }
        layers_[gid] = std::move(list);
    }
    has_color_ = true;
}

Result<TtfGlyph> ColorBackend::glyph(char32_t cp, double px) const noexcept {
    return glyph_id(glyph_index(cp), px);
}

Result<TtfGlyph> ColorBackend::glyph_id(std::uint16_t gid, double px) const noexcept {
    if (!inner_) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    const auto it = layers_.find(gid);
    if (!has_color_ || it == layers_.end() || it->second.empty()) {
        return inner_->glyph_id(gid, px);
    }
    TtfGlyph out;
    bool first = true;
    for (const auto& [layer_gid, color] : it->second) {
        auto layer = inner_->glyph_id(layer_gid, px);
        if (!layer) {
            return layer;
        }
        if (layer->bitmap.empty()) {
            continue;
        }
        for (std::uint32_t y = 0; y < layer->bitmap.height(); ++y) {
            for (std::uint32_t x = 0; x < layer->bitmap.width(); ++x) {
                layer->bitmap.set(x, y, 0, color[0]);
                layer->bitmap.set(x, y, 1, color[1]);
                layer->bitmap.set(x, y, 2, color[2]);
            }
        }
        if (first) {
            out = *layer;
            first = false;
        } else {
            out.bitmap.blit_over(layer->bitmap, layer->left - out.left, layer->top - out.top);
        }
    }
    if (first) {
        return inner_->glyph_id(gid, px);
    }
    return out;
}

}  // namespace termchart::font::parse::detail
