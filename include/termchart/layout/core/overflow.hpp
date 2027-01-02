// @concept C-09 —— 本文件落地：溢出三档与 contain 剪枝（规格 1.17.8 / 1.14.1，header-only）
// overflow.hpp —— 溢出三档与 contain 剪枝（规格 1.17.8 / 1.14.1，header-only）
//   调用：公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_LAYOUT_CORE_OVERFLOW_HPP
#define TERMCHART_LAYOUT_CORE_OVERFLOW_HPP

#include <cstdint>

#include "termchart/core/sub_rect.hpp"

namespace termchart::layout::core {

enum class OverflowMode {
    Clip,     // 裁到自身 box；contain_paint 默认
    Scroll,   // 裁 + 可滚动；需要 overscroll
    Visible,  // 不裁：浮层 / tooltip / 拖拽预览，必须进白名单
};

enum class ContainPrune {
    None,          // 不剪枝
    SkipMeasure,   // contain:size → 子件 intrinsic 不参与父的 intrinsic
    SkipArrange,   // contain:layout → 子件不参与父的 arrange
    SkipBoth,
};

// 与 widget::Contain 的位值一致（静态断言在 widget 侧守），但 layout 不能反向 include widget。
enum class ContainBit : std::uint8_t {
    Paint = 1u << 0,
    Layout = 1u << 1,
    Size = 1u << 2,
    Style = 1u << 3,
};

[[nodiscard]] constexpr ContainPrune contain_prune(std::uint8_t containment) noexcept {
    const bool size = (containment & static_cast<std::uint8_t>(ContainBit::Size)) != 0;
    const bool layout = (containment & static_cast<std::uint8_t>(ContainBit::Layout)) != 0;
    if (size && layout) return ContainPrune::SkipBoth;
    if (size) return ContainPrune::SkipMeasure;
    if (layout) return ContainPrune::SkipArrange;
    return ContainPrune::None;
}

// 溢出是否要裁：visible 永不裁；clip / scroll 裁到自身 box。
[[nodiscard]] constexpr bool clips(OverflowMode mode) noexcept {
    return mode == OverflowMode::Clip || mode == OverflowMode::Scroll;
}

// 把子框裁到父 content box；返回裁剪后的框（交为空时 w/h 为 0）。
[[nodiscard]] inline termchart::SubRect clip_to(const termchart::SubRect& child,
                                                const termchart::SubRect& parent) noexcept {
    const std::int32_t x0 = child.x > parent.x ? child.x : parent.x;
    const std::int32_t y0 = child.y > parent.y ? child.y : parent.y;
    const std::int32_t x1 = child.x + child.w < parent.x + parent.w
                                ? child.x + child.w : parent.x + parent.w;
    const std::int32_t y1 = child.y + child.h < parent.y + parent.h
                                ? child.y + child.h : parent.y + parent.h;
    const std::int32_t w = x1 > x0 ? x1 - x0 : 0;
    const std::int32_t h = y1 > y0 ? y1 - y0 : 0;
    return termchart::SubRect{x0, y0, w, h};
}

}  // namespace termchart::layout::core

#endif  // TERMCHART_LAYOUT_CORE_OVERFLOW_HPP
