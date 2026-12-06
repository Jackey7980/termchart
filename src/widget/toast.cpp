#include "termchart/widget/toast.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "termchart/core/point.hpp"
#include "termchart/util/math.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {

void ToastLayer::notify(std::string text, ToastSeverity severity,
                        double timeout_seconds) noexcept {
    if (text.empty()) {
        return;
    }
    const double ttl =
        std::isfinite(timeout_seconds) && timeout_seconds > 0.0 ? timeout_seconds : 3.0;
    toasts_.push_back(Toast{std::move(text), severity, ttl});
}

void ToastLayer::tick(double delta) noexcept {
    if (!std::isfinite(delta) || delta <= 0.0) {
        return;
    }
    for (Toast& toast : toasts_) {
        toast.remaining -= delta;
    }
    toasts_.erase(std::remove_if(toasts_.begin(), toasts_.end(),
                                 [](const Toast& toast) { return toast.remaining <= 0.0; }),
                  toasts_.end());
}

void ToastLayer::render(canvas::Canvas& canvas, Rect rect,
                        const ThemePalette& theme) const noexcept {
    if (rect.empty()) {
        return;
    }
    const std::uint32_t rows = static_cast<std::uint32_t>(rect.h);
    const std::size_t shown = std::min(toasts_.size(), static_cast<std::size_t>(rows));
    for (std::size_t i = 0; i < shown; ++i) {
        const Toast& toast = toasts_[toasts_.size() - shown + i];
        Rgb color = theme.info;
        switch (toast.severity) {
            case ToastSeverity::Info:
                color = theme.info;
                break;
            case ToastSeverity::Success:
                color = theme.success;
                break;
            case ToastSeverity::Warning:
                color = theme.caution;
                break;
            case ToastSeverity::Error:
                color = theme.danger;
                break;
        }
        const std::uint32_t y = static_cast<std::uint32_t>(rect.y) + rows -
                                static_cast<std::uint32_t>(shown) + static_cast<std::uint32_t>(i);
        canvas.draw_text(Point{rect.x, static_cast<double>(y)}, toast.text,
                         style_fg_bg(color, theme.highlight_bg));
    }
}

}  // namespace termchart::widget
