// ao.hpp —— 环境光遮蔽（header-only）
//
// 两种口径，输出都是 [0,1] 标量（0 = 完全遮蔽，1 = 完全敞开）：
//   * vertex_ambient_occlusion：几何真值。每顶点沿法线半球投射固定样本，
//     射线被挡住的比例就是遮蔽率。候选面用 BboxTree 的 AABB 查询粗筛，
//     再做 Möller–Trumbore 精确求交 —— 不能直接拿 AABB 命中当遮挡，否则凹陷处会过暗。
//   * screen_space_ao：只有深度图时的近似。对每格看邻域深度，比它更近的邻居贡献遮蔽。
//
// 样本方向用确定性的 Fibonacci 半球 + 固定旋转，不用随机数：
// 同一网格必须每次得到逐位相同的 AO（文档 8.6 浮点确定性）。
#ifndef TERMCHART_MATH_SPATIAL3D_AO_HPP
#define TERMCHART_MATH_SPATIAL3D_AO_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/math/spatial3d/bbox_tree.hpp"
#include "termchart/math/spatial3d/depth_grid.hpp"
#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

struct AoOptions {
    int samples = 16;      // 半球样本数
    double radius = 1.0;   // 遮蔽搜索半径（世界单位）
    double bias = 1e-4;    // 起点沿法线的偏移，防自交
};

namespace detail {

// 与 n 正交的一对基（Duff 等人的分支less 构造）。
inline void orthonormal_basis(const Vec3& n, Vec3& t, Vec3& b) {
    const double sign = (n.z >= 0.0) ? 1.0 : -1.0;
    const double a = -1.0 / (sign + n.z);
    const double c = n.x * n.y * a;
    t = Vec3{1.0 + sign * n.x * n.x * a, sign * c, -sign * n.x};
    b = Vec3{c, sign + n.y * n.y * a, -n.y};
}

// Fibonacci 半球第 i 个方向（n 为法线）。
inline Vec3 hemisphere_direction(int i, int count, const Vec3& n) {
    const double golden = 0.6180339887498949;  // 1/φ
    const double u = (static_cast<double>(i) + 0.5) / static_cast<double>(count);
    const double cos_theta = std::sqrt(std::fmax(0.0, 1.0 - u * u));  // 余弦加权（半球内均匀投影）
    const double sin_theta = std::sqrt(std::fmax(0.0, 1.0 - cos_theta * cos_theta));
    const double phi = 2.0 * 3.14159265358979323846 * (static_cast<double>(i) * golden);
    Vec3 t;
    Vec3 b;
    orthonormal_basis(n, t, b);
    return Vec3{t.x * (sin_theta * std::cos(phi)) + b.x * (sin_theta * std::sin(phi)) + n.x * cos_theta,
                t.y * (sin_theta * std::cos(phi)) + b.y * (sin_theta * std::sin(phi)) + n.y * cos_theta,
                t.z * (sin_theta * std::cos(phi)) + b.z * (sin_theta * std::sin(phi)) + n.z * cos_theta};
}

// Möller–Trumbore；t 必须落在 (eps, t_max] 内才算命中。
inline bool ray_hits_triangle(const Vec3& origin, const Vec3& dir, const Vec3& a, const Vec3& b,
                              const Vec3& c, double t_max) {
    const Vec3 e1 = b - a;
    const Vec3 e2 = c - a;
    const Vec3 pvec = cross(dir, e2);
    const double det = e1.dot(pvec);
    if (std::fabs(det) < 1e-12) return false;
    const double inv_det = 1.0 / det;
    const Vec3 tvec = origin - a;
    const double u = tvec.dot(pvec) * inv_det;
    if (u < 0.0 || u > 1.0) return false;
    const Vec3 qvec = cross(tvec, e1);
    const double v = dir.dot(qvec) * inv_det;
    if (v < 0.0 || u + v > 1.0) return false;
    const double t = e2.dot(qvec) * inv_det;
    return t > 1e-9 && t <= t_max;
}

}  // namespace detail

