// mat3 —— math/matrix/mat3.hpp —— 3×3 矩阵（header-only）
// math/matrix/mat3.hpp —— 3×3 矩阵（header-only）
#ifndef TERMCHART_MATH_MATRIX_MAT3_HPP
#define TERMCHART_MATH_MATRIX_MAT3_HPP

#include "termchart/math/matrix/matrix.hpp"

namespace termchart::math::matrix {

template <class Scalar = double>
using Mat3 = Matrix<3, 3, Scalar>;

template <class Scalar>
[[nodiscard]] constexpr Scalar determinant(const Mat3<Scalar>& m) noexcept {
    return m(0, 0) * (m(1, 1) * m(2, 2) - m(1, 2) * m(2, 1))
         - m(0, 1) * (m(1, 0) * m(2, 2) - m(1, 2) * m(2, 0))
         + m(0, 2) * (m(1, 0) * m(2, 1) - m(1, 1) * m(2, 0));
}

template <class Scalar>
[[nodiscard]] constexpr bool inverse(const Mat3<Scalar>& m, Mat3<Scalar>& out) noexcept {
    const Scalar det = determinant(m);
    if (det == Scalar{}) return false;
    Mat3<Scalar> result{};
    for (std::size_t r = 0; r < 3; ++r) {
        for (std::size_t c = 0; c < 3; ++c) {
            const std::size_t r1 = (r + 1) % 3, r2 = (r + 2) % 3;
            const std::size_t c1 = (c + 1) % 3, c2 = (c + 2) % 3;
            result(c, r) = (m(r1, c1) * m(r2, c2) - m(r1, c2) * m(r2, c1)) / det;
        }
    }
    out = result;
    return true;
}

}  // namespace termchart::math::matrix

#endif  // TERMCHART_MATH_MATRIX_MAT3_HPP
