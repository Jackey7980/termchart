// math/random.hpp —— 可复现随机数（header-only）
//
// 不依赖 <random> 的全局状态：xorshift64* 单状态 RNG，同 seed 跨平台可复现。
#ifndef TERMCHART_MATH_RANDOM_HPP
#define TERMCHART_MATH_RANDOM_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace termchart::math::random {

class Rng {
public:
    explicit constexpr Rng(std::uint64_t seed = 0x9E3779B97F4A7C15ULL) noexcept
        : state_(seed == 0 ? 1ULL : seed) {}

    [[nodiscard]] constexpr std::uint64_t next_u64() noexcept {
        state_ ^= state_ >> 12;
        state_ ^= state_ << 25;
        state_ ^= state_ >> 27;
        return state_ * 2685821657736338717ULL;
    }
    [[nodiscard]] double uniform_real(double lo = 0.0, double hi = 1.0) noexcept {
        const double unit = static_cast<double>(next_u64() >> 11) /
                            static_cast<double>(1ULL << 53);
        return lo + unit * (hi - lo);
    }
    [[nodiscard]] std::int64_t uniform_int(std::int64_t lo, std::int64_t hi) noexcept {
        if (hi < lo) return lo;
        const std::uint64_t span = static_cast<std::uint64_t>(hi - lo) + 1ULL;
        return lo + static_cast<std::int64_t>(next_u64() % span);
    }
    [[nodiscard]] double gaussian(double mean = 0.0, double stddev = 1.0) noexcept {
        const double u1 = std::max(uniform_real(), std::numeric_limits<double>::min());
        const double u2 = uniform_real();
        return mean + stddev * std::sqrt(-2.0 * std::log(u1)) *
                      std::cos(2.0 * 3.14159265358979323846 * u2);
    }
    [[nodiscard]] double exponential(double lambda) noexcept {
        if (!(lambda > 0.0)) return 0.0;
        return -std::log(std::max(uniform_real(), std::numeric_limits<double>::min())) / lambda;
    }
    // Knuth 乘法法；lambda 很大时退化为高斯近似不精确，限制在 30 以内。
    [[nodiscard]] int poisson(double lambda) noexcept {
        if (!(lambda > 0.0)) return 0;
        if (lambda > 30.0) return static_cast<int>(gaussian(lambda, std::sqrt(lambda)));
        const double limit = std::exp(-lambda);
        double product = 1.0;
        int k = 0;
        do { ++k; product *= uniform_real(); } while (product > limit);
        return k - 1;
    }
    constexpr void seed(std::uint64_t value) noexcept { state_ = value == 0 ? 1ULL : value; }

private:
    std::uint64_t state_;
};

}  // namespace termchart::math::random

#endif  // TERMCHART_MATH_RANDOM_HPP
