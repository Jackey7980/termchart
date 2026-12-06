#include "termchart/widget/select.hpp"

#include "termchart/core/point.hpp"

namespace termchart::widget {

SelectResult select(canvas::Canvas& canvas, Rect rect, std::string_view label,
                    const std::vector<std::string>& items, std::size_t selected, bool open,
                    std::size_t active, const ThemePalette& theme,
                    const ControlState& state) noexcept {
    if (rect.empty()) {
        return {};
    }
    double rest_x = rect.x;
    double rest_w = rect.w;
    if (!label.empty()) {
        const std::uint32_t label_w =
            static_cast<std::uint32_t>(label.size()) + 1;  // 字宽按字节估，与既有控件一致
        if (rest_w > static_cast<double>(label_w) + 4.0) {
            canvas.draw_text(Point{rect.x, rect.y}, label,
                             style_fg_bg(theme.foreground, theme.background));
            rest_x += label_w;
            rest_w -= label_w;
        }
    }
    const DropdownResult inner = dropdown(canvas, Rect{rest_x, rect.y, rest_w, rect.h}, items,
                                          selected, open, active, theme, state);
    return SelectResult{inner.intent, inner.index};
}

}  // namespace termchart::widget
