// math/matrix/affine2x3.hpp —— 2D 仿射变换（header-only）
//
// 用 3×3 齐次矩阵表达平移/缩放/旋转/剪切；行主序，列向量约定。
#ifndef TERMCHART_MATH_MATRIX_AFFINE2X3_HPP
#define TERMCHART_MATH_MATRIX_AFFINE2X3_HPP

#include <cmath>

#include "termchart/math/matrix/mat3.hpp"
#include "termchart/math/vec/unit.hpp"

namespace termchart::math::matrix {

template <class Scalar = double>
using Affine2x3 = Mat3<Scalar>;

template <class Scalar>
[[nodiscard]] constexpr Affine2x3<Scalar> translation(Scalar tx, Scalar ty) noexcept {
    Affine2x3<Scalar> out{};
    out(0, 0) = Scalar{1}; out(1, 1) = Scalar{1}; out(2, 2) = Scalar{1};
    out(0, 2) = tx; out(1, 2) = ty;
    return out;
}

template <class Scalar>
[[nodiscard]] constexpr Affine2x3<Scalar> scaling(Scalar sx, Scalar sy) noexcept {
    Affine2x3<Scalar> out{};
    out(0, 0) = sx; out(1, 1) = sy; out(2, 2) = Scalar{1};
    return out;
}

template <class Scalar>
[[nodiscard]] inline Affine2x3<Scalar> rotation_2d(Scalar radians) noexcept {
    Affine2x3<Scalar> out{};
    const Scalar c = static_cast<Scalar>(std::cos(radians));
    const Scalar s = static_cast<Scalar>(std::sin(radians));
    out(0, 0) = c; out(0, 1) = -s;
    out(1, 0) = s; out(1, 1) = c;
    out(2, 2) = Scalar{1};
    return out;
}

template <class Scalar>
[[nodiscard]] constexpr Affine2x3<Scalar> shearing(Scalar shx, Scalar shy) noexcept {
    Affine2x3<Scalar> out{};
    out(0, 0) = Scalar{1}; out(1, 1) = Scalar{1}; out(2, 2) = Scalar{1};
    out(0, 1) = shx; out(1, 0) = shy;
    return out;
}

// 点变换：齐次坐标 w=1；行列式为 0 时返回零向量。
template <class Scalar>
[[nodiscard]] constexpr vec::Unit<2, Scalar> transform_point(
    const Affine2x3<Scalar>& m, const vec::Unit<2, Scalar>& p) noexcept {
    Scalar w = m(2, 0) * p.x + m(2, 1) * p.y + m(2, 2);
    if (w == Scalar{}) return {};
    return {(m(0, 0) * p.x + m(0, 1) * p.y + m(0, 2)) / w,
            (m(1, 0) * p.x + m(1, 1) * p.y + m(1, 2)) / w};
}

}  // namespace termchart::math::matrix

#endif  // TERMCHART_MATH_MATRIX_AFFINE2X3_HPP
