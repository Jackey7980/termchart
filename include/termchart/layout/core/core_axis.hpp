// @concept C-09 —— 本文件落地：主轴/交叉轴与书写模式（规格 1.18.2，header-only）
// core_axis.hpp —— 主轴/交叉轴与书写模式（规格 1.18.2，header-only）
//
// 刻意叫 core_axis 而不是 axis：`layout/axis.hpp` 已被图表坐标轴占用（L11 既有 API）。
// RTL 在这里**收口**：组件一律用 inline_start / inline_end，不各自判断方向。
#ifndef TERMCHART_LAYOUT_CORE_CORE_AXIS_HPP
#define TERMCHART_LAYOUT_CORE_CORE_AXIS_HPP

#include <cstddef>

#include "termchart/core/sub_rect.hpp"
#include "termchart/layout/core/constraints.hpp"

namespace termchart::layout::core {

enum class Axis { Inline, Block };
enum class WritingMode { Ltr, Rtl };

[[nodiscard]] constexpr Extent axis_extent(const SubRect& box, Axis axis) noexcept {
    return axis == Axis::Inline ? Extent::from_fixed(box.w) : Extent::from_fixed(box.h);
}

// inline 方向的起点/终点：RTL 时从右往左，LTR 时从左往右。
// 组件只读这两个函数——"RTL 是不是要 reverse children"不再散落在 25 个布局壳里。
[[nodiscard]] constexpr std::int32_t inline_start(const SubRect& box, WritingMode mode) noexcept {
    return mode == WritingMode::Rtl ? box.x + box.w : box.x;
}
[[nodiscard]] constexpr std::int32_t inline_end(const SubRect& box, WritingMode mode) noexcept {
    return mode == WritingMode::Rtl ? box.x : box.x + box.w;
}

// 第 i 个孩子在 inline 轴上的位置（从起点按 step 推进）。
[[nodiscard]] constexpr std::int32_t inline_offset(std::size_t index, std::int32_t step,
                                                   WritingMode mode) noexcept {
    const std::int32_t advance = static_cast<std::int32_t>(index) * step;
    return mode == WritingMode::Rtl ? -advance : advance;
}

}  // namespace termchart::layout::core

#endif  // TERMCHART_LAYOUT_CORE_CORE_AXIS_HPP
