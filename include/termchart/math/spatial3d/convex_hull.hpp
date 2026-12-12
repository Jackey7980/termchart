// convex_hull.hpp —— 3D 凸包（增量法，header-only）
//
// 算法：先取 4 个不共面的种子点组成初始四面体，再逐点加入——删掉所有"该点可见"
// 的面，用 horizon 边（只被一个可见面用到的边）与新点重新缝面。
// 复杂度 O(n·F)，n 是点数；图表里的散点/体素云在几千点量级，够用。
// 不做 QuickHull 的极值点预筛，也不做共面点的免疫处理（共面输入会退化成
// 最小四面体——调用方应先确认输入是三维的）。
#ifndef TERMCHART_MATH_SPATIAL3D_CONVEX_HULL_HPP
#define TERMCHART_MATH_SPATIAL3D_CONVEX_HULL_HPP

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

struct ConvexHull3 {
    std::vector<Vec3> points;       // 去重后的输入点
    std::vector<std::uint32_t> faces;  // 每 3 个一组，CCW 朝外
    [[nodiscard]] std::size_t face_count() const noexcept { return faces.size() / 3; }

    // 转成可渲染的 Mesh3（凸包就是三角面，直接搬）。
    [[nodiscard]] Mesh3 to_mesh() const {
        Mesh3 m;
        m.positions = points;
        m.indices = faces;
        return m;
    }
};

[[nodiscard]] inline ConvexHull3 convex_hull(const std::vector<Vec3>& input) {
    ConvexHull3 hull;
    // 去重：同一位置的重复点会让种子四面体退化。
    for (const auto& p : input) {
        bool dup = false;
        for (const auto& q : hull.points) {
            if (std::fabs(p.x - q.x) < 1e-9 && std::fabs(p.y - q.y) < 1e-9 && std::fabs(p.z - q.z) < 1e-9) {
                dup = true;
                break;
            }
        }
        if (!dup) hull.points.push_back(p);
    }
    if (hull.points.size() < 4) return hull;

    using Tri = std::array<std::uint32_t, 3>;
    std::vector<Tri> tris;

    // 种子：p0 取 x 最小；p1 取离 p0 最远；p2 取离直线最远；p3 取离平面最远。
    const auto dist2 = [](const Vec3& a, const Vec3& b) {
        const Vec3 d = a - b;
        return d.dot(d);
    };
    std::uint32_t i0 = 0;
    for (std::uint32_t i = 1; i < hull.points.size(); ++i) {
        if (hull.points[i].x < hull.points[i0].x) i0 = i;
    }
    std::uint32_t i1 = static_cast<std::uint32_t>((i0 + 1) % hull.points.size());
    double best = -1.0;
    for (std::uint32_t i = 0; i < hull.points.size(); ++i) {
        const double d = dist2(hull.points[i], hull.points[i0]);
        if (d > best) {
            best = d;
            i1 = i;
        }
    }
    if (!(best > 1e-18)) return hull;

    const Vec3 e1 = hull.points[i1] - hull.points[i0];
    std::uint32_t i2 = i1;
    best = -1.0;
    for (std::uint32_t i = 0; i < hull.points.size(); ++i) {
        const Vec3 v = hull.points[i] - hull.points[i0];
        const Vec3 c = cross(e1, v);
        const double d = c.dot(c);
        if (d > best) {
            best = d;
            i2 = i;
        }
    }
    if (!(best > 1e-18)) return hull;  // 所有点共线

    const Vec3 n0 = cross(hull.points[i1] - hull.points[i0], hull.points[i2] - hull.points[i0]);
    std::uint32_t i3 = i2;
    best = -1.0;
    for (std::uint32_t i = 0; i < hull.points.size(); ++i) {
        const double d = std::fabs(n0.dot(hull.points[i] - hull.points[i0]));
        if (d > best) {
            best = d;
            i3 = i;
        }
    }
    if (!(best > 1e-12)) return hull;  // 共面

    // 初始四面体四个面，统一朝外：用质心判断方向。
    const Vec3 centroid =
        (hull.points[i0] + hull.points[i1] + hull.points[i2] + hull.points[i3]) * 0.25;
    const std::uint32_t seed[4] = {i0, i1, i2, i3};
    const int seed_faces[4][3] = {{0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {0, 3, 2}};
    for (const auto& sf : seed_faces) {
        Tri t{seed[sf[0]], seed[sf[1]], seed[sf[2]]};
        const Vec3 n = cross(hull.points[t[1]] - hull.points[t[0]], hull.points[t[2]] - hull.points[t[0]]);
        if (n.dot(centroid - hull.points[t[0]]) > 0.0) std::swap(t[1], t[2]);
        tris.push_back(t);
    }

    std::vector<bool> consumed(hull.points.size(), false);
    consumed[i0] = consumed[i1] = consumed[i2] = consumed[i3] = true;

    for (std::uint32_t pi = 0; pi < hull.points.size(); ++pi) {
        if (consumed[pi]) continue;
        const Vec3& p = hull.points[pi];

        // 可见面：点落在该面的外侧（法线朝外，dot > eps）。
        std::vector<bool> visible(tris.size(), false);
        bool any = false;
        for (std::size_t f = 0; f < tris.size(); ++f) {
            const Tri& t = tris[f];
            const Vec3 n = cross(hull.points[t[1]] - hull.points[t[0]], hull.points[t[2]] - hull.points[t[0]]);
            if (n.dot(p - hull.points[t[0]]) > 1e-12) {
                visible[f] = true;
                any = true;
            }
        }
        if (!any) continue;  // 点在凸包内部

        // horizon：可见面上的有向边，若反向边不在任何可见面上，则该边是边界。
        std::vector<std::pair<std::uint32_t, std::uint32_t>> horizon;
        for (std::size_t f = 0; f < tris.size(); ++f) {
            if (!visible[f]) continue;
            for (std::size_t k = 0; k < 3; ++k) {
                const std::uint32_t a = tris[f][k];
                const std::uint32_t b = tris[f][(k + 1) % 3];
                bool shared = false;
                for (std::size_t g = 0; g < tris.size() && !shared; ++g) {
                    if (!visible[g] || g == f) continue;
                    for (std::size_t m = 0; m < 3; ++m) {
                        if (tris[g][m] == b && tris[g][(m + 1) % 3] == a) {
                            shared = true;
                            break;
                        }
                    }
                }
                if (!shared) horizon.emplace_back(a, b);
            }
        }

        // 删可见面（保留不可见的），再补 horizon→p 的新面。
        std::vector<Tri> kept;
        kept.reserve(tris.size());
        for (std::size_t f = 0; f < tris.size(); ++f) {
            if (!visible[f]) kept.push_back(tris[f]);
        }
        tris = std::move(kept);
        for (const auto& [a, b] : horizon) {
            Tri t{a, b, pi};
            const Vec3 n = cross(hull.points[t[1]] - hull.points[t[0]], hull.points[t[2]] - hull.points[t[0]]);
            if (n.dot(centroid - hull.points[t[0]]) > 0.0) std::swap(t[1], t[2]);
            tris.push_back(t);
        }
        consumed[pi] = true;
    }

    hull.faces.reserve(tris.size() * 3);
    for (const auto& t : tris) {
        hull.faces.push_back(t[0]);
        hull.faces.push_back(t[1]);
        hull.faces.push_back(t[2]);
    }
    return hull;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_CONVEX_HULL_HPP
