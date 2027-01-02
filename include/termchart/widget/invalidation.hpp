// @concept C-02 —— 本文件落地：三段失效版本号（header-only）
// invalidation.hpp —— 三段失效版本号（header-only）
//   调用：Invalidation::bump_paint()/bump_measure()/bump_structure()/structure_changed()/measure_changed()/paint_changed()（与上一帧快照比对：按段判断是否要重算，而不是"有变化就全算"）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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
