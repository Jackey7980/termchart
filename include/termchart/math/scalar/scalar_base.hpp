// math/scalar_base.hpp —— 标量数值安全与比较（header-only）
//
// 口径：
//   * 全部 constexpr / noexcept，热路径直接内联；
//   * NaN 不做"聪明"处理：clamp/wrap/remap 遇 NaN 原样返回 NaN，调用方显式判；
//   * safe_div 的 0 分母返回 fallback，不产生 inf/NaN 污染图表数据。
#ifndef TERMCHART_MATH_SCALAR_BASE_HPP
#define TERMCHART_MATH_SCALAR_BASE_HPP

#include <cmath>
#include <type_traits>

namespace termchart::math::scalar {

template <class T>
[[nodiscard]] constexpr int sign(T value) noexcept {
    return value < T{} ? -1 : (value > T{} ? 1 : 0);
}

// 相对 + 绝对双阈值近似相等；NaN 永不相等。
template <class T>
[[nodiscard]] constexpr bool approx_eq(T a, T b, T epsilon = T{1e-9}) noexcept {
    if constexpr (std::is_floating_point_v<T>) {
        if (std::isnan(a) || std::isnan(b)) return false;
    }
    const T diff = a < b ? b - a : a - b;
    const T scale = a < b ? b : a;
    return diff <= epsilon * (T{1} + (scale < T{} ? -scale : scale));
}

template <class T>
[[nodiscard]] constexpr T clamp(T v, T lo, T hi) noexcept {
    return v < lo ? lo : (v > hi ? hi : v);
}

// 把 v 折进 [lo, hi)；hi <= lo 时返回 lo（退化区间不产生 NaN）。
template <class T>
[[nodiscard]] constexpr T wrap(T v, T lo, T hi) noexcept {
    if (!(hi > lo)) return lo;
    const T span = hi - lo;
    T result = v - lo;
    result -= static_cast<T>(std::floor(static_cast<double>(result) / static_cast<double>(span))) * span;
    return result + lo;
}

// 把 v 从 [in_lo, in_hi] 线性映到 [out_lo, out_hi]；退化输入区间返回 out_lo。
template <class T>
[[nodiscard]] constexpr T remap(T v, T in_lo, T in_hi, T out_lo, T out_hi) noexcept {
    if (!(in_hi > in_lo)) return out_lo;
    return out_lo + (v - in_lo) * (out_hi - out_lo) / (in_hi - in_lo);
}

// 小数部分，恒在 [0,1)，负数也如此（与 std::modf 的符号不同）。
template <class T>
[[nodiscard]] constexpr T frac(T v) noexcept {
    return v - static_cast<T>(std::floor(static_cast<double>(v)));
}

template <class T>
[[nodiscard]] constexpr T safe_div(T numerator, T denominator, T fallback = T{}) noexcept {
    return denominator == T{} ? fallback : numerator / denominator;
}

}  // namespace termchart::math::scalar

#endif  // TERMCHART_MATH_SCALAR_BASE_HPP
