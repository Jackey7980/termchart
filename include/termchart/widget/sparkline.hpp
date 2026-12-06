// sparkline.hpp —— 无状态即时迷你折线
//
// 每列取该列样本的均值，映射到 8 级块字符 ▁▂▃▄▅▆▇█；不做插值、不持有状态。
// 数据为空或几何退化时只留空白，不报错。
#ifndef TERMCHART_WIDGET_SPARKLINE_HPP
#define TERMCHART_WIDGET_SPARKLINE_HPP

#include <cstddef>
#include <span>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

void sparkline(canvas::Canvas& canvas, Rect rect, std::span<const double> values,
               const ThemePalette& theme) noexcept;

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_SPARKLINE_HPP
