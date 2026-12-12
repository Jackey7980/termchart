// smoothing.hpp —— 网格平滑：Laplacian / Taubin / 保体积（header-only）
//
// 只吃 Mesh3 的 positions，顶点邻接由 indices 现算（一次 O(F)，比建半边便宜）。
//
// 三个函数的取舍：
//   · laplacian：最朴素，几轮就明显缩水（体积蒸发），只适合"消锯齿"这种一次性用途；
//   · taubin：λ/μ 两步（μ 为负），把收缩抵消掉——需要保形的场合**默认用它**；
//   · volume_preserving：Taubin 之后按包围体积做一次整体缩放，处理"极端曲率
//     区域仍缓慢缩水"的残余项。缩放是全局的，会略微改变局部尺寸，这是刻意的
//     折中（真正的局部保体积需要逐顶点体积权重，本库不打算做到那么重）。
#ifndef TERMCHART_MATH_SPATIAL3D_SMOOTHING_HPP
#define TERMCHART_MATH_SPATIAL3D_SMOOTHING_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

namespace detail {

// 邻接表 + 权重：这里用均匀权重（每个邻居等权）。余切权重需要角度计算，
// 对"消锯齿"没有实质收益，先不做。
inline std::vector<std::vector<std::uint32_t>> build_adjacency(const Mesh3& mesh) {
    std::vector<std::vector<std::uint32_t>> adj(mesh.positions.size());
    const std::size_t faces = mesh.indices.size() / 3;
    for (std::size_t f = 0; f < faces; ++f) {
        const std::uint32_t v[3] = {mesh.indices[f * 3], mesh.indices[f * 3 + 1], mesh.indices[f * 3 + 2]};
        for (int k = 0; k < 3; ++k) {
            const std::uint32_t a = v[k];
            const std::uint32_t b = v[(k + 1) % 3];
            if (a >= adj.size() || b >= adj.size()) continue;
            adj[a].push_back(b);
            adj[b].push_back(a);
        }
    }
    // 去重（同一条边被两个面共享会重复入表）。
    for (auto& list : adj) {
        std::sort(list.begin(), list.end());
        list.erase(std::unique(list.begin(), list.end()), list.end());
    }
    return adj;
}

// 一轮均匀 Laplacian：p ← p + λ·(mean(neighbors) − p)。factor 为负即反平滑（Taubin 的 μ 步）。
inline void laplacian_pass(Mesh3& mesh, const std::vector<std::vector<std::uint32_t>>& adj, double factor) {
    std::vector<Vec3> updated = mesh.positions;
    for (std::size_t v = 0; v < mesh.positions.size(); ++v) {
        if (adj[v].empty()) continue;
        Vec3 sum{0.0, 0.0, 0.0};
        for (std::uint32_t n : adj[v]) sum = sum + mesh.positions[n];
        const Vec3 mean = sum * (1.0 / static_cast<double>(adj[v].size()));
        updated[v] = mesh.positions[v] + (mean - mesh.positions[v]) * factor;
    }
    mesh.positions = std::move(updated);
}

}  // namespace detail

// 纯 Laplacian 平滑：iterations 轮、每轮 λ。会缩水，见文件头。
inline void laplacian_smooth(Mesh3& mesh, int iterations = 1, double lambda = 0.5) {
    if (!(lambda > 0.0) || iterations <= 0) return;
    const auto adj = detail::build_adjacency(mesh);
    for (int i = 0; i < iterations; ++i) detail::laplacian_pass(mesh, adj, lambda);
}

// Taubin 平滑：每轮一正一负。典型 λ=0.5 / μ=-0.53（|μ| 略大于 λ 才能抵消收缩，
// 取 0.53/0.5 是文献里长期用的经验值）。
inline void taubin_smooth(Mesh3& mesh, int iterations = 2, double lambda = 0.5, double mu = -0.53) {
    if (iterations <= 0 || !(lambda > 0.0)) return;
    const auto adj = detail::build_adjacency(mesh);
    for (int i = 0; i < iterations; ++i) {
        detail::laplacian_pass(mesh, adj, lambda);
        detail::laplacian_pass(mesh, adj, mu);
    }
}

// 用散度定理的近似体积：Σ (a × b) · c / 6 对每个三角形求和（闭合网格才是真实体积，
// 开网格只是个"尺度代理"——但缩放修正只关心比例，够用）。
[[nodiscard]] inline double mesh_volume(const Mesh3& mesh) noexcept {
    double vol = 0.0;
    const std::size_t faces = mesh.indices.size() / 3;
    for (std::size_t f = 0; f < faces; ++f) {
        const Vec3& a = mesh.positions[mesh.indices[f * 3]];
        const Vec3& b = mesh.positions[mesh.indices[f * 3 + 1]];
        const Vec3& c = mesh.positions[mesh.indices[f * 3 + 2]];
        vol += cross(a, b).dot(c);
    }
    return vol / 6.0;
}

// Taubin 之后按体积比例整体缩放，把残余收缩补回来（体积符号不影响比例）。
inline void volume_preserving_smooth(Mesh3& mesh, int iterations = 2) {
    const double before = mesh_volume(mesh);
    if (std::fabs(before) < 1e-12) {
        taubin_smooth(mesh, iterations);
        return;
    }
    taubin_smooth(mesh, iterations);
    const double after = mesh_volume(mesh);
    if (std::fabs(after) < 1e-15) return;

    // 体积 ∝ 尺度³，所以线性缩放因子是 |after/before|^(1/3)（保留符号方向）。
    const double ratio = before / after;
    const double scale = (ratio > 0.0) ? std::cbrt(ratio) : 1.0;
    // 以包围盒中心为缩放中心，避免整体偏移。
    Vec3 center{0.0, 0.0, 0.0};
    for (const auto& p : mesh.positions) center = center + p;
    if (!mesh.positions.empty()) center = center * (1.0 / static_cast<double>(mesh.positions.size()));
    for (auto& p : mesh.positions) p = center + (p - center) * scale;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SMOOTHING_HPP
