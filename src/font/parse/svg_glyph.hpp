// svg_glyph.hpp —— SVG 彩色字形表最小子集（font/parse 内部）
//
// 只解析 <svg>/<path>/<rect>/<circle>/<ellipse> 与 fill、viewBox，
// 无脚本/CSS/外链；超出子集返回 Unsupported。
#ifndef TERMCHART_FONT_PARSE_SVG_GLYPH_HPP
#define TERMCHART_FONT_PARSE_SVG_GLYPH_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {

struct SvgGlyphs {
    struct Range {
        std::uint16_t first = 0;
        std::uint16_t last = 0;
        std::uint32_t offset = 0;
        std::uint32_t length = 0;
    };
    std::vector<std::uint8_t> bytes{};
    std::vector<Range> ranges{};
    bool valid = false;
};

[[nodiscard]] Result<SvgGlyphs> parse_svg_table(const SfntTable& svg) noexcept;

[[nodiscard]] Result<TtfGlyph> render_svg_glyph(const SvgGlyphs& data, std::uint16_t gid,
                                                double px, const FontBackend& inner) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_SVG_GLYPH_HPP
