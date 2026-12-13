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
#include "termchart/interaction/focus.hpp"
#include "termchart/widget/container.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

// Screen 是**页面根**：它必须能装控件树，所以派生 Container 而不是裸 Widget
// （否则 `tab_stops()` 只收到自己一格，Tab 键永远在原地打转）。
class Screen : public Container {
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

    // 页面根不参与自己的排布：内容由挂进来的子容器各自 layout()。
    // （Container::layout 是纯虚，这里给空实现，Screen 子类不必再写。）
    void layout() override {}

    // ---- 焦点编排（S0.4 三态的唯一落点）---------------------------------
    // 焦点态是**结构信息**，必须由持有整棵树的一方维护：只有它能算出
    // 根→目标的祖先链。叶子控件不许自己改 focus_state_（会被这里的
    // path 重算覆盖）。三态的规则：
    //   目标 → Self；链上其余祖先 → Within；旧链上不再相关的 → None。
    // `keyboard` 决定视觉档（可见环与否），与结构态正交。
    void focus_node(NodeHandle target, bool keyboard = false) noexcept;
    [[nodiscard]] NodeHandle focused_node() const noexcept;
    // 按 Tab 顺序走一格（环形）；表为空返回 false。
    bool focus_next() noexcept;
    bool focus_prev() noexcept;

private:
    bool modal_ = false;
    interaction::FocusChain focus_{};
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
