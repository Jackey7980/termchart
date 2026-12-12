// polytope4.hpp —— 4D 正多胞体线框生成（header-only）
//
// chart/spatial4d/wire.hpp 要的是「顶点表 + 边表」，此前没有任何库内生成器：
// 超立方体的 16 顶点 / 32 边是在 examples/74、examples/75 与 gui_win32 demo 里
// 各手写一遍的。这里把几何收进 math 层，示例与 GUI 只消费。
//
// 四个正多胞体（都按"所有边长 = edge_length"输出，具体尺度由参数定，默认 2.0）：
//   4-cube   {4,3,3}  tesseract4  16 顶点 / 32 边（4-正则）
//   4-simplex{3,3,3}  simplex4     5 顶点 / 10 边（5-cell，完全图）
//   16-cell  {3,3,4}  cell16_4     8 顶点 / 24 边（6-正则，超八面体）
//   24-cell  {3,4,3}  cell24_4    24 顶点 / 96 边（8-正则，唯一自对偶）
//
// 只产线框，不产面/胞：终端线框渲染只用边，面级数据（4D 光栅化所需）等真有消费者再加。
#ifndef TERMCHART_MATH_SPATIAL4D_POLYTOPE4_HPP
#define TERMCHART_MATH_SPATIAL4D_POLYTOPE4_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/math/vec/vec4.hpp"

namespace termchart::math::spatial4d {

using Vec4 = vec::Vec4;

// 一条边 = 顶点索引对（first < second）。与 chart::spatial4d::Edge 完全同型，
// 因此可以直接喂 wire4d(verts, edges, ...) 而不需要转换。
using Edge4 = std::pair<std::uint32_t, std::uint32_t>;

struct Polytope4 {
    std::vector<Vec4> vertices;
    std::vector<Edge4> edges;

    [[nodiscard]] std::size_t vertex_count() const noexcept { return vertices.size(); }
    [[nodiscard]] std::size_t edge_count() const noexcept { return edges.size(); }

