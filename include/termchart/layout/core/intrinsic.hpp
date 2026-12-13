// @concept C-09 C-10
// intrinsic.hpp —— 固有尺寸协议与 content_version（规格 1.17.2 / 1.17.10 / 1.17.4，header-only）
//
// 这套布局能"单遍、不迭代"的地基只有一句话：intrinsic 与约束无关，所以可以
// 在第 0 趟自下而上算好、缓存，第 1 趟只读它。颜色/主题/hover 不进缓存键；
// 约束也不进（它只进 measure 的键）。
#ifndef TERMCHART_LAYOUT_CORE_INTRINSIC_HPP
#define TERMCHART_LAYOUT_CORE_INTRINSIC_HPP

#include <cstddef>
#include <cstdint>

#include "termchart/layout/core/constraints.hpp"

namespace termchart::layout::core {

struct Intrinsic {
    Extent min_content_w{};
    Extent max_content_w{};
    Extent min_content_h{};
    Extent max_content_h{};
    std::uint32_t content_version = 0;  // 文本 + 字体度量 + 子结构 的单调版本

    [[nodiscard]] constexpr bool operator==(const Intrinsic&) const noexcept = default;
};

struct Size {
    Extent w{};
    Extent h{};
    [[nodiscard]] constexpr bool operator==(const Size&) const noexcept = default;
};

// 聚合孩子 intrinsic：一行/一列里的 min 相加、max 相加；网格取每行最大。
// 这是第 0 趟唯一的算术——不读约束，不碰父的可用空间。
[[nodiscard]] inline Intrinsic sum_intrinsics(const Intrinsic* first, std::size_t count) noexcept {
    Intrinsic out;
    for (std::size_t i = 0; i < count; ++i) {
        out.min_content_w = out.min_content_w + first[i].min_content_w;
        out.max_content_w = out.max_content_w + first[i].max_content_w;
        out.min_content_h = out.min_content_h > first[i].min_content_h
                                ? out.min_content_h : first[i].min_content_h;
        out.max_content_h = out.max_content_h > first[i].max_content_h
                                ? out.max_content_h : first[i].max_content_h;
        // 子结构变化必须让父的 intrinsic 缓存失效（单调递增，不回收）。
        out.content_version += first[i].content_version;
    }
    return out;
}

// 文本换行是唯一真实的"宽 → 高"边，且方向是正向的。
// 分配阶段用这个 O(1) 估算（允许偏 1 行），arrange 后再精确算一次且不回传。
// **禁止用高度反推宽度**——那会形成反向边，令四趟求解不收敛。
[[nodiscard]] inline std::uint32_t estimate_lines(Extent total_text_w, Extent available_w) noexcept {
    const std::int32_t available = available_w.fixed();
    if (available <= 0) {
        return 0;
    }
    const std::int32_t total = total_text_w.fixed();
    if (total <= 0) {
        return 0;
    }
    const std::int32_t lines = total / available + (total % available != 0 ? 1 : 0);
    return static_cast<std::uint32_t>(lines);
}

}  // namespace termchart::layout::core

#endif  // TERMCHART_LAYOUT_CORE_INTRINSIC_HPP
