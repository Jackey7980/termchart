// delaunay4.hpp —— 4D Delaunay 剖分（空外接超球枚举），header-only

//
// 判据而不是流程：Delaunay 剖分的胞恰好是"外接超球内部不含其它样本点"的 5 点组。
// 一般位置下这条判据与 Bowyer-Watson 的增量结果一致，但实现上不需要维护
// cavity/horizon，也不会因为插入顺序不同得到不同拓扑——所以这里直接枚举 C(n,5)，
// 每个 5 元组解一次 4×4 线性系统求外接球心，再逐个点验空。
//
// 代价 O(C(n,5)·n)，n 上限 max_points（默认 20，约 1.5e4 个元组）。
// 文档里写的"点数 ≤ 5×10^4 / Bowyer-Watson"在这个实现上不成立，据实登记：
// 超限返回 ok=false，提示降采样；要上 5e4 得换真正的增量实现。
//
// 退化：5 点共超平面（4×4 奇异）直接跳过该元组；共球输入（如超立方体顶点）
// 会产生重叠胞，volume() 随之偏大——需要时先给坐标加微小抖动。
#ifndef TERMCHART_MATH_SPATIAL4D_DELAUNAY4_HPP
#define TERMCHART_MATH_SPATIAL4D_DELAUNAY4_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/matrix/matrix_solve.hpp"
#include "termchart/math/spatial4d/mat5.hpp"
#include "termchart/math/spatial4d/simplex4.hpp"

namespace termchart::math::spatial4d {

struct Delaunay4 {
    std::vector<Vec4> points;
    std::vector<std::array<std::uint32_t, 5>> cells;  // 无序 5 元组：只有顶点序，没有朝向
    bool ok = false;
    const char* error = nullptr;

    [[nodiscard]] double volume() const noexcept {
        double total = 0.0;
        for (const auto& cell : cells) {
            Simplex4 simplex;
            for (std::size_t i = 0; i < 5; ++i) simplex.v[i] = points[cell[i]];
            total += simplex.volume();
        }
        return total;
    }
};

namespace detail {

/// 5 点的外接超球：解 2(p_i − p_0)·c = |p_i|² − |p_0|²（i = 1..4）。退化返回 false。
[[nodiscard]] inline bool circumsphere4(const std::array<Vec4, 5>& s, Vec4& center,
                                        double& radius2) {
    std::array<double, 16> a{};
    const double base_norm = s[0].dot(s[0]);
    for (std::size_t i = 1; i <= 4; ++i) {
        for (std::size_t col = 0; col < 4; ++col) {
            a[(i - 1) * 4 + col] = 2.0 * (s[i][col] - s[0][col]);
        }
    }
    std::vector<double> b(4, 0.0);
    for (std::size_t i = 1; i <= 4; ++i) b[i - 1] = s[i].dot(s[i]) - base_norm;
    std::vector<double> x(4, 0.0);
    const matrix::LuFactors factors = matrix::lu_decompose(a, 4);
    if (!factors.ok) return false;
    if (!matrix::lu_solve(factors, b, x)) return false;
    Vec4 c{};
    for (std::size_t i = 0; i < 4; ++i) c[i] = x[i];
    center = c;
    radius2 = (c - s[0]).dot(c - s[0]);
    return std::isfinite(radius2);
}

}  // namespace detail

[[nodiscard]] inline Delaunay4 delaunay4(const std::vector<Vec4>& input,
                                         std::size_t max_points = 20, double eps = 1e-9) {
    Delaunay4 result;
    for (const Vec4& p : input) {
        bool duplicate = false;
        for (const Vec4& q : result.points) {
            if ((p - q).dot(p - q) <= eps * eps) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) result.points.push_back(p);
    }
    const std::size_t n = result.points.size();
    if (n < 5) {
        result.error = "delaunay4: 至少需要 5 个仿射无关点";
        return result;
    }
    if (n > max_points) {
        result.error = "delaunay4: 点数超过上限（按 5 元组枚举），请先降采样";
        return result;
    }

    for (std::size_t a = 0; a + 4 < n; ++a) {
        for (std::size_t b = a + 1; b + 3 < n; ++b) {
            for (std::size_t c = b + 1; c + 2 < n; ++c) {
                for (std::size_t d = c + 1; d + 1 < n; ++d) {
                    for (std::size_t e = d + 1; e < n; ++e) {
                        const std::array<Vec4, 5> tuple{result.points[a], result.points[b],
                                                        result.points[c], result.points[d],
                                                        result.points[e]};
                        Vec4 center{};
                        double radius2 = 0.0;
                        if (!detail::circumsphere4(tuple, center, radius2)) continue;

                        bool empty = true;
                        const double tolerance = eps * (1.0 + radius2);
                        for (std::size_t k = 0; k < n && empty; ++k) {
                            if (k == a || k == b || k == c || k == d || k == e) continue;
                            const double distance2 =
                                (result.points[k] - center).dot(result.points[k] - center);
                            if (distance2 < radius2 - tolerance) empty = false;
                        }
                        if (!empty) continue;

                        result.cells.push_back({static_cast<std::uint32_t>(a),
                                                static_cast<std::uint32_t>(b),
                                                static_cast<std::uint32_t>(c),
                                                static_cast<std::uint32_t>(d),
                                                static_cast<std::uint32_t>(e)});
                    }
                }
            }
        }
    }

    if (result.cells.empty()) {
        result.error = "delaunay4: 没有找到有效的 5-胞（输入可能共超平面）";
        return result;
    }
    result.ok = true;
    return result;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_DELAUNAY4_HPP