    // 每个顶点的度数。正多胞体应当全部相等（4-正则/6-正则/…），
    // 这是"边表生成对不对"最便宜的自检，测试也用它。
    [[nodiscard]] std::vector<std::uint32_t> degrees() const {
        std::vector<std::uint32_t> out(vertices.size(), 0);
        for (const Edge4& e : edges) {
            if (e.first < out.size()) ++out[e.first];
            if (e.second < out.size()) ++out[e.second];
        }
        return out;
    }
};

namespace detail {

// 统一出口：按 raw_edge_length 把原始坐标缩放到 edge_length，再枚举索引对跑邻接判据。
// 邻接判据一律作用在**原始坐标**上（整数/√2 尺度），避免缩放后的浮点比较。
template <typename Adjacent>
Polytope4 build_polytope4(const std::vector<Vec4>& raw, double raw_edge_length, double edge_length,
                          const Adjacent& adjacent) {
    Polytope4 out;
    const double s = (raw_edge_length > 1e-12) ? edge_length / raw_edge_length : 1.0;
    out.vertices.reserve(raw.size());
    for (const Vec4& v : raw) {
        out.vertices.push_back(Vec4{v[0] * s, v[1] * s, v[2] * s, v[3] * s});
    }
    const auto n = static_cast<std::uint32_t>(raw.size());
    for (std::uint32_t i = 0; i < n; ++i) {
        for (std::uint32_t j = i + 1; j < n; ++j) {
            if (adjacent(i, j)) out.edges.emplace_back(i, j);
        }
    }
    return out;
}

}  // namespace detail

// 超立方体（tesseract，{4,3,3}）：16 个 (±1,±1,±1,±1)，边长 2 → 缩放到 edge_length。
// 邻接 = 只有一个坐标符号不同（索引异或值是 2 的幂）。
[[nodiscard]] inline Polytope4 tesseract4(double edge_length = 2.0) {
    std::vector<Vec4> raw;
    raw.reserve(16);
    for (int m = 0; m < 16; ++m) {
        const auto bit = [m](int b) { return ((m >> b) & 1) ? 1.0 : -1.0; };
        raw.push_back(Vec4{bit(0), bit(1), bit(2), bit(3)});
    }
    return detail::build_polytope4(raw, 2.0, edge_length, [](std::uint32_t i, std::uint32_t j) {
        const std::uint32_t diff = i ^ j;
        return diff != 0u && (diff & (diff - 1u)) == 0u;  // 汉明距离 1
    });
}

// 正五胞体（5-cell，{3,3,3}）：5 个等距点，未缩放边长 √2、质心在原点。
// 构造：R⁵ 的 5 个标准基减去质心后落在超平面 Σx=0 内，再用该超平面的 Helmert
// 正交基投影到 R⁴，距离因此严格保持。第 k 个顶点在第 j 个坐标上的分量就是
// Helmert 行 (1,1,…,1,−j,0,…)/√(j(j+1)) 的第 k 项。
// 注意：不能「只取前 4 个坐标」——那不是正交投影，会把 5 个点压得不等距。
[[nodiscard]] inline Polytope4 simplex4(double edge_length = 2.0) {
    std::vector<Vec4> raw;
    raw.reserve(5);
    for (int k = 0; k < 5; ++k) {
        double x[4] = {0.0, 0.0, 0.0, 0.0};
        for (int j = 0; j < 4; ++j) {
            const int jj = j + 1;  // Helmert 行号 1..4（R⁵ → R⁴ 取前 4 行）
            double h = 0.0;
            if (k < jj) {
                h = 1.0;
            } else if (k == jj) {
                h = -static_cast<double>(jj);
            }
            x[j] = h / std::sqrt(static_cast<double>(jj * (jj + 1)));
        }
        raw.push_back(Vec4{x[0], x[1], x[2], x[3]});
    }
    return detail::build_polytope4(raw, std::sqrt(2.0), edge_length,
                                   [](std::uint32_t, std::uint32_t) { return true; });
}

// 超八面体（16-cell，{3,3,4}）：8 个 (±1,0,0,0) 的排列，边长 √2。
// 索引按「轴 × 符号」排，相反点（i^1）不相邻 → 每点 6 邻，共 24 边。
[[nodiscard]] inline Polytope4 cell16_4(double edge_length = 2.0) {
    std::vector<Vec4> raw;
    raw.reserve(8);
    for (int axis = 0; axis < 4; ++axis) {
        for (int sign = -1; sign <= 1; sign += 2) {
            double c[4] = {0.0, 0.0, 0.0, 0.0};
            c[axis] = static_cast<double>(sign);
            raw.push_back(Vec4{c[0], c[1], c[2], c[3]});
        }
    }
    return detail::build_polytope4(
        raw, std::sqrt(2.0), edge_length,
        [](std::uint32_t i, std::uint32_t j) { return (i ^ j) != 1u; });
}

// 24-cell（{3,4,3}）：24 个 (±1,±1,0,0) 的排列，边长 √2，每点 8 邻 → 96 边。
// 邻接判据：原始整数坐标下距离² 恰为 2（其余可能值 4/6/8 都非边）。
[[nodiscard]] inline Polytope4 cell24_4(double edge_length = 2.0) {
    std::vector<Vec4> raw;
    raw.reserve(24);
    for (int a = 0; a < 4; ++a) {
        for (int b = a + 1; b < 4; ++b) {
            for (int sa = -1; sa <= 1; sa += 2) {
                for (int sb = -1; sb <= 1; sb += 2) {
                    double c[4] = {0.0, 0.0, 0.0, 0.0};
                    c[a] = static_cast<double>(sa);
                    c[b] = static_cast<double>(sb);
                    raw.push_back(Vec4{c[0], c[1], c[2], c[3]});
                }
            }
        }
    }
    return detail::build_polytope4(
        raw, std::sqrt(2.0), edge_length, [&raw](std::uint32_t i, std::uint32_t j) {
            double d2 = 0.0;
            for (int k = 0; k < 4; ++k) {
                const double d = raw[i][static_cast<std::size_t>(k)] - raw[j][static_cast<std::size_t>(k)];
                d2 += d * d;
            }
            return std::fabs(d2 - 2.0) < 1e-12;
        });
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_POLYTOPE4_HPP
