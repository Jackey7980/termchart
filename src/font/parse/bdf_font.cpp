// bdf_font.cpp —— BDF 文本点阵解析
#include "src/font/parse/bdf_font.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/zlib_inflate.hpp"

namespace termchart::font::parse::detail {
namespace {

std::vector<std::string> split_lines(const std::vector<std::uint8_t>& bytes) {
    std::vector<std::string> lines;
    std::string current;
    for (std::uint8_t b : bytes) {
        if (b == '\n') {
            if (!current.empty() && current.back() == '\r') current.pop_back();
            lines.push_back(current);
            current.clear();
        } else {
            current.push_back(static_cast<char>(b));
        }
    }
    if (!current.empty()) lines.push_back(current);
    return lines;
}

int hex_value(char c) noexcept {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::vector<std::uint8_t> decode_row(const std::string& hex, std::int32_t width) {
    std::vector<std::uint8_t> row(static_cast<std::size_t>((width + 7) / 8), 0);
    for (std::size_t i = 0; i < hex.size(); ++i) {
        const int v = hex_value(hex[i]);
        if (v < 0) {
            return {};
        }
        const std::size_t byte = i / 2;
        if (byte >= row.size()) {
            return {};
        }
        row[byte] = static_cast<std::uint8_t>(row[byte] | (static_cast<std::uint8_t>(v) << ((i % 2) == 0 ? 4 : 0)));
    }
    return row;
}

}  // namespace

BdfBackend::BdfBackend(std::vector<std::uint8_t> bytes) noexcept {
    if (bytes.size() >= 2 && bytes[0] == 0x1Fu && bytes[1] == 0x8Bu) {
        auto inflated = gzip_inflate(bytes.data(), bytes.size(), 64ull * 1024ull * 1024ull);
        if (!inflated) return;
        bytes = std::move(*inflated);
    }
    const auto lines = split_lines(bytes);
    if (lines.empty() || lines.front().rfind("STARTFONT", 0) != 0) {
        return;
    }
    Glyph current;
    bool in_glyph = false;
    bool in_bitmap = false;
    int fbb_h = 0;
    for (const std::string& line : lines) {
        std::istringstream in(line);
        std::string key;
        in >> key;
        if (key == "FONTBOUNDINGBOX") {
            int w = 0, h = 0, x = 0, y = 0;
            if (!(in >> w >> h >> x >> y) || h <= 0) {
                return;
            }
            fbb_h = h;
            units_per_em_ = static_cast<double>(h);
        } else if (key == "PIXEL_SIZE") {
            int size = 0;
            if (in >> size && size > 0) {
                units_per_em_ = static_cast<double>(size);
            }
        } else if (key == "FONT_ASCENT") {
            int v = 0;
            if (in >> v) ascent_ = static_cast<double>(v);
        } else if (key == "FONT_DESCENT") {
            int v = 0;
            if (in >> v) descent_ = static_cast<double>(v);
        } else if (key == "STARTCHAR") {
            current = Glyph{};
            in_glyph = true;
            in_bitmap = false;
        } else if (key == "ENCODING" && in_glyph) {
            long cp = -1;
            if (!(in >> cp) || cp < 0 || cp > 0x10FFFF) {
                return;
            }
            current.codepoint = static_cast<char32_t>(cp);
        } else if (key == "DWIDTH" && in_glyph) {
            int dx = 0, dy = 0;
            if (in >> dx >> dy && dx >= 0) {
                current.advance = static_cast<std::uint16_t>(std::min(dx, 65535));
            }
        } else if (key == "BBX" && in_glyph) {
            int w = 0, h = 0, x = 0, y = 0;
            if (!(in >> w >> h >> x >> y) || w < 0 || h < 0) {
                return;
            }
            current.width = w;
            current.height = h;
            current.xoff = x;
            current.yoff = y;
        } else if (key == "BITMAP" && in_glyph) {
            in_bitmap = true;
        } else if (key == "ENDCHAR" && in_glyph) {
            if (current.width > 0 && current.height > 0) {
                if (current.rows.size() != static_cast<std::size_t>(current.height)) {
                    return;
                }
                const std::uint16_t gid = static_cast<std::uint16_t>(glyphs_.size());
                glyphs_.push_back(std::move(current));
                if (glyphs_.back().codepoint != 0xFFFFFFFFu) {
                    cmap_[glyphs_.back().codepoint] = gid;
                }
            }
            current = Glyph{};
            in_glyph = false;
            in_bitmap = false;
        } else if (in_bitmap && !key.empty()) {
            auto row = decode_row(key, current.width);
            if (row.empty() || current.rows.size() >= static_cast<std::size_t>(current.height)) {
                return;
            }
            current.rows.push_back(std::move(row));
        }
    }
    if (fbb_h <= 0 || glyphs_.empty()) {
        return;
    }
    valid_ = true;
    identity_ = next_backend_identity();
}

std::uint16_t BdfBackend::glyph_index(char32_t cp) const noexcept {
    const auto it = cmap_.find(cp);
    return it != cmap_.end() ? it->second : 0;
}

std::uint16_t BdfBackend::advance_units(std::uint16_t glyph) const noexcept {
    return glyph < glyphs_.size() ? glyphs_[glyph].advance : 0;
}

TtfMetrics BdfBackend::metrics(double pixel_size) const noexcept {
    if (!valid_ || !(pixel_size > 0.0) || units_per_em_ <= 0.0) {
        return TtfMetrics{};
    }
    const double s = pixel_size / units_per_em_;
    return TtfMetrics{ascent_ * s, descent_ * s, 0.0};
}

Result<TtfGlyph> BdfBackend::glyph(char32_t cp, double pixel_size) const noexcept {
    return glyph_id(glyph_index(cp), pixel_size);
}

Result<TtfGlyph> BdfBackend::glyph_id(std::uint16_t gid, double pixel_size) const noexcept {
    if (!valid_ || gid >= glyphs_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    const Glyph& g = glyphs_[gid];
    TtfGlyph out;
    out.advance_x = static_cast<double>(g.advance) * pixel_size / units_per_em_;
    out.left = g.xoff;
    out.top = -g.yoff - g.height;
    out.bitmap.resize(static_cast<std::uint32_t>(g.width), static_cast<std::uint32_t>(g.height), 4);
    for (std::int32_t y = 0; y < g.height; ++y) {
        const auto& row = g.rows[static_cast<std::size_t>(y)];
        for (std::int32_t x = 0; x < g.width; ++x) {
            const std::uint8_t bit = static_cast<std::uint8_t>((row[static_cast<std::size_t>(x / 8)] >> (7 - (x % 8))) & 1u);
            const std::uint8_t alpha = bit != 0 ? 255 : 0;
            out.bitmap.set(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 0, 255);
            out.bitmap.set(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 1, 255);
            out.bitmap.set(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 2, 255);
            out.bitmap.set(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y), 3, alpha);
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
