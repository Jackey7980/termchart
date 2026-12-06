// toast.hpp —— 通知浮层（Textual notify/Toast 的 C++ 翻译）
//
// 无全局状态、无线程：notify() 只入队，tick(delta) 推进剩余时间，render() 贴底绘制。
// 生命周期由调用方从 app::Loop 的 tick 回调驱动，与终端主循环共用注入时钟。
#ifndef TERMCHART_WIDGET_TOAST_HPP
#define TERMCHART_WIDGET_TOAST_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

enum class ToastSeverity : std::uint8_t { Info, Success, Warning, Error };

struct Toast {
    std::string text;
    ToastSeverity severity = ToastSeverity::Info;
    double remaining = 3.0;
};

class ToastLayer {
public:
    void notify(std::string text, ToastSeverity severity = ToastSeverity::Info,
                double timeout_seconds = 3.0) noexcept;
    // 推进并移除到期通知；非有限/非正 delta 被忽略。
    void tick(double delta) noexcept;
    // 贴在 rect 底边，一条一行；超时或空文本的通知不再绘制。
    void render(canvas::Canvas& canvas, Rect rect, const ThemePalette& theme) const noexcept;
    [[nodiscard]] std::size_t count() const noexcept { return toasts_.size(); }
    void clear() noexcept { toasts_.clear(); }

private:
    std::vector<Toast> toasts_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_TOAST_HPP
