// simplex4.hpp —— 4D 单纯形（5-cell）：体积 / 重心坐标 / 包含判定，header-only

//
// 4D 单纯形 = 5 个仿射无关的顶点张成的四维"四面体"。它既是 Delaunay 的单元，
// 也是 marching4 的基本切片单位（Kuhn 分解把超立方体切成 24 个 5-cell）。
//
// 体积：|det(v1−v0, v2−v0, v3−v0, v4−v0)| / 4!，4! = 24——三维里是 /6，
// 每加一维多除以 (新维数)，别照抄三维的常数。
//
// 失败形态：顶点退化（行列式 ~0）时 barycentric() 返回 false 且不写 out，
// contains() 返回 false；不抛异常。
#ifndef TERMCHART_MATH_SPATIAL4D_SIMPLEX4_HPP
#define TERMCHART_MATH_SPATIAL4D_SIMPLEX4_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/matrix/matrix_solve.hpp"
#include "termchart/math/spatial4d/cross4.hpp"
#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

struct Simplex4 {
    std::array<Vec4, 5> v{};

    [[nodiscard]] Vec4 centroid() const noexcept {
        Vec4 sum{};
        for (const Vec4& p : v) sum += p;
        return sum * 0.2;
    }

    /// 4D 体积 = |det| / 24。
    [[nodiscard]] double volume() const noexcept {
        const Vec4 a = v[1] - v[0];
        const Vec4 b = v[2] - v[0];
        const Vec4 c = v[3] - v[0];
        const Vec4 d = v[4] - v[0];
        const double det = a[0] * (b[1] * (c[2] * d[3] - c[3] * d[2]) -
                                   b[2] * (c[1] * d[3] - c[3] * d[1]) +
                                   b[3] * (c[1] * d[2] - c[2] * d[1])) -
                           a[1] * (b[0] * (c[2] * d[3] - c[3] * d[2]) -
                                   b[2] * (c[0] * d[3] - c[3] * d[0]) +
                                   b[3] * (c[0] * d[2] - c[2] * d[0])) +
                           a[2] * (b[0] * (c[1] * d[3] - c[3] * d[1]) -
                                   b[1] * (c[0] * d[3] - c[3] * d[0]) +
                                   b[3] * (c[0] * d[1] - c[1] * d[0])) -
                           a[3] * (b[0] * (c[1] * d[2] - c[2] * d[1]) -
                                   b[1] * (c[0] * d[2] - c[2] * d[0]) +
                                   b[2] * (c[0] * d[1] - c[1] * d[0]));
        return std::abs(det) / 24.0;
    }

    /// 重心坐标 λ0..λ4（和为 1）。退化时返回 false。
    [[nodiscard]] bool barycentric(const Vec4& p, std::array<double, 5>& out) const {
        // p = v0 + Σ_{i=1..4} λ_i (v_i − v0)，解 4×4；λ0 = 1 − Σλ_i
        std::array<double, 16> a{};
        for (std::size_t col = 1; col <= 4; ++col) {
            const Vec4 d = v[col] - v[0];
            for (std::size_t row = 0; row < 4; ++row) a[row * 4 + (col - 1)] = d[row];
        }
        const Vec4 rhs = p - v[0];
        std::vector<double> b{rhs[0], rhs[1], rhs[2], rhs[3]};
        std::vector<double> x(4, 0.0);
        const matrix::LuFactors factors = matrix::lu_decompose(a, 4);
        if (!factors.ok) return false;
        if (!matrix::lu_solve(factors, b, x)) return false;
        double rest = 0.0;
        for (std::size_t i = 0; i < 4; ++i) {
            out[i + 1] = x[i];
            rest += x[i];
        }
        out[0] = 1.0 - rest;
        return true;
    }

    /// 点是否在单纯形内（重心坐标全 ≥ −eps）。
    [[nodiscard]] bool contains(const Vec4& p, double eps = 1e-9) const {
        std::array<double, 5> lambda{};
        if (!barycentric(p, lambda)) return false;
        for (double value : lambda) {
            if (value < -eps) return false;
        }
        return true;
    }

    /// 第 i 个面（去掉第 i 个顶点后的 4 个顶点）。
    [[nodiscard]] std::array<Vec4, 4> facet(std::size_t i) const {
        std::array<Vec4, 4> out{};
        std::size_t k = 0;
        for (std::size_t j = 0; j < 5; ++j) {
            if (j == i) continue;
            out[k++] = v[j];
        }
        return out;
    }

    /// 第 i 个面的外法向（朝向被去掉的顶点）。退化时返回零向量。
    [[nodiscard]] Vec4 facet_normal(std::size_t i) const {
        const std::array<Vec4, 4> f = facet(i);
        Vec4 n = cross4(f[1] - f[0], f[2] - f[0], f[3] - f[0]);
        const double len = n.length();
        if (!(len > 0.0)) return Vec4{};
        n = n / len;
        if (n.dot(v[i] - f[0]) > 0.0) n = -n;  // 指向被去掉的顶点 = 朝外
        return n;
    }
};

/// 标准 4D 单纯形：v0 = 原点，v_i = scale·e_i。
[[nodiscard]] inline Simplex4 unit_simplex4(double scale = 1.0) noexcept {
    Simplex4 simplex;
    simplex.v[0] = Vec4{0.0, 0.0, 0.0, 0.0};
    for (std::size_t i = 0; i < 4; ++i) {
        Vec4 p{};
        p[i] = scale;
        simplex.v[i + 1] = p;
    }
    return simplex;
}

/// 给定 5 个顶点构造单纯形（不做仿射无关性检查；退化由 volume()/barycentric() 体现）。
[[nodiscard]] inline Simplex4 make_simplex4(std::span<const Vec4> points) noexcept {
    Simplex4 simplex;
    for (std::size_t i = 0; i < 5 && i < points.size(); ++i) simplex.v[i] = points[i];
    return simplex;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_SIMPLEX4_HPP
