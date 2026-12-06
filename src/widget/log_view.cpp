#include "termchart/widget/log_view.hpp"

#include <algorithm>
#include <cstdint>

#include "termchart/core/point.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {

void log_view(canvas::Canvas& canvas, Rect rect, const std::vector<std::string>& lines,
              std::size_t scroll, const ThemePalette& theme) noexcept {
    if (rect.empty() || lines.empty()) {
        return;
    }
    const std::uint32_t rows = static_cast<std::uint32_t>(rect.h);
    const std::size_t last = lines.size() - 1;
    const std::size_t scrolled = std::min(scroll, lines.size());
    const Style style = style_fg_bg(theme.foreground, theme.background);
    const Style dim = style_fg_bg(theme.text_dim, theme.background);
    for (std::uint32_t row = 0; row < rows; ++row) {
        const std::size_t from_bottom = (rows - 1 - row) + scrolled;
        if (from_bottom >= lines.size()) {
            continue;
        }
        const std::size_t index = last - from_bottom;
        canvas.draw_text(Point{rect.x, rect.y + static_cast<double>(row)}, lines[index],
                         index == last ? style : dim);
    }
}

}  // namespace termchart::widget
