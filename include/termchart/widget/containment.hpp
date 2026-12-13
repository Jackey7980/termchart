// containment.hpp —— 三档 containment 位（header-only）
//
// 它为什么存在：296 个组件、每页上千个节点，`measure` 若每次都下钻到叶子，
// 改一个 padding 就是全树重算。containment 告诉引擎"这棵子树与外界在某个
// 维度上无关"，于是父 measure 可以直接跳过。
//
// 做成位掩码而不是三个 bool：三档本来就可以叠加（一个虚拟化列表既 size
// 又 paint 独立）；位掩码让"至少要 size 才敢跳过"这类判断写成一次与运算，
// 不会出现 `contain_size && !contain_layout` 的组合爆炸分支。
#ifndef TERMCHART_WIDGET_CONTAINMENT_HPP
#define TERMCHART_WIDGET_CONTAINMENT_HPP

#include <cstdint>

namespace termchart::widget {

enum class Contain : std::uint8_t {
    None = 0,
    Size = 1 << 0,    // 尺寸只由自身约束决定 → 父 measure 可完全跳过该子树
    Layout = 1 << 1,  // 内部布局与外界无关 → 父 arrange 可跳过重排
    Paint = 1 << 2,   // 绘制不溢出自身盒 → 脏区不必向上扩张
    Strict = Size | Layout | Paint,
};

[[nodiscard]] constexpr Contain operator|(Contain a, Contain b) noexcept {
    return static_cast<Contain>(static_cast<std::uint8_t>(a) | static_cast<std::uint8_t>(b));
}
[[nodiscard]] constexpr Contain operator&(Contain a, Contain b) noexcept {
    return static_cast<Contain>(static_cast<std::uint8_t>(a) & static_cast<std::uint8_t>(b));
}
constexpr Contain& operator|=(Contain& a, Contain b) noexcept {
    a = a | b;
    return a;
}

[[nodiscard]] constexpr bool has_contain(Contain set, Contain bit) noexcept {
    return (set & bit) == bit;
}

[[nodiscard]] constexpr const char* contain_name(Contain c) noexcept {
    switch (c) {
        case Contain::None:
            return "none";
        case Contain::Size:
            return "size";
        case Contain::Layout:
            return "layout";
        case Contain::Paint:
            return "paint";
        case Contain::Strict:
            return "strict";
        default:
            return "mixed";
    }
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_CONTAINMENT_HPP
