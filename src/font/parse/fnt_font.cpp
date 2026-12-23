// fnt_font.cpp —— Windows FNT / FON(NE) 位图字体解析
#include "src/font/parse/fnt_font.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {
namespace {

std::uint16_t le16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>(static_cast<std::uint16_t>(p[0]) |
                                      (static_cast<std::uint16_t>(p[1]) << 8));
}
std::uint32_t le32(const std::uint8_t* p) noexcept {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}
bool in_bounds(std::uint64_t off, std::uint64_t count, std::size_t size) noexcept {
    return off <= size && count <= size - off;
}

// 从 NE 容器中取第一个 RT_FONT(6) 资源
bool extract_ne_font(const std::uint8_t* p, std::size_t size,
                     const std::uint8_t*& out, std::size_t& len) noexcept {
    if (size < 0x40 || p[0] != 'M' || p[1] != 'Z') return false;
    const std::uint32_t ne = le16(p + 0x3C);
    if (!in_bounds(ne, 12, size) || p[ne] != 'N' || p[ne + 1] != 'E') return false;
    const std::uint32_t res_off = le16(p + ne + 8);
    const std::uint64_t res_base = static_cast<std::uint64_t>(ne) + res_off;
    if (!in_bounds(res_base, 2, size)) return false;
    const unsigned shift = le16(p + res_base);
    std::size_t cur = static_cast<std::size_t>(res_base + 2);
    for (int guard = 0; guard < 256; ++guard) {
        if (!in_bounds(cur, 4, size)) break;
        const std::uint16_t type_id = le16(p + cur);
        const std::uint16_t count = le16(p + cur + 2);
        cur += 4;
        if (type_id == 0) break;
        if (!in_bounds(cur, 12ULL * count, size)) return false;
        for (std::uint16_t i = 0; i < count; ++i) {
            const std::uint8_t* e = p + cur + 12 * i;
            const std::uint16_t offset = le16(e);
            const std::uint16_t length = le16(e + 2);
            if (type_id == 6 && length != 0) {
                const std::uint64_t at = res_base + (static_cast<std::uint64_t>(offset) << shift);
                if (!in_bounds(at, length, size)) return false;
                out = p + at;
                len = length;
                return true;
            }
        }
        cur += 12ULL * count;
    }
    return false;
}

}  // namespace

FntBackend::FntBackend(std::vector<std::uint8_t> bytes) noexcept {
    const std::uint8_t* p = bytes.data();
    const std::size_t size = bytes.size();
    if (size >= 2 && p[0] == 'M' && p[1] == 'Z') {
        const std::uint8_t* fnt = nullptr;
        std::size_t flen = 0;
        if (!extract_ne_font(p, size, fnt, flen)) return;
        data_.assign(fnt, fnt + flen);
        fon_ = true;
    } else {
        data_ = std::move(bytes);
    }
    if (!parse_fnt(data_.data(), data_.size())) return;
    valid_ = true;
    identity_ = next_backend_identity();
}

