// math/scalar/poly.hpp —— M1 内核：Horner 多项式求值（纯函数，无状态）
//
// 位置依据（style-motion-linkage 设计 v0.5 §4.2 内核表）：所有"按幂展开"的
// 曲线（Back / Power 家族 / 矩阵展开）共用这一份 Horner 求值，禁止在各缓动
// 里重复展开公式——改一次口径要改一处，不是 63 处。
//
// 口径：系数按**降幂**排列（coef[0] 是最高次），与教科书写法一致；输入不
// 钳位（钳位是缓动层的契约，见 math/scalar/easing.hpp）。
#ifndef TERMCHART_MATH_SCALAR_POLY_HPP
#define TERMCHART_MATH_SCALAR_POLY_HPP

#include <cstddef>
#include <span>

namespace termchart::math {

// Horner 求值：sum(coef[i] * x^(n-1-i))。空系数表返回 0。
[[nodiscard]] inline double horner(std::span<const double> coef, double x) noexcept {
    double y = 0.0;
    for (std::size_t i = 0; i < coef.size(); ++i) {
        y = y * x + coef[i];
    }
    return y;
}

// 整数幂连乘：x^0 == 1；x^n 按平方-乘法的朴素连乘实现（n 通常 ≤ 10）。
[[nodiscard]] inline double ipow(double x, unsigned n) noexcept {
    double y = 1.0;
    for (unsigned i = 0; i < n; ++i) {
        y *= x;
    }
    return y;
}

}  // namespace termchart::math

#endif  // TERMCHART_MATH_SCALAR_POLY_HPP
