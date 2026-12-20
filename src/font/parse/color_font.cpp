// color_font.cpp —— COLR v0 + CPAL 图层解析与 source-over 合成
#include "src/font/parse/color_font.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/media/image/png.hpp"

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kColr = 0x434F4C52u;  // COLR
constexpr std::uint32_t kCpal = 0x4350414Cu;  // CPAL
constexpr std::uint32_t kSbix = 0x73626978u;  // sbix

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
    if (!inner_) {
        return;
    }
    if (reader.has(kColr) && reader.has(kCpal)) {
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

    if (reader.has(kSbix)) {
        const SfntTable sbix = reader.table(kSbix);
        sbix_bytes_.assign(sbix.data, sbix.data + sbix.length);
        if (in_bounds(0, 10, sbix.length) && rd16(sbix.data) <= 1) {
            const std::uint32_t num_strikes = rd32(sbix.data + 4);
            if (in_bounds(8, 4ULL * num_strikes, sbix.length)) {
                for (std::uint32_t s = 0; s < num_strikes; ++s) {
                    const std::uint32_t so = rd32(sbix.data + 8 + 4 * s);
                    if (!in_bounds(so, 12, sbix.length)) {
                        break;
                    }
                    SbixStrike strike;
                    strike.ppem = rd16(sbix.data + so);
                    strike.ppi = rd16(sbix.data + so + 2);
                    const std::uint32_t n = rd32(sbix.data + so + 4);
                    if (n > 65535 || !in_bounds(so + 8, 4ULL * (n + 1), sbix.length)) {
                        break;
                    }
                    strike.offsets.reserve(n + 1);
                    for (std::uint32_t k = 0; k <= n; ++k) {
                        strike.offsets.push_back(rd32(sbix.data + so + 8 + 4 * k));
                    }
                    bool monotonic = true;
                    for (std::uint32_t k = 0; k < n; ++k) {
                        if (strike.offsets[k + 1] < strike.offsets[k]) {
                            monotonic = false;
                            break;
                        }
                    }
                    if (monotonic) {
                        strikes_.push_back(std::move(strike));
                    }
                }
                has_sbix_ = !strikes_.empty();
            }
        }
    }
}

Result<TtfGlyph> ColorBackend::sbix_glyph(std::uint16_t gid, double px) const noexcept {
    if (!inner_ || strikes_.empty() || gid >= strikes_.front().offsets.size() - 1 ||
        sbix_bytes_.empty()) {
        return inner_->glyph_id(gid, px);
    }
    const SbixStrike* chosen = nullptr;
    int best = std::numeric_limits<int>::max();
    for (const SbixStrike& s : strikes_) {
        const int d = std::abs(static_cast<int>(s.ppem) - static_cast<int>(px + 0.5));
        if (d < best) {
            best = d;
            chosen = &s;
        }
    }
    if (chosen == nullptr) {
        return inner_->glyph_id(gid, px);
    }
    const std::uint32_t begin = chosen->offsets[gid];
    const std::uint32_t end = chosen->offsets[gid + 1];
    if (end < begin || !in_bounds(begin, 8, sbix_bytes_.size()) ||
        !in_bounds(begin, end - begin, sbix_bytes_.size())) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint8_t* rec = sbix_bytes_.data() + begin;
    const std::int16_t ox = static_cast<std::int16_t>(rd16(rec));
    const std::int16_t oy = static_cast<std::int16_t>(rd16(rec + 2));
    const std::uint32_t type = rd32(rec + 4);
    if (type == 0x64757065u /* dupe */) {
        for (std::uint32_t prev = gid; prev > 0; --prev) {
            auto copy = sbix_glyph(static_cast<std::uint16_t>(prev - 1), px);
            if (!copy) {
                return copy;
            }
            if (!copy->bitmap.empty() && copy->bitmap.at(0, 0, 3) != 0) {
                return copy;
            }
        }
        return inner_->glyph_id(gid, px);
    }
    if (type != 0x706E6720u /* png  */) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    auto decoded = media::image::decode_png(rec + 8, end - begin - 8);
    if (!decoded) {
        return Unexpected<ErrorCode>(decoded.error());
    }
    TtfGlyph out;
    out.bitmap = std::move(*decoded);
    out.advance_x = static_cast<double>(inner_->advance_units(gid)) * px / inner_->units_per_em();
    out.left = -ox;
    out.top = -oy;
    return out;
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
        if (has_sbix_) {
            return sbix_glyph(gid, px);
        }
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
