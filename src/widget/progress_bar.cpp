#include "termchart/widget/progress_bar.hpp"

#include <cmath>
#include <cstdint>
#include <string>

#include "termchart/core/point.hpp"
#include "termchart/util/math.hpp"

namespace termchart::widget {

void progress_bar(canvas::Canvas& canvas, Rect rect, double value,
                  const ThemePalette& theme, const ControlState& state) noexcept {
    if (rect.empty()) {
        return;
    }
    const double v = (std::isfinite(value) ? util::clamp<double>(value, 0.0, 1.0) : 0.0);
    const std::uint32_t width = static_cast<std::uint32_t>(rect.w);
    const std::uint32_t height = static_cast<std::uint32_t>(rect.h);
    const std::uint32_t filled = static_cast<std::uint32_t>(v * static_cast<double>(width));
    const Rgb fg = state.enabled ? theme.accent : theme.text_dim;
    const Style track = style_fg_bg(theme.border, theme.background);
    const Style fill = style_fg_bg(fg, theme.highlight_bg);

    for (std::uint32_t row = 0; row < height; ++row) {
        const std::uint32_t y = static_cast<std::uint32_t>(rect.y) + row;
        canvas.fill_rect(Rect{rect.x, static_cast<double>(y), static_cast<double>(width), 1.0},
                         U'░', track);
        if (filled > 0) {
            canvas.fill_rect(Rect{rect.x, static_cast<double>(y), static_cast<double>(filled), 1.0},
                             U'█', fill);
        }
    }

    if (width >= 5 && height >= 1) {
        const int percent = static_cast<int>(v * 100.0 + 0.5);
        const std::string text = std::to_string(percent) + "%";
        if (text.size() <= width) {
            const std::uint32_t x = static_cast<std::uint32_t>(rect.x) +
                                    (width - static_cast<std::uint32_t>(text.size())) / 2;
            const std::uint32_t y = static_cast<std::uint32_t>(rect.y);
            canvas.draw_text(Point{static_cast<double>(x), static_cast<double>(y)}, text,
                             style_fg_bg(theme.foreground, theme.background));
        }
    }
}

}  // namespace termchart::widget
