// log_view.hpp —— 无状态即时日志窗
//
// 最新一行贴底；scroll 表示从最新行往上滚的行数（0 = 显示末尾）。
// 调用方持有 lines 与 scroll，本组件只负责裁剪与绘制。
#ifndef TERMCHART_WIDGET_LOG_VIEW_HPP
#define TERMCHART_WIDGET_LOG_VIEW_HPP

#include <cstddef>
#include <string>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

void log_view(canvas::Canvas& canvas, Rect rect, const std::vector<std::string>& lines,
              std::size_t scroll, const ThemePalette& theme) noexcept;

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_LOG_VIEW_HPP
