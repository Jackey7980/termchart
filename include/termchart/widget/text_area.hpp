// text_area.hpp —— 无状态即时多行文本框
//
// 文本与光标由调用方持有，每帧传入；组件原地修改 lines 并返回新光标与意图。
// 单行编辑沿用 controls.hpp::textbox 的"意图不返回沿"契约，多行只增加换行与滚动。
#ifndef TERMCHART_WIDGET_TEXT_AREA_HPP
#define TERMCHART_WIDGET_TEXT_AREA_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"
#include "termchart/widget/immediate_widget.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

struct TextAreaInput {
    std::size_t caret_line = 0;
    std::size_t caret_col = 0;  // 字节偏移
    std::string_view inserted;
    bool erase_back = false;
    bool erase_forward = false;
    bool submit = false;
};

struct TextAreaResult {
    bool changed = false;
    bool submitted = false;
    std::size_t caret_line = 0;
    std::size_t caret_col = 0;
};

[[nodiscard]] TERMCHART_API TextAreaResult text_area(
    canvas::Canvas& canvas, Rect rect, std::vector<std::string>& lines,
    const TextAreaInput& input, const ThemePalette& theme, const ControlState& state = {}) noexcept;

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_TEXT_AREA_HPP
