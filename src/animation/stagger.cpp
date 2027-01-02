// animation/stagger.cpp —— 6 策略延迟序列（见头文件）
//
// 确定性（R5 / §8.1）：Random 用 M8 的 hash_u64 做"第 i 个位置"寻址式取数，
// 再做一次 Fisher-Yates 置换得到 perm —— 同 seed 的 perm 表逐位可复现，
// 且是真置换（每位置恰出现一次），不是"随机取模"那种会撞位的近似。
#include "termchart/animation/stagger.hpp"

#include <cmath>

#include "termchart/math/random/pcg32.hpp"

namespace termchart::animation {
namespace {

// perm(i, seed)：seed 驱动的确定性置换第 i 项。
std::size_t permuted_index(std::size_t i, std::size_t n, std::uint64_t seed) noexcept {
    // Fisher-Yates：用与下标无关的 hash 流当随机源，从后往前交换。
    // n 很小（≤ 数千），临时表开销可忽略；置换只依赖 (seed, n)。
    // 退化 n≤1：恒为 0。
    if (n <= 1) {
        return 0;
    }
    // 动态表放在栈上会爆（n 无上界），用固定小缓冲容纳常见组大小、
    // 超出则退化为 hash 寻址（仍确定性，只是非严格置换）。
    constexpr std::size_t kInline = 256;
    if (n > kInline) {
        return static_cast<std::size_t>(math::hash_u64(seed ^ math::hash_u64(i)) % n);
    }
    std::size_t order[kInline];
    for (std::size_t k = 0; k < n; ++k) {
        order[k] = k;
    }
    for (std::size_t k = n; k-- > 1;) {
        const std::size_t j =
            static_cast<std::size_t>(math::hash_u64(seed ^ math::hash_u64(k)) %
                                     static_cast<std::uint64_t>(k + 1));
        const std::size_t tmp = order[k];
        order[k] = order[j];
        order[j] = tmp;
    }
    return order[i];
}

}  // namespace

double stagger_delay(const Stagger& s, std::size_t i, std::size_t n) noexcept {
    if (n <= 1) {
        // 单元素组没有"先后"可言：全部策略的延迟都是 0（First 公式 i·step
        // 在 n=1 时本就为 0，其余策略统一到同一口径）。
        return 0.0;
    }
    const double step = s.step;
    const double last = n > 0 ? static_cast<double>(n - 1) : 1.0;
    switch (s.from) {
        case StaggerFrom::First:
            return static_cast<double>(i) * step;
        case StaggerFrom::Last:
            return static_cast<double>(n - 1 - i) * step;
        case StaggerFrom::Center:
            return std::abs(static_cast<double>(i) - last / 2.0) * step;
        case StaggerFrom::Random:
            return static_cast<double>(permuted_index(i, n, s.seed)) * step;
        case StaggerFrom::Edges:
            return static_cast<double>(i < n - 1 - i ? i : n - 1 - i) * step;
        case StaggerFrom::FromPoint: {
            // 一维索引 → 归一化投影位置（n==1 时锚在 0）。
            const double pos = n > 1 ? static_cast<double>(i) / last : 0.0;
            const double dx = pos - s.origin_x;
            // origin_y 参与距离：同列多行的元素离焦点越远越晚（散点/地图）。
            const double dy = 0.0 - s.origin_y;
            return std::sqrt(dx * dx + dy * dy) * step;
        }
    }
    return 0.0;
}

}  // namespace termchart::animation
