// color_font.cpp —— COLR v0 + CPAL 图层解析与 source-over 合成
#include "src/font/parse/color_font.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <cstdint>
#include <utility>
#include <vector>

#include "src/font/parse/colr_v1.hpp"
#include "termchart/media/image/png.hpp"

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kColr = 0x434F4C52u;  // COLR
constexpr std::uint32_t kCpal = 0x4350414Cu;  // CPAL
constexpr std::uint32_t kSbix = 0x73626978u;  // sbix
constexpr std::uint32_t kCblc = 0x43424C43u;  // CBLC
constexpr std::uint32_t kCbdt = 0x43424454u;  // CBDT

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
    if (reader.has(kColr) && reader.has(kCpal) &&
        reader.table(kColr).length >= 2 && rd16(reader.table(kColr).data) == 1) {
        auto v1 = parse_colr_v1(reader.table(kColr), reader.table(kCpal));
        if (v1) {
            colr_v1_ = std::move(*v1);
            has_colr_v1_ = true;
        }
    }
    if (!has_colr_v1_ && reader.has(kColr) && reader.has(kCpal)) {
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

    const auto parse_bitmap_strikes = [&](const SfntTable& loc, const SfntTable& bmp,
                                          bool is_ebdt) {
        if (!in_bounds(0, 8, loc.length)) return;
        const std::uint16_t ver = rd16(loc.data);
        if (is_ebdt ? (ver != 2 && ver != 3) : (ver != 3)) return;
        const std::uint32_t n_sizes = rd32(loc.data + 4);
        if (!in_bounds(8, 48ULL * n_sizes, loc.length)) return;
        for (std::uint32_t s = 0; s < n_sizes; ++s) {
            const std::uint8_t* rec = loc.data + 8 + 48 * s;
            const std::uint32_t list_off = rd32(rec);
            const std::uint32_t n_sub = rd32(rec + 8);
            const std::uint16_t first = rd16(rec + 40);
            const std::uint16_t last = rd16(rec + 42);
            const std::uint16_t ppem = rec[44];
            const std::uint8_t depth = rec[46];
            if (!in_bounds(list_off, 8ULL * n_sub, loc.length) || last < first) continue;
            for (std::uint32_t k = 0; k < n_sub; ++k) {
                const std::uint8_t* e = loc.data + list_off + 8 * k;
                const std::uint16_t sf = rd16(e);
                const std::uint16_t sl = rd16(e + 2);
                const std::uint32_t add = rd32(e + 4);
                if (sl < sf || sl > last || add > loc.length - list_off ||
                    !in_bounds(list_off + add, 8, loc.length)) {
                    continue;
                }
                const std::uint8_t* sub = loc.data + list_off + add;
                const std::uint16_t index_format = rd16(sub);
                if (index_format != 1) continue;
                CbdtStrike strike;
                strike.first = sf;
                strike.last = sl;
                strike.ppem = ppem;
                strike.bit_depth = depth;
                strike.is_ebdt = is_ebdt;
                strike.image_format = rd16(sub + 2);
                strike.image_data_offset = rd32(sub + 4);
                const std::uint64_t count = static_cast<std::uint64_t>(sl) - sf + 2;
                if (!in_bounds(list_off + add + 8, 4ULL * count, loc.length)) continue;
                for (std::uint32_t i = 0; i < count; ++i) {
                    strike.offsets.push_back(rd32(sub + 8 + 4 * i));
                }
                bool ok = strike.image_data_offset <= bmp.length;
                for (std::size_t i = 1; ok && i < strike.offsets.size(); ++i) {
                    ok = strike.offsets[i] >= strike.offsets[i - 1] &&
                         strike.offsets[i] <= bmp.length;
                }
                if (ok) cbdt_strikes_.push_back(std::move(strike));
            }
        }
    };
    if (reader.has(kCblc) && reader.has(kCbdt)) {
        cblc_bytes_.assign(reader.table(kCblc).data, reader.table(kCblc).data + reader.table(kCblc).length);
        cbdt_bytes_.assign(reader.table(kCbdt).data, reader.table(kCbdt).data + reader.table(kCbdt).length);
        parse_bitmap_strikes(reader.table(kCblc), reader.table(kCbdt), false);
    }
    if (reader.has(0x45424C43u /* EBLC */) && reader.has(0x45424454u /* EBDT */)) {
        eblc_bytes_.assign(reader.table(0x45424C43u).data,
                           reader.table(0x45424C43u).data + reader.table(0x45424C43u).length);
        ebdt_bytes_.assign(reader.table(0x45424454u).data,
                           reader.table(0x45424454u).data + reader.table(0x45424454u).length);
        parse_bitmap_strikes(reader.table(0x45424C43u), reader.table(0x45424454u), true);
    }
    has_cbdt_ = !cbdt_strikes_.empty();

    if (reader.has(0x53564720u /* SVG  */)) {
        auto svg = parse_svg_table(reader.table(0x53564720u));
        if (svg) {
            svg_ = std::move(*svg);
            has_svg_ = true;
        }
    }
}

