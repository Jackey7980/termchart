// hull4.hpp —— 4D 凸包（4-子集支撑超平面枚举），header-only

//
// 为什么不用"增量法"：4D 凸包的**面是三维多面体**（超立方体的面是立方体，8 个顶点），
// 增量法要维护"面 = 顶点集合 + 支撑超平面"并能把新点并入已存在的面，还要处理
// 共面并入导致的裂面，实现量与出错面都远大于三维版本。这里改成枚举：
//
//   任一 3 维面都由 4 个仿射无关点确定一张超平面；若该超平面**支撑**整个点集
//   （所有点在同侧），它就是凸包的一个面（或其切分）。把所有通过的 4-子集
//   按超平面归类，取平面上全部点做并集，就得到完整的、可能多于 4 个顶点的面。
//
// 代价是 C(n,4)·n，n 上限因此设成 max_points（默认 48，约 1e7 次内积）。
// 文档里写的 O(n²) 增量法在当前实现上是 **不成立的**，这里据实登记：超过上限
// 返回 ok=false 并提示减少点数，而不是假装能算。
//
// 退化处理：四点共面（法向退化）的 4-子集直接跳过；全部点共超平面（无 4D 体积）
// 时返回 ok=false。
#ifndef TERMCHART_MATH_SPATIAL4D_HULL4_HPP
#define TERMCHART_MATH_SPATIAL4D_HULL4_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <vector>

#include "termchart/math/spatial3d/convex_hull.hpp"
#include "termchart/math/spatial4d/cross4.hpp"
#include "termchart/math/spatial4d/hyperplane.hpp"
#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

struct Hull4Facet {
    std::vector<std::uint32_t> vertices;  // 该面（共超平面）上的所有顶点
    Hyperplane4 plane;                     // normal 朝外：内部点 signed_distance < 0

    /// 面的三维体积：把面投影到其自身平面内的 3D 坐标再用 3D 凸包三角化。
    /// points 是顶点坐标表（面的 vertices 是其中的索引）——刻意由外部传入而非存指针，
    /// 这样 ConvexHull4 被拷贝/移动后面片不会拿着悬垂指针。
    [[nodiscard]] double volume(const std::vector<Vec4>& points) const {
        if (vertices.size() < 4) return 0.0;
        Vec4 basis[3]{};
        if (hyperplane_basis(plane, basis) < 3) return 0.0;

        // 取第一个顶点当局部原点，其余投影到三根正交基上
        const Vec4 anchor = points[vertices.front()];
        std::vector<spatial3d::Vec3> local;
        local.reserve(vertices.size());
        for (std::uint32_t index : vertices) {
            const Vec4 d = points[index] - anchor;
            local.push_back({basis[0].dot(d), basis[1].dot(d), basis[2].dot(d)});
        }
        const spatial3d::ConvexHull3 hull = spatial3d::convex_hull(local);
        double sum = 0.0;
        for (std::size_t f = 0; f + 2 < hull.faces.size(); f += 3) {
            const spatial3d::Vec3& a = hull.points[hull.faces[f]];
            const spatial3d::Vec3& b = hull.points[hull.faces[f + 1]];
            const spatial3d::Vec3& c = hull.points[hull.faces[f + 2]];
            const spatial3d::Vec3 ab = b - a;
            const spatial3d::Vec3 ac = c - a;
            const double nx = ab.y * ac.z - ab.z * ac.y;
            const double ny = ab.z * ac.x - ab.x * ac.z;
            const double nz = ab.x * ac.y - ab.y * ac.x;
            sum += (a.x * nx + a.y * ny + a.z * nz) / 6.0;
        }
        return std::abs(sum);
    }
};

struct ConvexHull4 {
    std::vector<Vec4> points;  // 去重后的输入点（Hull4Facet::owner 指向它）
    std::vector<Hull4Facet> facets;
    bool ok = false;
    const char* error = nullptr;  // 静态串，不做分配

    [[nodiscard]] Vec4 interior() const noexcept {
        Vec4 sum{};
        for (const Vec4& p : points) sum += p;
        return points.empty() ? sum : sum * (1.0 / static_cast<double>(points.size()));
    }