// 逐顶点 AO。normals 可为空（内部按面法线累加平均），长度非空时必须与顶点数一致。
inline std::vector<double> vertex_ambient_occlusion(const Mesh3& mesh,
                                                    const std::vector<Vec3>& normals = {},
                                                    const AoOptions& options = {}) {
    const std::size_t vertex_count = mesh.positions.size();
    const std::size_t tri_count = mesh.indices.size() / 3;
    std::vector<double> ao(vertex_count, 1.0);
    if (vertex_count == 0 || tri_count == 0) return ao;

    std::vector<Vec3> nrm;
    if (normals.size() == vertex_count) {
        nrm = normals;
    } else {
        nrm.assign(vertex_count, Vec3{});
        for (std::size_t t = 0; t < tri_count; ++t) {
            const std::uint32_t i0 = mesh.indices[t * 3 + 0];
            const std::uint32_t i1 = mesh.indices[t * 3 + 1];
            const std::uint32_t i2 = mesh.indices[t * 3 + 2];
            const Vec3 fn = cross(mesh.positions[i1] - mesh.positions[i0], mesh.positions[i2] - mesh.positions[i0]);
            nrm[i0] += fn;
            nrm[i1] += fn;
            nrm[i2] += fn;
        }
        for (Vec3& n : nrm) {
            const double len = n.length();
            n = (len > 1e-12) ? Vec3{n.x / len, n.y / len, n.z / len} : Vec3{0.0, 0.0, 1.0};
        }
    }

    // AABB 树用于粗筛；索引与三角形一一对应。
    std::vector<BvhItem> items(tri_count);
    for (std::size_t t = 0; t < tri_count; ++t) {
        const Vec3& p0 = mesh.positions[mesh.indices[t * 3 + 0]];
        const Vec3& p1 = mesh.positions[mesh.indices[t * 3 + 1]];
        const Vec3& p2 = mesh.positions[mesh.indices[t * 3 + 2]];
        const Vec3 lo{std::fmin(p0.x, std::fmin(p1.x, p2.x)), std::fmin(p0.y, std::fmin(p1.y, p2.y)),
                      std::fmin(p0.z, std::fmin(p1.z, p2.z))};
        const Vec3 hi{std::fmax(p0.x, std::fmax(p1.x, p2.x)), std::fmax(p0.y, std::fmax(p1.y, p2.y)),
                      std::fmax(p0.z, std::fmax(p1.z, p2.z))};
        items[t].center = Vec3{(lo.x + hi.x) * 0.5, (lo.y + hi.y) * 0.5, (lo.z + hi.z) * 0.5};
        items[t].half_extents = Vec3{(hi.x - lo.x) * 0.5, (hi.y - lo.y) * 0.5, (hi.z - lo.z) * 0.5};
    }
    BboxTree tree;
    tree.build(items);

    const int samples = std::max(1, options.samples);
    const double radius = std::fmax(1e-9, options.radius);
    for (std::size_t v = 0; v < vertex_count; ++v) {
        const Vec3 origin = mesh.positions[v] + nrm[v] * options.bias;
        int occluded = 0;
        for (int s = 0; s < samples; ++s) {
            const Vec3 dir = detail::hemisphere_direction(s, samples, nrm[v]);
            bool blocked = false;
            for (const BboxTree::Hit& hit : tree.raycast(origin, dir, false)) {
                if (hit.t > radius) break;  // raycast 结果按 t 升序
                if (hit.id >= tri_count) continue;
                const std::uint32_t i0 = mesh.indices[hit.id * 3 + 0];
                const std::uint32_t i1 = mesh.indices[hit.id * 3 + 1];
                const std::uint32_t i2 = mesh.indices[hit.id * 3 + 2];
                if (detail::ray_hits_triangle(origin, dir, mesh.positions[i0], mesh.positions[i1],
                                              mesh.positions[i2], radius)) {
                    blocked = true;
                    break;
                }
            }
            if (blocked) ++occluded;
        }
        ao[v] = 1.0 - static_cast<double>(occluded) / static_cast<double>(samples);
    }
    return ao;
}

// 屏幕空间 AO：只看深度图。radius_px 为邻域半径（格），samples 为每格采样方向数。
// 深度越小越近；找不到有效深度（∞）的邻居跳过。
inline std::vector<double> screen_space_ao(const DepthGrid& depth, double radius_px = 3.0,
                                          int samples = 8, double strength = 1.0) {
    const std::size_t total = static_cast<std::size_t>(std::max(0, depth.width)) *
                              static_cast<std::size_t>(std::max(0, depth.height));
    std::vector<double> ao(total, 1.0);
    if (total == 0 || samples <= 0 || !(radius_px > 0.0)) return ao;

    const double golden = 2.39996322972865332;  // 黄金角（弧度）
    for (int y = 0; y < depth.height; ++y) {
        for (int x = 0; x < depth.width; ++x) {
            const double center = depth.at(x, y);
            if (!std::isfinite(center)) continue;
            double occlusion = 0.0;
            int used = 0;
            for (int s = 0; s < samples; ++s) {
                const double angle = static_cast<double>(s) * golden;
                const double r = radius_px * std::sqrt((static_cast<double>(s) + 0.5) /
                                                       static_cast<double>(samples));
                const int nx = x + static_cast<int>(std::lround(std::cos(angle) * r));
                const int ny = y + static_cast<int>(std::lround(std::sin(angle) * r));
                if (!depth.contains(nx, ny)) continue;
                const double neighbour = depth.at(nx, ny);
                if (!std::isfinite(neighbour)) continue;
                ++used;
                // 邻居更近（深度更小）→ 它遮住了我；差值越大遮蔽越强，按 radius 归一。
                const double delta = center - neighbour;
                if (delta > 0.0) occlusion += std::fmin(1.0, delta / radius_px);
            }
            if (used > 0) {
                ao[static_cast<std::size_t>(y) * static_cast<std::size_t>(depth.width) +
                   static_cast<std::size_t>(x)] =
                    1.0 - std::fmin(1.0, strength * occlusion / static_cast<double>(used));
            }
        }
    }
    return ao;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_AO_HPP
