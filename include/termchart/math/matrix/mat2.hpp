// mat2 —— math/matrix/mat2.hpp —— 2×2 矩阵（header-only）
// math/matrix/mat2.hpp —— 2×2 矩阵（header-only）
#ifndef TERMCHART_MATH_MATRIX_MAT2_HPP
#define TERMCHART_MATH_MATRIX_MAT2_HPP

#include <cmath>

#include "termchart/math/matrix/matrix.hpp"

namespace termchart::math::matrix {

template <class Scalar = double>
using Mat2 = Matrix<2, 2, Scalar>;

template <class Scalar>
[[nodiscard]] constexpr Scalar determinant(const Mat2<Scalar>& m) noexcept {
    return m(0, 0) * m(1, 1) - m(0, 1) * m(1, 0);
}

// 奇异矩阵返回 false 且 out 不变（显式失败，不返回带 inf 的矩阵）。
template <class Scalar>
[[nodiscard]] constexpr bool inverse(const Mat2<Scalar>& m, Mat2<Scalar>& out) noexcept {
    const Scalar det = determinant(m);
    if (det == Scalar{}) return false;
    Mat2<Scalar> result{};
    result(0, 0) = m(1, 1) / det;
    result(0, 1) = -m(0, 1) / det;
    result(1, 0) = -m(1, 0) / det;
    result(1, 1) = m(0, 0) / det;
    out = result;
    return true;
}

// 2D 旋转矩阵（列向量约定）。
template <class Scalar>
[[nodiscard]] inline Mat2<Scalar> rotation(Scalar radians) noexcept {
    const Scalar c = static_cast<Scalar>(std::cos(radians));
    const Scalar s = static_cast<Scalar>(std::sin(radians));
    Mat2<Scalar> out{};
    out(0, 0) = c; out(0, 1) = -s;
    out(1, 0) = s; out(1, 1) = c;
    return out;
}

}  // namespace termchart::math::matrix

#endif  // TERMCHART_MATH_MATRIX_MAT2_HPP
