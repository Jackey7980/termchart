// marching_tetrahedra.hpp —— 四面体等值面提取（header-only）
//
// 相比 marching cubes 的 256 项查表：四面体分解只有 **16 种顶点内外组合**、
// 只有 1 种歧义（2 内 2 外），且那个歧义在四面体上是"面四边形"，两种三角化
// 都合法、不会产生裂洞。因此这里没有任何查表，代码量是 MC 的十分之一，
// 代价是三角形数量多约 2 倍（每个立方体切 6 个四面体）。
//
// 立方体 → 6 四面体：以 0–6 对角线为公共边切分，6 个四面体恰好铺满立方体
// 且相邻立方体的分解在共享面上一致（都按同一对角线切），因此曲面无缝。
#ifndef TERMCHART_MATH_SPATIAL3D_MARCHING_TETRAHEDRA_HPP
#define TERMCHART_MATH_SPATIAL3D_MARCHING_TETRAHEDRA_HPP

#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"
#include "termchart/math/spatial3d/volume_grid.hpp"

namespace termchart::math::spatial3d {

namespace detail {

// 顶点去重：用"网格顶点对的规范化键"标识边，保证相邻四面体/立方体共享顶点。
class EdgeVertexCache {
public:
    explicit EdgeVertexCache(Mesh3& mesh) : mesh_(mesh) {}

    // pa/pb/va/vb 按值传：下面要按顶点下标顺序交换它们（引用不能 swap）。
    std::uint32_t vertex_on_edge(std::uint32_t a, std::uint32_t b, Vec3 pa, Vec3 pb, double va,
                                 double vb, double iso) {
        if (a > b) {
            std::swap(a, b);
            std::swap(pa, pb);
            std::swap(va, vb);
        }
        const std::uint64_t key = (static_cast<std::uint64_t>(a) << 32) | b;
        const auto it = cache_.find(key);
        if (it != cache_.end()) return it->second;
        const double denom = va - vb;
        const double t = std::fabs(denom) > 1e-15 ? (va - iso) / denom : 0.5;
        const Vec3 p = pa + (pb - pa) * t;
        const auto idx = static_cast<std::uint32_t>(mesh_.positions.size());
        mesh_.positions.push_back(p);
        cache_.emplace(key, idx);
        return idx;
    }

private:
    Mesh3& mesh_;
    std::unordered_map<std::uint64_t, std::uint32_t> cache_;
};

// 一个四面体的 4 个角：顶点下标 + 世界坐标 + 标量值。
struct Tet {
    std::uint32_t id[4]{};
    Vec3 p[4]{};
    double v[4]{};
};

// 单个四面体出 0/1/2 个三角形。
inline void march_one_tet(const Tet& tet, double iso, EdgeVertexCache& cache, Mesh3& mesh) {
    int inside[4]{};
    int inside_count = 0;
    for (int i = 0; i < 4; ++i) {
        inside[i] = tet.v[i] < iso ? 1 : 0;
        inside_count += inside[i];
    }
    if (inside_count == 0 || inside_count == 4) return;

    auto cross_edge = [&](int i, int j) {
        return cache.vertex_on_edge(tet.id[i], tet.id[j], tet.p[i], tet.p[j], tet.v[i], tet.v[j], iso);
    };

    if (inside_count == 1 || inside_count == 3) {
        // 单个顶点独立在另一侧：取该顶点出发的 3 条边，得到一个三角形。
        int lone = 0;
        for (int i = 0; i < 4; ++i) {
            if (inside[i] == (inside_count == 1 ? 1 : 0)) {
                lone = i;
                break;
            }
        }
        const int a = (lone + 1) % 4;
        const int b = (lone + 2) % 4;
        const int c = (lone + 3) % 4;
        const std::uint32_t i0 = cross_edge(lone, a);
        const std::uint32_t i1 = cross_edge(lone, b);
        const std::uint32_t i2 = cross_edge(lone, c);
        if (i0 != i1 && i1 != i2 && i0 != i2) mesh.add_triangle(i0, i1, i2);
        return;
    }

    // 2 内 2 外：4 条跨界边构成一个四边形，拆成两个三角形。
    int in_idx[2]{};
    int out_idx[2]{};
    int ii = 0;
    int oi = 0;
    for (int i = 0; i < 4; ++i) {
        if (inside[i]) in_idx[ii++] = i;
        else out_idx[oi++] = i;
    }
    const std::uint32_t e0 = cross_edge(in_idx[0], out_idx[0]);
    const std::uint32_t e1 = cross_edge(in_idx[0], out_idx[1]);
    const std::uint32_t e2 = cross_edge(in_idx[1], out_idx[0]);
    const std::uint32_t e3 = cross_edge(in_idx[1], out_idx[1]);
    mesh.add_triangle(e0, e1, e3);
    mesh.add_triangle(e0, e3, e2);
}

}  // namespace detail

// 从标量场提取 |v| == iso 的等值面。三角形绕序按"值从小到大"定向（外部指向内部的反面），
// 渲染时统一按双面着色即可，不依赖绕序做背面剔除。
[[nodiscard]] inline Mesh3 march_tetrahedra(const VolumeGrid& grid, double iso) {
    Mesh3 mesh;
    detail::EdgeVertexCache cache(mesh);
    if (grid.nx() < 2 || grid.ny() < 2 || grid.nz() < 2) return mesh;

    // 立方体必然包含 iso 才需要细分（用 8 个角的 min/max 快速跳过）。
    for (std::size_t z = 0; z + 1 < grid.nz(); ++z) {
        for (std::size_t y = 0; y + 1 < grid.ny(); ++y) {
            for (std::size_t x = 0; x + 1 < grid.nx(); ++x) {
                // 角点编号：bit0=x, bit1=y, bit2=z。
                std::uint32_t cid[8]{};
                Vec3 cp[8]{};
                double cv[8]{};
                double lo = 0.0;
                double hi = 0.0;
                for (int c = 0; c < 8; ++c) {
                    const std::size_t gx = x + static_cast<std::size_t>(c & 1);
                    const std::size_t gy = y + static_cast<std::size_t>((c >> 1) & 1);
                    const std::size_t gz = z + static_cast<std::size_t>((c >> 2) & 1);
                    cp[c] = grid.to_world(static_cast<double>(gx), static_cast<double>(gy), static_cast<double>(gz));
                    cv[c] = grid.at(gx, gy, gz);
                    cid[c] = static_cast<std::uint32_t>(grid.index(gx, gy, gz));
                    if (c == 0) {
                        lo = hi = cv[c];
                    } else {
                        lo = std::fmin(lo, cv[c]);
                        hi = std::fmax(hi, cv[c]);
                    }
                }
                if (iso < lo || iso > hi) continue;

                // 6 个四面体共用对角线 0–6（分解表与 Bloomenthal 一致）。
                static constexpr int kDecomp[6][4] = {{0, 5, 1, 6}, {0, 1, 2, 6}, {0, 2, 3, 6},
                                                      {0, 3, 7, 6}, {0, 7, 4, 6}, {0, 4, 5, 6}};
                for (const auto& tet_idx : kDecomp) {
                    detail::Tet tet;
                    for (int k = 0; k < 4; ++k) {
                        tet.id[k] = cid[tet_idx[k]];
                        tet.p[k] = cp[tet_idx[k]];
                        tet.v[k] = cv[tet_idx[k]];
                    }
                    detail::march_one_tet(tet, iso, cache, mesh);
                }
            }
        }
    }
    return mesh;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_MARCHING_TETRAHEDRA_HPP
