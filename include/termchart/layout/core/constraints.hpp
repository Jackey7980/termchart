// @concept C-09 —— 本文件落地：向下传的四值约束与归一化（规格 1.17.2 / 1.17.9，header-only）
// constraints.hpp —— 向下传的四值约束与归一化（规格 1.17.2 / 1.17.9，header-only）
//   调用：Constraints::Constraints()/min_w()/normalize()/clamp_w()/clamp_h()（归一化：min > max 时把 max 抬到 min，返回本步产生的 note 位）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_LAYOUT_CORE_CONSTRAINTS_HPP
#define TERMCHART_LAYOUT_CORE_CONSTRAINTS_HPP

#include <cstdint>

#include "termchart/core/unit.hpp"

namespace termchart::layout::core {

using Extent = termchart::core::CellLength;

// 无上限：max 的哨兵。用整数最大值而不是浮点 inf —— 全程定点，零误差。
[[nodiscard]] constexpr Extent infinite_extent() noexcept {
    return Extent::from_fixed(INT32_MAX);
}

// 布局 note：只记录"按规则降级了"，不打断渲染。
// 错误只留给真正实现 bug（见 solver.hpp 的断言）与 NotImplemented。
enum class LayoutNote {
    None = 0,
    MinGreaterThanMax,        // 约束已归一化
    IntrinsicExceedsMax,      // 子件 intrinsic 超过父 max，子件内部自行换行/截断
    PercentBasisBroken,       // 父宽/高是 auto，% 退化为 auto
    EstimatedLineCount,       // 分配阶段用了估算行数，arrange 后会精确重算
};
inline constexpr std::uint32_t kNoteMinGreaterThanMax = 1u << static_cast<unsigned>(LayoutNote::MinGreaterThanMax);
inline constexpr std::uint32_t kNoteIntrinsicExceedsMax = 1u << static_cast<unsigned>(LayoutNote::IntrinsicExceedsMax);
inline constexpr std::uint32_t kNotePercentBasisBroken = 1u << static_cast<unsigned>(LayoutNote::PercentBasisBroken);
inline constexpr std::uint32_t kNoteEstimatedLineCount = 1u << static_cast<unsigned>(LayoutNote::EstimatedLineCount);

struct Constraints {
    Extent min_w{};
    Extent max_w = infinite_extent();
    Extent min_h{};
    Extent max_h = infinite_extent();

    constexpr Constraints() noexcept = default;
    constexpr Constraints(Extent min_w_, Extent max_w_, Extent min_h_, Extent max_h_) noexcept
        : min_w(min_w_), max_w(max_w_), min_h(min_h_), max_h(max_h_) {}

    [[nodiscard]] constexpr bool operator==(const Constraints&) const noexcept = default;

    // 归一化：min > max 时把 max 抬到 min，返回本步产生的 note 位。
    [[nodiscard]] constexpr std::uint32_t normalize() noexcept {
        std::uint32_t notes = 0;
        if (min_w > max_w) {
            max_w = min_w;
            notes |= kNoteMinGreaterThanMax;
        }
        if (min_h > max_h) {
            max_h = min_h;
            notes |= kNoteMinGreaterThanMax;
        }
        return notes;
    }

    [[nodiscard]] constexpr Extent clamp_w(Extent v) const noexcept {
        if (v < min_w) return min_w;
        if (v > max_w) return max_w;
        return v;
    }
    [[nodiscard]] constexpr Extent clamp_h(Extent v) const noexcept {
        if (v < min_h) return min_h;
        if (v > max_h) return max_h;
        return v;
    }
};

// 缓存键的一部分：约束与 content_version 都进键（intrinsic 本身只按 content_version）。
[[nodiscard]] constexpr std::uint64_t constraints_key(const Constraints& c) noexcept {
    const auto w0 = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.min_w.fixed()));
    const auto w1 = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.max_w.fixed()));
    const auto h0 = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.min_h.fixed()));
    const auto h1 = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.max_h.fixed()));
    return w0 ^ (w1 << 1) ^ (h0 << 2) ^ (h1 << 3);
}

}  // namespace termchart::layout::core

#endif  // TERMCHART_LAYOUT_CORE_CONSTRAINTS_HPP
