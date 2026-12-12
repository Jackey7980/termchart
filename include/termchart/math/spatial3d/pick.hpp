// pick.hpp —— 射线拾取：命中面 + 重心坐标（header-only）
//
// `intersect3.hpp` 只回答"命中没有、t 是多少"；拾取要的是"命中的是第几个面、
// 面上的哪个位置（重心坐标）"——这样才能把命中点映射回数据点/顶点属性。
// 因此这里在三角形级别做批量求交并在命中间取最小 t。
#ifndef TERMCHART_MATH_SPATIAL3D_PICK_HPP
#define TERMCHART_MATH_SPATIAL3D_PICK_HPP

#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/math/spatial3d/intersect3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

struct PickResult {
    bool hit = false;
    std::uint32_t triangle_index = 0;
    double t = 0.0;
    Vec3 position{};   // origin + t·dir
    Vec3 barycentric{};  // (u,v,w)，对应三角形的 (a,b,c)
};

// 逐三角形求交，取最小 t。`indices` 每 3 个为一组的顶点下标；为空时按顺序三元组。
[[nodiscard]] inline PickResult pick_triangles(std::span<const Vec3> vertices,
                                               std::span<const std::uint32_t> indices,
                                               const Vec3& origin, const Vec3& dir) {
    PickResult best;
    const std::size_t tri_count = (indices.empty() ? vertices.size() : indices.size()) / 3;
    const double dir_len = dir.length();
    if (!(dir_len > 1e-12) || tri_count == 0) return best;
    const Vec3 unit_dir = dir * (1.0 / dir_len);
    best.t = 1e300;
    for (std::size_t tri = 0; tri < tri_count; ++tri) {
        const std::uint32_t i0 = indices.empty() ? static_cast<std::uint32_t>(tri * 3) : indices[tri * 3];
        const std::uint32_t i1 = indices.empty() ? static_cast<std::uint32_t>(tri * 3 + 1) : indices[tri * 3 + 1];
        const std::uint32_t i2 = indices.empty() ? static_cast<std::uint32_t>(tri * 3 + 2) : indices[tri * 3 + 2];
        if (i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size()) continue;
        const Triangle3 tri3{vertices[i0], vertices[i1], vertices[i2]};
        const Hit h = ray_triangle(origin, unit_dir, tri3);
        if (!h.hit || h.t >= best.t) continue;
        best.hit = true;
        best.t = h.t;
        best.triangle_index = static_cast<std::uint32_t>(tri);
        best.position = origin + unit_dir * h.t;
        best.barycentric = tri3.barycentric(best.position);
    }
    if (!best.hit) best.t = 0.0;
    return best;
}

// 单三角形拾取（不建集合时最常用的入口）。
[[nodiscard]] inline PickResult pick_triangle(const Triangle3& tri, const Vec3& origin, const Vec3& dir) {
    PickResult r;
    const double dir_len = dir.length();
    if (!(dir_len > 1e-12)) return r;
    const Vec3 unit_dir = dir * (1.0 / dir_len);
    const Hit h = ray_triangle(origin, unit_dir, tri);
    if (!h.hit) return r;
    r.hit = true;
    r.t = h.t;
    r.position = origin + unit_dir * h.t;
    r.barycentric = tri.barycentric(r.position);
    return r;
}

// 批量拾取：对多个候选（如已用 BVH 剔除后的 id 列表）逐个取最近命中。
[[nodiscard]] inline PickResult pick_nearest(std::span<const PickResult> candidates) {
    PickResult best;
    best.t = 1e300;
    for (const PickResult& c : candidates) {
        if (!c.hit || c.t >= best.t) continue;
        best = c;
    }
    if (!best.hit) best.t = 0.0;
    return best;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_PICK_HPP