    /// 四维体积 = (1/4)·Σ_面 (面到内部点的距离 × 面的三维体积)
    [[nodiscard]] double volume() const noexcept {
        const Vec4 c = interior();
        double total = 0.0;
        for (const Hull4Facet& facet : facets) {
            const double distance = -hyperplane_signed_distance(facet.plane, c);
            if (!(distance > 0.0)) continue;
            total += distance * facet.volume(points);
        }
        return total / 4.0;
    }
};

namespace detail {

[[nodiscard]] inline bool same_point4(const Vec4& a, const Vec4& b, double eps) noexcept {
    for (std::size_t i = 0; i < 4; ++i) {
        if (std::abs(a[i] - b[i]) > eps) return false;
    }
    return true;
}

}  // namespace detail

/// 4D 凸包。点数超过 max_points 直接失败（枚举复杂度 C(n,4)·n）。
[[nodiscard]] inline ConvexHull4 convex_hull4(const std::vector<Vec4>& input,
                                              std::size_t max_points = 48,
                                              double eps = 1e-9) {
    ConvexHull4 hull;
    for (const Vec4& p : input) {
        bool duplicate = false;
        for (const Vec4& q : hull.points) {
            if (detail::same_point4(p, q, eps)) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) hull.points.push_back(p);
    }
    const std::size_t n = hull.points.size();
    if (n < 5) {
        hull.error = "hull4: 至少需要 5 个仿射无关点";
        return hull;
    }
    if (n > max_points) {
        hull.error = "hull4: 点数超过上限（4D 凸包按 4-子集枚举），请先降采样";
        return hull;
    }

    // 面去重键：排好序的顶点索引
    std::set<std::vector<std::uint32_t>> seen;
    Vec4 interior{};
    for (const Vec4& p : hull.points) interior += p;
    interior = interior * (1.0 / static_cast<double>(n));

    for (std::size_t a = 0; a + 3 < n; ++a) {
        for (std::size_t b = a + 1; b + 2 < n; ++b) {
            for (std::size_t c = b + 1; c + 1 < n; ++c) {
                for (std::size_t d = c + 1; d < n; ++d) {
                    Hyperplane4 plane;
                    if (!hyperplane_from_points(hull.points[a], hull.points[b], hull.points[c],
                                                hull.points[d], plane)) {
                        continue;  // 四点共面/退化
                    }
                    bool has_positive = false;
                    bool has_negative = false;
                    double max_on_plane = 0.0;
                    for (const Vec4& p : hull.points) {
                        const double sd = hyperplane_signed_distance(plane, p);
                        if (sd > eps) has_positive = true;
                        else if (sd < -eps) has_negative = true;
                        else max_on_plane = std::max(max_on_plane, std::abs(sd));
                        if (has_positive && has_negative) break;
                    }
                    if (has_positive && has_negative) continue;  // 不是支撑面
                    (void)max_on_plane;

                    std::vector<std::uint32_t> on_plane;
                    for (std::size_t k = 0; k < n; ++k) {
                        if (std::abs(hyperplane_signed_distance(plane, hull.points[k])) <= eps) {
                            on_plane.push_back(static_cast<std::uint32_t>(k));
                        }
                    }
                    if (on_plane.size() < 4) continue;
                    std::sort(on_plane.begin(), on_plane.end());
                    if (!seen.insert(on_plane).second) continue;

                    // 让法向朝外：内部点必须在负侧
                    if (hyperplane_signed_distance(plane, interior) > 0.0) {
                        plane.normal = plane.normal * -1.0;
                        plane.offset = -plane.offset;
                    }
                    Hull4Facet facet;
                    facet.vertices = std::move(on_plane);
                    facet.plane = plane;
                    hull.facets.push_back(std::move(facet));
                }
            }
        }
    }

    if (hull.facets.size() < 5) {
        hull.error = "hull4: 退化输入（点集没有四维体积）";
        hull.facets.clear();
        return hull;
    }
    hull.ok = true;
    return hull;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_HULL4_HPP