bool FntBackend::parse_fnt(const std::uint8_t* p, std::size_t size) noexcept {
    if (!in_bounds(0, 118, size)) return false;
    const std::uint16_t version = le16(p);
    if (version != 0x0200 && version != 0x0300) return false;
    const std::uint16_t df_type = le16(p + 66);
    if (df_type != 0x0001) return false;  // 矢量 FNT 不支持
    ascent_ = le16(p + 74);
    const std::uint16_t pix_width = le16(p + 86);
    pix_height_ = le16(p + 88);
    const std::uint8_t first = p[95];
    const std::uint8_t last = p[96];
    width_bytes_ = le16(p + 99);
    const std::uint32_t bits_off = le32(p + 113);
    if (last < first || pix_height_ == 0 || width_bytes_ == 0) return false;
    const std::uint32_t count = static_cast<std::uint32_t>(last) - first + 1;
    if (count > 256) return false;
    if (version == 0x0200) {
        const std::uint64_t arr = 2ULL * (count + 1);
        if (!in_bounds(bits_off, arr, size)) return false;
        bits_start_ = static_cast<std::size_t>(bits_off + arr);
        if (bits_start_ > size) return false;
        bits_size_ = size - bits_start_;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint16_t off = le16(p + bits_off + 2 * i);
            const std::uint16_t next = le16(p + bits_off + 2 * (i + 1));
            if (next < off || !in_bounds(bits_start_, static_cast<std::uint64_t>(off) +
                                         static_cast<std::uint64_t>(pix_height_) * width_bytes_,
                                         size)) {
                return false;
            }
            const std::uint16_t w = pix_width != 0
                                        ? pix_width
                                        : static_cast<std::uint16_t>(
                                              (next - off) / pix_height_ * 8);
            Glyph g;
            g.codepoint = static_cast<char32_t>(first + i);
            g.width = w;
            g.advance = w;
            g.offset = off;
            const std::uint16_t gid = static_cast<std::uint16_t>(glyphs_.size());
            glyphs_.push_back(g);
            cmap_[g.codepoint] = gid;
        }
    } else {
        const std::uint64_t arr = 6ULL * (count + 1);
        if (!in_bounds(bits_off, arr, size)) return false;
        bits_start_ = 0;
        bits_size_ = size;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint8_t* e = p + bits_off + 6 * i;
            const std::uint32_t off = le32(e);
            const std::uint16_t w = le16(e + 4);
            if (!in_bounds(off, static_cast<std::uint64_t>(pix_height_) * width_bytes_, size)) {
                return false;
            }
            Glyph g;
            g.codepoint = static_cast<char32_t>(first + i);
            g.width = w;
            g.advance = w;
            g.offset = off;
            const std::uint16_t gid = static_cast<std::uint16_t>(glyphs_.size());
            glyphs_.push_back(g);
            cmap_[g.codepoint] = gid;
        }
    }
    const std::uint16_t descent = static_cast<std::uint16_t>(
        std::max(0, static_cast<int>(pix_height_) - static_cast<int>(ascent_)));
    units_per_em_ = static_cast<double>(pix_height_);
    descent_ = -static_cast<double>(descent);
    return !glyphs_.empty();
}

std::uint16_t FntBackend::glyph_index(char32_t cp) const noexcept {
    const auto it = cmap_.find(cp);
    return it != cmap_.end() ? it->second : 0;
}

std::uint16_t FntBackend::advance_units(std::uint16_t glyph) const noexcept {
    return glyph < glyphs_.size() ? glyphs_[glyph].advance : 0;
}

TtfMetrics FntBackend::metrics(double pixel_size) const noexcept {
    if (!valid_ || !(pixel_size > 0.0) || units_per_em_ <= 0.0) return TtfMetrics{};
    const double s = pixel_size / units_per_em_;
    return TtfMetrics{ascent_ * s, descent_ * s, 0.0};
}

Result<TtfGlyph> FntBackend::glyph(char32_t cp, double pixel_size) const noexcept {
    return glyph_id(glyph_index(cp), pixel_size);
}

Result<TtfGlyph> FntBackend::glyph_id(std::uint16_t gid, double pixel_size) const noexcept {
    if (!valid_ || gid >= glyphs_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    const Glyph& g = glyphs_[gid];
    const double s = pixel_size / units_per_em_;
    TtfGlyph out;
    out.advance_x = static_cast<double>(g.advance) * s;
    out.left = 0;
    out.top = -static_cast<std::int32_t>(ascent_);
    out.bitmap.resize(g.width, pix_height_, 4);
    for (std::uint32_t y = 0; y < pix_height_; ++y) {
        const std::uint8_t* row = data_.data() + bits_start_ + g.offset + y * width_bytes_;
        for (std::uint32_t x = 0; x < g.width; ++x) {
            const std::uint8_t bit = (row[x / 8] >> (7 - (x % 8))) & 1u;
            out.bitmap.set(x, y, 0, 255);
            out.bitmap.set(x, y, 1, 255);
            out.bitmap.set(x, y, 2, 255);
            out.bitmap.set(x, y, 3, bit ? 255 : 0);
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
