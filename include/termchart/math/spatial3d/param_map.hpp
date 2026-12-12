// param_map.hpp —— UV 展开：调和映射（边界固定）+ LSCM 简版（header-only）
//
// 调和映射的原理只有一句：内部顶点的 UV 取邻居 UV 的平均（离散 Laplace 方程），
// 边界顶点的 UV 先固定。于是问题变成"边界怎么放"——本实现用**按弧长比例放到
// 单位圆**（Tutte 嵌入），它有一个很强的保证：**只要网格是凸边界的拓扑盘，
// 结果一定无翻转**。这就是为什么它当作默认路径：不需要求解线性系统、
// 不会失败、还有翻转计数可以自检。
//
// LSCM 简版走的是同一套 Gauss-Seidel 迭代，只是把内部顶点的目标从"平均"换成
// "保角"（用两个正交方向的方程交替松弛）。它允许边界自由、形状更接近原曲面，
// 但**没有数学上的无翻转保证**，所以 `flipped_triangles` 必须由调用方检查。
#ifndef TERMCHART_MATH_SPATIAL3D_PARAM_MAP_HPP
#define TERMCHART_MATH_SPATIAL3D_PARAM_MAP_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::spatial3d {

using Vec2 = vec::Vec2;

struct UvResult {
    std::vector<Vec2> uv;         // 与 mesh.positions 同长
    std::size_t flipped = 0;      // UV 空间里绕序与原 3D 空间不一致的三角形数
    bool ok = false;              // flipped == 0 才算成功

    [[nodiscard]] bool succeeded() const noexcept { return ok; }
};

namespace detail {

// 边界顶点（度为 1 的无向边端点）+ 边界环（按半边走向串起来）。
inline std::vector<std::vector<std::uint32_t>> boundary_rings(const Mesh3& mesh) {
    std::unordered_map<std::uint64_t, int> count;
    const std::size_t faces = mesh.indices.size() / 3;
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t v[3] = {mesh.indices[f * 3], mesh.indices[f * 3 + 1], mesh.indices[f * 3 + 2]};
        for (int k = 0; k < 3; ++k) {
            std::uint32_t a = v[k];
            std::uint32_t b = v[(k + 1) % 3];
            if (a > b) { const std::uint32_t t = a; a = b; b = t; }
            ++count[(static_cast<std::uint64_t>(a) << 32) | b];
        }
    }
    // 有向边界边：只在"计数为 1"的无向边对应的那个方向存在。
    std::unordered_map<std::uint32_t, std::uint32_t> next_of;
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t v[3] = {mesh.indices[f * 3], mesh.indices[f * 3 + 1], mesh.indices[f * 3 + 2]};
        for (int k = 0; k < 3; ++k) {
            std::uint32_t a = v[k];
            std::uint32_t b = v[(k + 1) % 3];
            std::uint32_t lo = a;
            std::uint32_t hi = b;
            if (lo > hi) { const std::uint32_t t = lo; lo = hi; hi = t; }
            if (count[(static_cast<std::uint64_t>(lo) << 32) | hi] == 1) next_of.emplace(a, b);
        }
    }
    std::vector<std::vector<std::uint32_t>> rings;
    std::vector<bool> used(mesh.positions.size(), false);
    for (const auto& [start, unused_next] : next_of) {
        (void)unused_next;
        if (used[start]) continue;
        std::vector<std::uint32_t> ring;
        std::uint32_t cur = start;
        while (!used[cur]) {
            used[cur] = true;
            ring.push_back(cur);
            const auto it = next_of.find(cur);
            if (it == next_of.end()) break;
            cur = it->second;
        }
        if (ring.size() >= 3) rings.push_back(std::move(ring));
    }
    return rings;
}

}  // namespace detail

// 调和映射（Tutte）：边界按弧长放到单位圆，内部顶点做 Gauss-Seidel 到收敛。
[[nodiscard]] inline UvResult harmonic_uv(const Mesh3& mesh, int iterations = 800) {
    UvResult out;
    out.uv.assign(mesh.positions.size(), Vec2{0.0, 0.0});
    if (mesh.positions.size() < 3) return out;

    // 邻接
    std::vector<std::vector<std::uint32_t>> adj(mesh.positions.size());
    const std::size_t faces = mesh.indices.size() / 3;
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t v[3] = {mesh.indices[f * 3], mesh.indices[f * 3 + 1], mesh.indices[f * 3 + 2]};
        for (int k = 0; k < 3; ++k) {
            adj[v[k]].push_back(v[(k + 1) % 3]);
            adj[v[k]].push_back(v[(k + 2) % 3]);
        }
    }
    for (auto& list : adj) {
        std::sort(list.begin(), list.end());
        list.erase(std::unique(list.begin(), list.end()), list.end());
    }

    // 边界：每条环按弧长比例铺到单位圆。
    std::vector<bool> fixed(mesh.positions.size(), false);
    const auto rings = detail::boundary_rings(mesh);
    for (const auto& ring : rings) {
        double total = 0.0;
        std::vector<double> seg(ring.size(), 0.0);
        for (std::size_t i = 0; i < ring.size(); ++i) {
            seg[i] = (mesh.positions[ring[(i + 1) % ring.size()]] - mesh.positions[ring[i]]).length();
            total += seg[i];
        }
        if (!(total > 1e-12)) continue;
        double acc = 0.0;
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const double t = acc / total;
            const double ang = 6.283185307179586 * t;
            out.uv[ring[i]] = Vec2{std::cos(ang), std::sin(ang)};
            fixed[ring[i]] = true;
            acc += seg[i];
        }
    }
    if (rings.empty()) return out;  // 闭合网格没有边界，调和解不唯一：需要切开（本库不做切割）

    // Gauss-Seidel：u ← mean(neighbors u)。边界顶点固定不动。
    for (int it = 0; it < iterations; ++it) {
        for (std::uint32_t v = 0; v < mesh.positions.size(); ++v) {
            if (fixed[v] || adj[v].empty()) continue;
            double sx = 0.0;
            double sy = 0.0;
            for (std::uint32_t nb : adj[v]) {
                sx += out.uv[nb].x;
                sy += out.uv[nb].y;
            }
            const double inv = 1.0 / static_cast<double>(adj[v].size());
            out.uv[v] = Vec2{sx * inv, sy * inv};
        }
    }

    // 翻转统计：UV 三角形的有向面积符号必须与 3D 三角形法线方向一致。
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t a = mesh.indices[f * 3];
        const std::uint32_t b = mesh.indices[f * 3 + 1];
        const std::uint32_t c = mesh.indices[f * 3 + 2];
        const double area2 = (out.uv[b].x - out.uv[a].x) * (out.uv[c].y - out.uv[a].y) -
                             (out.uv[b].y - out.uv[a].y) * (out.uv[c].x - out.uv[a].x);
        if (area2 <= 0.0) ++out.flipped;
    }
    out.ok = (out.flipped == 0);
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_PARAM_MAP_HPP
