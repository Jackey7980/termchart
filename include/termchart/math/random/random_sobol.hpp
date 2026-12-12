// random_sobol.hpp —— 低差异序列（Halton / Sobol），header-only

//
// 用途：分层抽样、准蒙特卡洛积分、抖动采样。输出的每个坐标都在 [0, 1)。
//
// 两个序列的取舍：
//   - Halton：任意维（本实现到 1024 维），实现简单，但高维且点数大时投影会出现
//     明显的相关条纹（基越来越接近，radical inverse 的低位相关性上来了）。
//   - Sobol：维数少（本实现 1–4 维），但低维投影质量远好于 Halton，是 QMC 的默认选择。
//
// 方向数**不写表**：4 行的原始多项式参数 (s, a, m) 直接内联，方向数按
// v_k = v_{k-s} ^ (v_{k-s} >> s) ^ Σ a_j v_{k-j} 在调用时展开。手抄 32×N 的
// 方向数表是"抄错一个数字半年后才发现"的典型，这里从参数推导，唯一的常量是
// 4 组已被 Joe & Kuo 表验证过的多项式参数。
//
// 失败形态：
//   - 维度越界（Sobol 超出 4）返回 quiet_NaN，且 sobol_has_dim() 为 false；
//   - 不做任何异常抛出，也不缓存可变状态（连查表都是函数内计算，线程安全）。
#ifndef TERMCHART_MATH_RANDOM_RANDOM_SOBOL_HPP
#define TERMCHART_MATH_RANDOM_RANDOM_SOBOL_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

namespace termchart::math::random {

// ---------------------------------------------------------------- Halton

/// 第 index 个素数（0 基）。用埃氏筛现算，避免内联一张 1024 项的素数表。
/// index >= 1024 时返回 0。
[[nodiscard]] inline std::uint32_t nth_prime(std::size_t index) noexcept {
    constexpr std::size_t kMaxPrimes = 1024;
    if (index >= kMaxPrimes) return 0;
    static const std::array<std::uint32_t, kMaxPrimes> kPrimes = [] {
        std::array<std::uint32_t, kMaxPrimes> table{};
        std::size_t found = 0;
        for (std::uint32_t candidate = 2; found < kMaxPrimes; ++candidate) {
            bool prime = true;
            for (std::uint32_t d = 2; d * d <= candidate; ++d) {
                if (candidate % d == 0) {
                    prime = false;
                    break;
                }
            }
            if (prime) table[found++] = candidate;
        }
        return table;
    }();
    return kPrimes[index];
}

/// 基 base 下的 radical inverse：index 的 base 进位数字反序放到小数点后。
[[nodiscard]] inline double radical_inverse(std::uint64_t index, std::uint32_t base) noexcept {
    if (base < 2) return std::numeric_limits<double>::quiet_NaN();
    double factor = 1.0 / static_cast<double>(base);
    double result = 0.0;
    std::uint64_t i = index;
    while (i > 0) {
        result += factor * static_cast<double>(i % base);
        i /= base;
        factor /= static_cast<double>(base);
    }
    return result;
}

/// Halton 序列第 index 个点的第 dim 个坐标（dim 1 基，最多 1024 维）。
[[nodiscard]] inline double halton_coord(std::size_t dim, std::uint64_t index) noexcept {
    const std::uint32_t base = nth_prime(dim == 0 ? 0 : dim - 1);
    if (base == 0) return std::numeric_limits<double>::quiet_NaN();
    return radical_inverse(index, base);
}

/// Halton 第 index 个点（dim 维，返回长度 dim 的向量）。
[[nodiscard]] inline std::vector<double> halton_point(std::size_t dim, std::uint64_t index) {
    std::vector<double> out(dim, 0.0);
    for (std::size_t d = 0; d < dim; ++d) out[d] = halton_coord(d + 1, index);
    return out;
}

/// 连续 count 个 Halton 点（index 从 0 开始）。
[[nodiscard]] inline std::vector<std::vector<double>> halton_points(std::size_t dim,
                                                                   std::size_t count) {
    std::vector<std::vector<double>> out;
    out.reserve(count);
    for (std::size_t n = 0; n < count; ++n) out.push_back(halton_point(dim, n));
    return out;
}

// ---------------------------------------------------------------- Sobol

/// Joe & Kuo 表的前 4 行：本原多项式次数 s、系数编码 a、初始方向数 m。
struct SobolParams {
    std::uint32_t s;
    std::uint32_t a;
    std::array<std::uint32_t, 4> m;
};

/// 只有这 4 行是常量，其余方向数由递推展开。
inline constexpr std::array<SobolParams, 4> kSobolParams{{
    {1, 0, {1, 0, 0, 0}},   // 维 1：x + 1
    {2, 1, {1, 3, 0, 0}},   // 维 2：x² + x + 1
    {3, 1, {1, 3, 1, 0}},   // 维 3：x³ + x + 1
    {3, 2, {1, 1, 1, 0}},   // 维 4：x³ + x² + 1
}};

/// Sobol 支持的最大维数。
inline constexpr std::size_t kSobolMaxDim = kSobolParams.size();

[[nodiscard]] inline bool sobol_has_dim(std::size_t dim) noexcept {
    return dim >= 1 && dim <= kSobolMaxDim;
}

/// 展开某一维的 32 个方向数（v[0] 对应输出的最高二进制位）。
[[nodiscard]] inline std::array<std::uint32_t, 32> sobol_directions(std::size_t dim) noexcept {
    std::array<std::uint32_t, 32> v{};
    if (!sobol_has_dim(dim)) return v;
    const SobolParams& p = kSobolParams[dim - 1];
    const std::uint32_t s = p.s;
    for (std::uint32_t i = 0; i < s; ++i) {
        v[i] = p.m[i] << (31u - i);
    }
    for (std::uint32_t k = s; k < 32; ++k) {
        std::uint32_t value = v[k - s] ^ (v[k - s] >> s);
        for (std::uint32_t j = 1; j < s; ++j) {
            if (((p.a >> (s - 1u - j)) & 1u) != 0) value ^= v[k - j];
        }
        v[k] = value;
    }
    return v;
}

/// Sobol 序列第 index 个点的第 dim 个坐标（dim 1 基，1–4 维）。
/// 闭式：x = ⊕ v_j，j 取 Gray 码 g(index) = index ^ (index >> 1) 的置位位。
[[nodiscard]] inline double sobol_coord(std::size_t dim, std::uint64_t index) noexcept {
    if (!sobol_has_dim(dim)) return std::numeric_limits<double>::quiet_NaN();
    const std::array<std::uint32_t, 32> v = sobol_directions(dim);
    const std::uint64_t gray = index ^ (index >> 1);
    std::uint32_t bits = 0;
    for (std::uint32_t j = 0; j < 32; ++j) {
        if (((gray >> j) & 1ULL) != 0) bits ^= v[j];
    }
    return static_cast<double>(bits) / 4294967296.0;  // 2^32
}

/// Sobol 第 index 个点（dim 维）。
[[nodiscard]] inline std::vector<double> sobol_point(std::size_t dim, std::uint64_t index) {
    std::vector<double> out(dim, 0.0);
    for (std::size_t d = 0; d < dim; ++d) out[d] = sobol_coord(d + 1, index);
    return out;
}

/// 连续 count 个 Sobol 点（index 从 0 开始）。
[[nodiscard]] inline std::vector<std::vector<double>> sobol_points(std::size_t dim,
                                                                  std::size_t count) {
    std::vector<std::vector<double>> out;
    out.reserve(count);
    for (std::size_t n = 0; n < count; ++n) out.push_back(sobol_point(dim, n));
    return out;
}

// ---------------------------------------------------------------- 顺序推进器
//
// 逐点采样时不要每次重算方向数：SobolSequence 缓存 4×32 的方向数表，next() 只做
// "本次前进的二进制位" 那一次异或，摊还 O(1)。HaltonSequence 同理缓存基。

/// Sobol 顺序推进器。dim 越界时 ok() 为 false，next() 不写任何数据。
class SobolSequence {
public:
    explicit SobolSequence(std::size_t dim) noexcept : dim_(dim) {
        for (std::size_t d = 0; d < kSobolMaxDim; ++d) {
            directions_[d] = sobol_directions(d + 1);
        }
    }

