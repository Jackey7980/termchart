// math/matrix/mat4.hpp —— 4×4 矩阵（header-only）
//
// 只做纯矩阵代数：Mat4 是通用 `Matrix<4, 4, Scalar>` 的别名，行列式与逆用带
// 部分主元的高斯消元。3D/4D 的变换语义（平移/投影/四元数）在 math/spatial3d、math/spatial4d（L1），
// 本层不能反向依赖它们（math 是 L1），否则 check_layers 直接拦。
#ifndef TERMCHART_MATH_MATRIX_MAT4_HPP
#define TERMCHART_MATH_MATRIX_MAT4_HPP

#include <cstddef>

#include "termchart/math/matrix/matrix.hpp"

namespace termchart::math::matrix {

template <class Scalar = double>
using Mat4 = Matrix<4, 4, Scalar>;

namespace detail {

// 绝对值比较：不引 <cmath>，标量模板也能编译。
template <class Scalar>
[[nodiscard]] constexpr Scalar abs_of(Scalar v) noexcept {
    return v < Scalar{} ? -v : v;
}

template <class Scalar>
[[nodiscard]] constexpr Scalar det_impl(Matrix<4, 4, Scalar> w) noexcept {
    Scalar det = Scalar{1};
    for (std::size_t col = 0; col < 4; ++col) {
        std::size_t pivot = col;
        for (std::size_t r = col + 1; r < 4; ++r) {
            if (abs_of(w(r, col)) > abs_of(w(pivot, col))) pivot = r;
        }
        if (w(pivot, col) == Scalar{}) return Scalar{};
        if (pivot != col) {
            for (std::size_t c = 0; c < 4; ++c) {
                const Scalar t = w(col, c);
                w(col, c) = w(pivot, c);
                w(pivot, c) = t;
            }
            det = -det;
        }
        det *= w(col, col);
        for (std::size_t r = col + 1; r < 4; ++r) {
            const Scalar factor = w(r, col) / w(col, col);
            for (std::size_t c = col; c < 4; ++c) w(r, c) -= factor * w(col, c);
        }
    }
    return det;
}

}  // namespace detail

template <class Scalar>
[[nodiscard]] constexpr Scalar determinant(const Mat4<Scalar>& m) noexcept {
    return detail::det_impl<Scalar>(m);
}

// 高斯-约当求逆：奇异（主元为 0）返回 false 且不写 out，与 mat3.hpp 口径一致。
template <class Scalar>
[[nodiscard]] constexpr bool inverse(const Mat4<Scalar>& m, Mat4<Scalar>& out) noexcept {
    Matrix<4, 8, Scalar> w{};
    for (std::size_t r = 0; r < 4; ++r) {
        for (std::size_t c = 0; c < 4; ++c) w(r, c) = m(r, c);
        w(r, 4 + r) = Scalar{1};
    }
    for (std::size_t col = 0; col < 4; ++col) {
        std::size_t pivot = col;
        for (std::size_t r = col + 1; r < 4; ++r) {
            if (detail::abs_of(w(r, col)) > detail::abs_of(w(pivot, col))) pivot = r;
        }
        if (w(pivot, col) == Scalar{}) return false;
        if (pivot != col) {
            for (std::size_t c = 0; c < 8; ++c) {
                const Scalar t = w(col, c);
                w(col, c) = w(pivot, c);
                w(pivot, c) = t;
            }
        }
        const Scalar inv_pivot = Scalar{1} / w(col, col);
        for (std::size_t c = 0; c < 8; ++c) w(col, c) *= inv_pivot;
        for (std::size_t r = 0; r < 4; ++r) {
            if (r == col) continue;
            const Scalar factor = w(r, col);
            if (factor == Scalar{}) continue;
            for (std::size_t c = 0; c < 8; ++c) w(r, c) -= factor * w(col, c);
        }
    }
    Mat4<Scalar> result{};
    for (std::size_t r = 0; r < 4; ++r) {
        for (std::size_t c = 0; c < 4; ++c) result(r, c) = w(r, 4 + c);
    }
    out = result;
    return true;
}

}  // namespace termchart::math::matrix

#endif  // TERMCHART_MATH_MATRIX_MAT4_HPP
