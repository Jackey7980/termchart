// glyph_rasterizer.hpp —— 轮廓→coverage 位图的共享光栅器（font/parse 内部）
//
// 只做一件事：把字体单位的折线轮廓按字号缩放、非零环绕判定、4x4 超采样，
// 输出与 TtfGlyph 同语义的 RGBA 位图（RGB=255、A=coverage）。内部坐标用
// math::scalar::Fixed16（Q16.16），保证跨平台 golden 可逐字节比对。
#ifndef TERMCHART_FONT_PARSE_GLYPH_RASTERIZER_HPP
#define TERMCHART_FONT_PARSE_GLYPH_RASTERIZER_HPP

#include <cstddef>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/core/point.hpp"
#include "termchart/font/parse/ttf_font.hpp"

namespace termchart::font::parse::detail {

/// 把字体单位折线轮廓栅格化为 coverage 位图；scale = pixel_size / units_per_em。
[[nodiscard]] Result<TtfGlyph> rasterize_contours(
    const std::vector<std::vector<Point>>& contours, double scale, double advance_px) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_GLYPH_RASTERIZER_HPP