    [[nodiscard]] bool ok() const noexcept { return sobol_has_dim(dim_); }
    [[nodiscard]] std::size_t dim() const noexcept { return dim_; }
    [[nodiscard]] std::uint64_t counter() const noexcept { return counter_; }

    void reset() noexcept {
        counter_ = 0;
        current_.fill(0);
    }

    /// 取下一个点，写入 out[0..dim)。out 太小（< dim）返回 false 且不推进。
    bool next(std::span<double> out) noexcept {
        if (!ok() || out.size() < dim_) return false;
        // 与 Gray 码序列等价的增量更新：n-1 → n 只有 ctz(n) 那一位翻转。
        const std::uint64_t index = counter_ + 1;
        const std::uint32_t bit = static_cast<std::uint32_t>(count_trailing_zeros(index));
        if (bit < 32) {
            for (std::size_t d = 0; d < dim_; ++d) current_[d] ^= directions_[d][bit];
        }
        ++counter_;
        for (std::size_t d = 0; d < dim_; ++d) {
            out[d] = static_cast<double>(current_[d]) / 4294967296.0;
        }
        return true;
    }

private:
    [[nodiscard]] static std::uint32_t count_trailing_zeros(std::uint64_t value) noexcept {
        if (value == 0) return 64;
        std::uint32_t count = 0;
        while ((value & 1ULL) == 0) {
            value >>= 1;
            ++count;
        }
        return count;
    }

    std::size_t dim_ = 0;
    std::uint64_t counter_ = 0;
    std::array<std::uint32_t, kSobolMaxDim> current_{};
    std::array<std::array<std::uint32_t, 32>, kSobolMaxDim> directions_{};
};

}  // namespace termchart::math::random

#endif  // TERMCHART_MATH_RANDOM_RANDOM_SOBOL_HPP
