// math/matrix/decompose.hpp —— 2D 仿射矩阵分解（header-only）
//
// 提取平移 / 缩放 / 旋转 / 剪切：M = T(x,y) · R(θ) · Sh(sx,sy) · Sc。
// 采用 Gram-Schmidt：列向量归一化得到旋转，剩余点积得到剪切，列长得到缩放。
#ifndef TERMCHART_MATH_MATRIX_DECOMPOSE_HPP
#define TERMCHART_MATH_MATRIX_DECOMPOSE_HPP

#include <cmath>

#include "termchart/math/matrix/mat2x3.hpp"

namespace termchart::math::matrix {

template <class Scalar>
struct Decomposed2 {
    vec::Unit<2, Scalar> translation{};
    vec::Unit<2, Scalar> scale{};
    vec::Unit<2, Scalar> shear{};  // (shx, shy)
    Scalar rotation = Scalar{};  // 弧度
    bool valid = false;
};

template <class Scalar>
[[nodiscard]] inline Decomposed2<Scalar> decompose_affine(const Affine2x3<Scalar>& m) noexcept {
    Decomposed2<Scalar> out;
    out.translation = {m(0, 2), m(1, 2)};
    const Scalar sx = static_cast<Scalar>(std::hypot(m(0, 0), m(1, 0)));
    if (sx == Scalar{}) return out;
    const Scalar cos_a = m(0, 0) / sx;
    const Scalar sin_a = m(1, 0) / sx;
    out.rotation = static_cast<Scalar>(std::atan2(sin_a, cos_a));
    out.shear.x = (m(0, 0) * m(0, 1) + m(1, 0) * m(1, 1)) / (sx * sx);
    const Scalar sy = static_cast<Scalar>(std::sqrt(m(0, 1) * m(0, 1) + m(1, 1) * m(1, 1)));
    out.scale = {sx, sy};
    out.shear.y = Scalar{};
    out.valid = m(2, 0) == Scalar{} && m(2, 1) == Scalar{} && m(2, 2) != Scalar{};
    return out;
}

}  // namespace termchart::math::matrix

#endif  // TERMCHART_MATH_MATRIX_DECOMPOSE_HPP