Result<TtfGlyph> ColorBackend::cbdt_glyph(std::uint16_t gid, double px) const noexcept {
    if (!inner_ || cbdt_strikes_.empty()) {
        return inner_->glyph_id(gid, px);
    }
    const CbdtStrike* chosen = nullptr;
    int best = std::numeric_limits<int>::max();
    for (const CbdtStrike& s : cbdt_strikes_) {
        if (gid < s.first || gid > s.last) continue;
        const int d = std::abs(static_cast<int>(s.ppem) - static_cast<int>(px + 0.5));
        if (d < best) {
            best = d;
            chosen = &s;
        }
    }
    if (chosen == nullptr) {
        return inner_->glyph_id(gid, px);
    }
    const std::vector<std::uint8_t>& buf = chosen->is_ebdt ? ebdt_bytes_ : cbdt_bytes_;
    if (buf.empty()) return inner_->glyph_id(gid, px);
    const std::size_t i = gid - chosen->first;
    if (i + 1 >= chosen->offsets.size()) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    const std::uint64_t begin = static_cast<std::uint64_t>(chosen->image_data_offset) +
                                chosen->offsets[i];
    const std::uint64_t end = static_cast<std::uint64_t>(chosen->image_data_offset) +
                              chosen->offsets[i + 1];
    if (end < begin || !in_bounds(begin, end - begin, buf.size())) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint8_t* data = buf.data() + begin;
    const std::uint64_t len = end - begin;
    const std::uint16_t fmt = chosen->image_format;

    TtfGlyph out;
    std::uint16_t advance = inner_->advance_units(gid);
    std::int32_t left = 0, top = 0;

    // ── EBDT 1/2/3/4/5/6：单色/灰度位图 ──────────────────────────────────
    if (fmt >= 1 && fmt <= 6) {
        const bool big = (fmt == 2 || fmt == 4 || fmt == 6);
        const std::size_t metrics_len = big ? 8 : 5;
        if (len < metrics_len) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        const std::uint8_t height = data[0];
        const std::uint8_t width = data[1];
        left = static_cast<std::int8_t>(data[2]);
        top = -static_cast<std::int8_t>(data[3]);
        advance = data[4];
        out.advance_x = static_cast<double>(advance) * px / inner_->units_per_em();
        if (fmt == 5 || fmt == 6) return out;  // 空字形
        const std::uint8_t depth = chosen->bit_depth == 0 ? 1 : chosen->bit_depth;
        if (depth != 1 && depth != 2 && depth != 4 && depth != 8) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        const std::uint64_t row_bytes = (static_cast<std::uint64_t>(width) * depth + 7) / 8;
        if (row_bytes * height > len - metrics_len) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        out.left = left;
        out.top = top;
        out.bitmap.resize(width, height, 4);
        const std::uint8_t max_val = static_cast<std::uint8_t>((1u << depth) - 1u);
        for (std::uint32_t y = 0; y < height; ++y) {
            const std::uint8_t* row = data + metrics_len + y * row_bytes;
            for (std::uint32_t x = 0; x < width; ++x) {
                std::uint8_t val = 0;
                if (depth == 1) {
                    val = ((row[x / 8] >> (7 - (x % 8))) & 1u) ? 255 : 0;
                } else {
                    const std::uint64_t bit = static_cast<std::uint64_t>(x) * depth;
                    const std::uint8_t byte = row[bit / 8];
                    const unsigned shift = static_cast<unsigned>(8u - depth - (bit % 8u));
                    const std::uint8_t v = static_cast<std::uint8_t>((byte >> shift) & max_val);
                    val = static_cast<std::uint8_t>(v * 255u / max_val);
                }
                out.bitmap.set(x, y, 0, 255);
                out.bitmap.set(x, y, 1, 255);
                out.bitmap.set(x, y, 2, 255);
                out.bitmap.set(x, y, 3, val);
            }
        }
        return out;
    }

    // ── CBDT 17/18/19：PNG 载荷 ──────────────────────────────────────────
    std::size_t png_at = 0;
    if (fmt == 17) {
        if (len < 9) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        left = static_cast<std::int8_t>(data[2]);
        top = -static_cast<std::int8_t>(data[3]);
        advance = data[4];
        png_at = 5;
    } else if (fmt == 18) {
        if (len < 12) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        left = static_cast<std::int8_t>(data[2]);
        top = -static_cast<std::int8_t>(data[3]);
        advance = data[4];
        png_at = 8;
    } else if (fmt == 19) {
        png_at = 0;
    } else {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    const std::uint32_t png_len = rd32(data + png_at);
    png_at += 4;
    if (!in_bounds(png_at, png_len, len)) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    auto decoded = media::image::decode_png(data + png_at, png_len);
    if (!decoded) return Unexpected<ErrorCode>(decoded.error());
    out.bitmap = std::move(*decoded);
    out.left = left;
    out.top = top;
    out.advance_x = static_cast<double>(advance) * px / inner_->units_per_em();
    return out;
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

Result<TtfGlyph> ColorBackend::colr_v1_glyph(std::uint16_t gid, double px) const noexcept {
    if (!inner_ || !has_colr_v1_) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    return render_colr_v1(colr_v1_, gid, px, *inner_);
}

Result<TtfGlyph> ColorBackend::svg_glyph(std::uint16_t gid, double px) const noexcept {
    if (!inner_ || !has_svg_) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    return render_svg_glyph(svg_, gid, px, *inner_);
}

Result<TtfGlyph> ColorBackend::glyph_id(std::uint16_t gid, double px) const noexcept {
    if (!inner_) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    if (has_colr_v1_) {
        auto v1 = colr_v1_glyph(gid, px);
        if (v1) return v1;
        if (v1.error() != ErrorCode::Unsupported) return v1;
    }
    if (has_svg_) {
        auto sv = svg_glyph(gid, px);
        if (sv) return sv;
        if (sv.error() != ErrorCode::Unsupported) return sv;
    }
    const auto it = layers_.find(gid);
    if (!has_color_ || it == layers_.end() || it->second.empty()) {
        if (has_sbix_) {
            return sbix_glyph(gid, px);
        }
        if (has_cbdt_) {
            return cbdt_glyph(gid, px);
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
