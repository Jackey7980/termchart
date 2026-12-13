// @concept C-01 C-04 C-12
// select.hpp —— 无状态即时单选框（标签 + 折叠值 + 弹出列表）
//
// 刻意不新造弹出列表：折叠/展开、导航、提交全部复用 controls.hpp 的 dropdown，
// 本组件只负责"标签 + 列表区域"的几何拆分与意图透传。
// 与 dropdown 一样：不持有 open/active/selected，全部由调用方每帧传入。
#ifndef TERMCHART_WIDGET_SELECT_HPP
#define TERMCHART_WIDGET_SELECT_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"
#include "termchart/widget/controls.hpp"
#include "termchart/widget/immediate_widget.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

struct SelectResult {
    DropdownIntent intent = DropdownIntent::None;
    std::size_t index = 0;
};

[[nodiscard]] TERMCHART_API SelectResult select(
    canvas::Canvas& canvas, Rect rect, std::string_view label,
    const std::vector<std::string>& items, std::size_t selected, bool open,
    std::size_t active, const ThemePalette& theme, const ControlState& state = {}) noexcept;

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_SELECT_HPP
