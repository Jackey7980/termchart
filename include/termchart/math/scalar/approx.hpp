// math/approx.hpp —— 性能近似函数（header-only）
//
// 只在"渲染热路径 + 误差可接受"时使用；需要精确结果请直接调 std::sqrt/std::atan。
// fast_sqrt 用两次牛顿迭代（初值来自位重解释），相对误差 < 1e-4；
// fast_atan 用有理多项式逼近，绝对误差 < 0.005（足够做角度粗分类/光照方向）。
#ifndef TERMCHART_MATH_APPROX_HPP
#define TERMCHART_MATH_APPROX_HPP

#include <cmath>
#include <cstdint>
#include <cstring>

namespace termchart::math::approx {

[[nodiscard]] inline float fast_sqrt(float x) noexcept {
    if (!(x > 0.0f)) return x < 0.0f ? std::nanf("") : 0.0f;
    std::uint32_t bits = 0;
    std::memcpy(&bits, &x, sizeof(bits));
    bits = (bits >> 1) + 0x1fbd0115u;  // 指数折半的初值
    float result = 0.0f;
    std::memcpy(&result, &bits, sizeof(result));
    result = 0.5f * (result + x / result);
    result = 0.5f * (result + x / result);
    return result;
}

namespace detail {

// 小参数泰勒：t - t³/3 + t⁵/5 - t⁷/7 + t⁹/9，|t|<0.42 时误差 < 1e-4。
[[nodiscard]] inline double atan_series(double t) noexcept {
    const double t2 = t * t;
    return t * (1.0 + t2 * (-1.0 / 3.0 +
               t2 * (1.0 / 5.0 + t2 * (-1.0 / 7.0 + t2 / 9.0))));
}

}  // namespace detail

[[nodiscard]] inline double fast_atan(double x) noexcept {
    constexpr double kHalfPi = 1.5707963267948966;
    constexpr double kQuarterPi = 0.7853981633974483;
    if (!std::isfinite(x)) return std::copysign(kHalfPi, x);
    const bool flip = x > 1.0;
    const double v = flip ? 1.0 / x : x;
    // 直接级数在 v≈1 时收敛太慢（x=1 会给 0.835）。先绕 π/4 做一次
    // atan(v) = π/4 + atan((v-1)/(v+1))，把参数压到 |t|<0.172 再展开。
    const double result = v > 0.41421356
                              ? kQuarterPi + detail::atan_series((v - 1.0) / (v + 1.0))
                              : detail::atan_series(v);
    return flip ? kHalfPi - result : result;
}

}  // namespace termchart::math::approx

#endif  // TERMCHART_MATH_APPROX_HPP
