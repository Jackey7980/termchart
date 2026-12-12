// math/matrix/matrix.hpp —— 通用定长矩阵（header-only，L1）
//
// 行主序 Scalar data[Rows][Cols]；只放线性代数原语，不引入投影/相机语义。
// 4x4 已有 math::spatial3d::Mat4，本模板不替代它；2x2/3x3 从这里取别名。
#ifndef TERMCHART_MATH_MATRIX_MATRIX_HPP
#define TERMCHART_MATH_MATRIX_MATRIX_HPP

#include <cstddef>
#include <initializer_list>

namespace termchart::math::matrix {

template <std::size_t Rows, std::size_t Cols, class Scalar = double>
struct Matrix {
    Scalar data[Rows][Cols]{};

    constexpr Matrix() noexcept = default;

    // 行主序初始化：Matrix<2,3>{{{1,2,3},{4,5,6}}；维度不符的行/列补 0。
    constexpr Matrix(std::initializer_list<std::initializer_list<Scalar>> rows) noexcept {
        std::size_t r = 0;
        for (const auto& row : rows) {
            if (r >= Rows) break;
            std::size_t c = 0;
            for (const Scalar value : row) {
                if (c >= Cols) break;
                data[r][c++] = value;
            }
            ++r;
        }
    }

    [[nodiscard]] constexpr Scalar& operator()(std::size_t r, std::size_t c) noexcept {
        return data[r][c];
    }
    [[nodiscard]] constexpr const Scalar& operator()(std::size_t r, std::size_t c) const noexcept {
        return data[r][c];
    }

    [[nodiscard]] constexpr Matrix operator+(const Matrix& rhs) const noexcept {
        Matrix out{};
        for (std::size_t r = 0; r < Rows; ++r)
            for (std::size_t c = 0; c < Cols; ++c) out(r, c) = (*this)(r, c) + rhs(r, c);
        return out;
    }
    [[nodiscard]] constexpr Matrix operator-(const Matrix& rhs) const noexcept {
        Matrix out{};
        for (std::size_t r = 0; r < Rows; ++r)
            for (std::size_t c = 0; c < Cols; ++c) out(r, c) = (*this)(r, c) - rhs(r, c);
        return out;
    }
    [[nodiscard]] constexpr Matrix operator*(Scalar s) const noexcept {
        Matrix out{};
        for (std::size_t r = 0; r < Rows; ++r)
            for (std::size_t c = 0; c < Cols; ++c) out(r, c) = (*this)(r, c) * s;
        return out;
    }

    [[nodiscard]] constexpr Matrix<Cols, Rows, Scalar> transposed() const noexcept {
        Matrix<Cols, Rows, Scalar> out{};
        for (std::size_t r = 0; r < Rows; ++r)
            for (std::size_t c = 0; c < Cols; ++c) out(c, r) = (*this)(r, c);
        return out;
    }

    [[nodiscard]] static constexpr std::size_t rows() noexcept { return Rows; }
    [[nodiscard]] static constexpr std::size_t cols() noexcept { return Cols; }
};

template <std::size_t Rows, std::size_t N, std::size_t Cols, class Scalar>
[[nodiscard]] constexpr Matrix<Rows, Cols, Scalar> operator*(
    const Matrix<Rows, N, Scalar>& a, const Matrix<N, Cols, Scalar>& b) noexcept {
    Matrix<Rows, Cols, Scalar> out{};
    for (std::size_t r = 0; r < Rows; ++r) {
        for (std::size_t c = 0; c < Cols; ++c) {
            Scalar acc{};
            for (std::size_t k = 0; k < N; ++k) acc += a(r, k) * b(k, c);
            out(r, c) = acc;
        }
    }
    return out;
}

}  // namespace termchart::math::matrix

#endif  // TERMCHART_MATH_MATRIX_MATRIX_HPP
