// progress_bar.hpp —— 无状态即时进度条
//
// 与 button/checkbox 同模型：value 由调用方持有并每帧传入，本组件不记忆。
// 退化几何只跳过绘制，不影响任何语义（本组件不返回意图）。
#ifndef TERMCHART_WIDGET_PROGRESS_BAR_HPP
#define TERMCHART_WIDGET_PROGRESS_BAR_HPP

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"
#include "termchart/widget/immediate_widget.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

// 画比例填充条（'█' 填充 + '░' 轨道），宽度足够时在条内叠加百分比文字。
// value 被钳到 [0,1]；NaN/Inf 按 0 处理。
TERMCHART_API void progress_bar(canvas::Canvas& canvas, Rect rect, double value,
                                const ThemePalette& theme,
                                const ControlState& state = {}) noexcept;

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_PROGRESS_BAR_HPP
