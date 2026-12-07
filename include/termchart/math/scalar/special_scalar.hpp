// math/special_scalar.hpp —— 特殊标量函数（header-only）
//
// 既有 math/special.hpp 的 erf/gamma 仍留在 termchart::math 兼容入口（全仓调用点不改）；
// 本文件按结构文档要求落在 math::special 子命名空间，补 sigmoid/logit/softplus/sinc/阶乘/组合数。
#ifndef TERMCHART_MATH_SPECIAL_SCALAR_HPP
#define TERMCHART_MATH_SPECIAL_SCALAR_HPP

#include <cmath>
#include <cstddef>
#include <limits>

namespace termchart::math::special {

[[nodiscard]] inline double sigmoid(double x) noexcept {
    if (x >= 0.0) return 1.0 / (1.0 + std::exp(-x));
    const double e = std::exp(x);
    return e / (1.0 + e);  // 负数分支避免 exp(+大数) 溢出
}

[[nodiscard]] inline double logit(double p) noexcept {
    if (!(p > 0.0 && p < 1.0)) return std::copysign(std::numeric_limits<double>::infinity(), p - 0.5);
    return std::log(p / (1.0 - p));
}

[[nodiscard]] inline double softplus(double x) noexcept {
    if (x > 40.0) return x;                 // exp 会溢出，线性部分已足够精确
    return std::log1p(std::exp(x));
}

[[nodiscard]] inline double sinc(double x) noexcept {
    if (std::abs(x) < 1e-8) return 1.0;
    const double t = 3.14159265358979323846 * x;
    return std::sin(t) / t;
}

// 阶乘返回 double（20! 以内精确，超出用 inf 表示溢出而不是抛异常）。
[[nodiscard]] constexpr double factorial(unsigned n) noexcept {
    double result = 1.0;
    for (unsigned i = 2; i <= n; ++i) result *= static_cast<double>(i);
    return result;
}

// 组合数用乘法递推 + 对称性，避免先算大阶乘再相除的溢出。
[[nodiscard]] constexpr double binomial(std::size_t n, std::size_t k) noexcept {
    if (k > n) return 0.0;
    if (k > n / 2) k = n - k;
    double result = 1.0;
    for (std::size_t i = 1; i <= k; ++i) {
        result *= static_cast<double>(n - k + i) / static_cast<double>(i);
    }
    return result;
}

}  // namespace termchart::math::special

#endif  // TERMCHART_MATH_SPECIAL_SCALAR_HPP
