// math/random/pcg32.hpp —— M8 内核：确定性 PRNG（PCG32 + hash）（纯函数）
//
// 位置依据（style-motion-linkage 设计 v0.5 §4.2 内核表）：jitter / Stagger
// 的 Random 策略 / 颗粒 / 粒子全部共用这一份确定性随机源。
//
// 确定性契约（§2 不变式 3 / R5）：同一 seed 的调用序列逐位可复现；不读
// 全局熵、不依赖遍历顺序。PCG32 参考公开算法（O'Neill, PCG-Random）的
// 最小核心（DXSM 未启用，走 classic XSH-RR 变体）。
#ifndef TERMCHART_MATH_RANDOM_PCG32_HPP
#define TERMCHART_MATH_RANDOM_PCG32_HPP

#include <cstdint>

namespace termchart::math {

/// 确定性 32 位 PRNG（XSH-RR 变体）：同 seed 的输出序列逐位一致。
class Pcg32 {
public:
/// 构造：seed 为流内状态、stream 为流选择（不同 stream 互不相关）。
    explicit Pcg32(std::uint64_t seed = 0x853c49e6748fea9bull,
                   std::uint64_t stream = 0xda3e39cb94b95bdbull) noexcept  /// 同上：stream 为流选择
        : state_(0), inc_((stream << 1u) | 1u) {  /// 初始化：状态清零，走两轮 warm-up
        next_u32();      /// warm-up：丢弃首输出（PCG 初始化惯例）
        state_ += seed;
        next_u32();      /// warm-up：丢弃次输出
    }

    // 核心：32 位输出，XSH-RR。
    [[nodiscard]] std::uint32_t next_u32() noexcept {
        const std::uint64_t old = state_;
        state_ = old * 6364136223846793005ull + inc_;
        const std::uint32_t xorshifted =
            static_cast<std::uint32_t>(((old >> 18u) ^ old) >> 27u);
        const std::uint32_t rot = static_cast<std::uint32_t>(old >> 59u);
        return (xorshifted >> rot) | (xorshifted << ((-rot) & 31u));
    }

    // [0,1) 双精度：52 位精度合成。
    [[nodiscard]] double next_double01() noexcept {
        const std::uint64_t hi = next_u32();
        const std::uint64_t lo = next_u32();
        return static_cast<double>(((hi << 32u) | lo) >> 12u) * (1.0 / 4503599627370496.0);
    }

private:
/// 内部状态与流增量（PCG 规范字段）。
    std::uint64_t state_;
/// 流选择增量（恒为奇数）。
    std::uint64_t inc_;
};

// 无状态确定性哈希（splitmix64 终态混合）：hash(i, seed) 独立于调用序列，
// 用于"第 i 个元素取一个可复现随机数"这类下标寻址场景。
[[nodiscard]] inline std::uint64_t hash_u64(std::uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ull;
    x = (x ^ (x >> 30u)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27u)) * 0x94d049bb133111ebull;
    return x ^ (x >> 31u);
}

}  // namespace termchart::math

#endif  // TERMCHART_MATH_RANDOM_PCG32_HPP
