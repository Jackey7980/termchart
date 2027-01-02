// @concept C-03 —— 本文件落地：焦点态与焦点视觉（header-only）
// focus_visual.hpp —— 焦点态与焦点视觉（header-only）
//
// 为什么是两组三态而不是两个 bool：
//   * **FocusState**（结构态）回答"这个节点和焦点是什么关系"，映射 CSS 的
//     `:focus` / `:focus-within`：容器在子件被聚焦时要能画出"组内活动"的边框，
//     而它自己并没有被聚焦。父禁用/父聚焦的向下传播也只看这一层。
//   * **FocusVisual**（视觉态）回答"焦点环画不画、为什么画"，映射 `:focus-visible`：
//     鼠标点按钮不该画环，键盘 Tab 过来才该画。它是**输入方式的函数**，
//     与结构态正交（一个 Self 的节点既可以是 Programmatic 也可以是 Visible）。
// 合成一个枚举会立刻丢掉一个维度，所以拆两个。
#ifndef TERMCHART_WIDGET_FOCUS_VISUAL_HPP
#define TERMCHART_WIDGET_FOCUS_VISUAL_HPP

#include <cstdint>

namespace termchart::widget {

enum class FocusState : std::uint8_t {
    None = 0,   // 自己没焦点，子树也没有
    Self = 1,   // 自己持有焦点
    Within = 2, // 子树持有焦点（容器画"组内活动"用）
};

enum class FocusVisual : std::uint8_t {
    None = 0,         // 不画环
    Programmatic = 1, // 由 set_focus() / 鼠标点击触发：可画"弱环"或不画
    Visible = 2,      // 键盘 / 辅助技术触发：必须画环
};

[[nodiscard]] constexpr bool has_focus(FocusState s) noexcept {
    return s != FocusState::None;
}
[[nodiscard]] constexpr bool focus_within(FocusState s) noexcept {
    return s == FocusState::Self || s == FocusState::Within;
}

// 输入方式 → 视觉档。这是**唯一**的裁决点：组件不许自己判断"该不该画环"。
//   keyboard=true  → Visible（键盘导航 / 读屏）
//   keyboard=false → Programmatic（鼠标落点，环可有可无）
[[nodiscard]] constexpr FocusVisual focus_visual_for(FocusState state,
                                                     bool keyboard) noexcept {
    if (state == FocusState::None) {
        return FocusVisual::None;
    }
    return keyboard ? FocusVisual::Visible : FocusVisual::Programmatic;
}

// 样式伪类名。样式表按这个名字取规则，避免各处散写字面量。
[[nodiscard]] constexpr const char* focus_pseudo_class(FocusState s) noexcept {
    switch (s) {
        case FocusState::Self:
            return "focus";
        case FocusState::Within:
            return "focus-within";
        case FocusState::None:
        default:
            return "";
    }
}

[[nodiscard]] constexpr const char* focus_visible_pseudo_class(FocusVisual v) noexcept {
    return v == FocusVisual::Visible ? "focus-visible" : "";
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_FOCUS_VISUAL_HPP
