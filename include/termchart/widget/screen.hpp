// screen.hpp —— 屏幕栈与模态（Textual Screen/ModalScreen 的 C++ 翻译）
//
// 翻译要点：Python 用 push_screen()/pop_screen() 隐式管理当前屏；C++ 没有全局
// App，显式持有 ScreenStack。栈内从底到顶依次绘制，模态屏阻断向下事件分发。
// 控件树复用 widget::Widget 的几何/旗标，事件类型复用 interaction::Event。
#ifndef TERMCHART_WIDGET_SCREEN_HPP
#define TERMCHART_WIDGET_SCREEN_HPP

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"
#include "termchart/interaction/event.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

class Screen : public Widget {
public:
    explicit Screen(std::string id);
    ~Screen() override;

    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;

    // 模态屏：可见但阻断下层交互（绘制仍从底到顶全画）。
    [[nodiscard]] bool modal() const noexcept { return modal_; }
    void set_modal(bool on) noexcept { modal_ = on; }

    // 生命周期钩子（Textual on_mount/on_unmount 的 C++ 翻译）。默认空实现。
    void on_mount() noexcept override {}
    void on_unmount() noexcept override {}

    virtual void render(canvas::Canvas& canvas, const ThemePalette& theme) = 0;
    // 返回 true 表示已消费，停止向更下层传播。
    virtual bool handle_event(const interaction::Event& event) noexcept;

private:
    bool modal_ = false;
};

class ScreenStack {
public:
    ScreenStack() = default;
    ~ScreenStack();
    ScreenStack(const ScreenStack&) = delete;
    ScreenStack& operator=(const ScreenStack&) = delete;

    void push(std::unique_ptr<Screen> screen);
    [[nodiscard]] std::unique_ptr<Screen> pop();
    [[nodiscard]] Screen* top() noexcept;
    [[nodiscard]] const Screen* top() const noexcept;
    [[nodiscard]] std::size_t depth() const noexcept { return screens_.size(); }

    void render_all(canvas::Canvas& canvas, const ThemePalette& theme);
    // 从顶向下分发；遇模态屏后不再继续向下（即使它未消费）。
    bool dispatch(const interaction::Event& event) noexcept;

private:
    std::vector<std::unique_ptr<Screen>> screens_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_SCREEN_HPP
