// @concept C-02 —— 本文件落地：三段失效版本号（header-only）
// invalidation.hpp —— 三段失效版本号（header-only）
//
// 为什么不是"一个 dirty bool"：三种失效的触发代价与传播范围完全不同。
//   * paint      —— 只是重画，最常见的那个（hover、光标闪烁），必须免 measure；
//   * measure    —— 尺寸可能变了，要重跑测量，但结构没变（改字号、文本变长）；
//   * structure  —— 子件增删/顺序变了，命中表、焦点链、a11y 树都要重建。
// 一个 bool 会逼所有路径走最贵的那一段（正是"改一处变多处"的成本来源）。
//
// 不变式：bump 更贵的段，必须连带 bump 更便宜的两段——
//   structure → structure/measure/paint；measure → measure/paint；paint 只动 paint。
// 这条在构造函数里固定为 1 起步（1 表示"还没算过"），所以首帧天然全失效。
#ifndef TERMCHART_WIDGET_INVALIDATION_HPP
#define TERMCHART_WIDGET_INVALIDATION_HPP

#include <cstdint>

namespace termchart::widget {

struct Invalidation {
    // 从 1 起：0 用来表示"从未失效"，避免"首帧恰好等于初值"的漏算。
    std::uint32_t structure = 1;
    std::uint32_t measure = 1;
    std::uint32_t paint = 1;

    constexpr void bump_paint() noexcept { ++paint; }
    constexpr void bump_measure() noexcept {
        ++measure;
        ++paint;
    }
    constexpr void bump_structure() noexcept {
        ++structure;
        ++measure;
        ++paint;
    }

    // 与上一帧快照比对：按段判断是否要重算，而不是"有变化就全算"。
    [[nodiscard]] constexpr bool structure_changed(std::uint32_t seen) const noexcept {
        return structure != seen;
    }
    [[nodiscard]] constexpr bool measure_changed(std::uint32_t seen) const noexcept {
        return measure != seen;
    }
    [[nodiscard]] constexpr bool paint_changed(std::uint32_t seen) const noexcept {
        return paint != seen;
    }

    constexpr bool operator==(const Invalidation&) const noexcept = default;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_INVALIDATION_HPP
