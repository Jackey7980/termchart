// intersect3.hpp —— 3D 求交（射线/线段 × 三角/盒/球/平面，header-only）
//
// 全部返回"是否命中 + 参数 t"（t 是沿 ray 方向的比例，命中点 = origin + t·dir）。
// 约定：(1) dir **不必**归一化，t 的单位随之改变；(2) 只接受 t ≥ 0 的命中
// （射线不向后打）；(3) 退化输入（零长方向、零面积三角）一律返回 false，
// 不返回 NaN 的 t——终端渲染宁可丢一个像素，也不能让坐标变 NaN 扩散到整帧。
#ifndef TERMCHART_MATH_SPATIAL3D_INTERSECT3_HPP
#define TERMCHART_MATH_SPATIAL3D_INTERSECT3_HPP

#include <cmath>

#include "termchart/math/spatial3d/triangle.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

struct Hit {
    bool hit = false;
    double t = 0.0;

    [[nodiscard]] explicit operator bool() const noexcept { return hit; }
};

// Möller–Trumbore。两面都命中（不做背面剔除），背面剔除交给调用方判绕序。
[[nodiscard]] inline Hit ray_triangle(const Vec3& origin, const Vec3& dir, const Triangle3& tri,
                                      double eps = 1e-12) noexcept {
    const Vec3 e1 = tri.b - tri.a;
    const Vec3 e2 = tri.c - tri.a;
    const Vec3 p = cross(dir, e2);
    const double det = e1.dot(p);
    if (std::fabs(det) < eps) return {};  // 射线与三角平行
    const double inv_det = 1.0 / det;
    const Vec3 tv = origin - tri.a;
    const double u = tv.dot(p) * inv_det;
    if (u < 0.0 || u > 1.0) return {};
    const Vec3 q = cross(tv, e1);
    const double v = dir.dot(q) * inv_det;
    if (v < 0.0 || u + v > 1.0) return {};
    const double t = e2.dot(q) * inv_det;
    if (t < 0.0) return {};
    return {true, t};
}

// 轴对齐盒（中心 + 半长）的 slab 法。返回进入参数 t（在盒内出发时 t=0）。
[[nodiscard]] inline Hit ray_box(const Vec3& origin, const Vec3& dir, const Vec3& center,
                                 const Vec3& half_extents, double eps = 1e-12) noexcept {
    double t_min = 0.0;
    double t_max = 1e300;
    const double o[3] = {origin.x - center.x, origin.y - center.y, origin.z - center.z};
    const double d[3] = {dir.x, dir.y, dir.z};
    const double h[3] = {half_extents.x, half_extents.y, half_extents.z};
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(d[i]) < eps) {
            if (std::fabs(o[i]) > h[i]) return {};  // 平行且在外侧
            continue;
        }
        const double inv = 1.0 / d[i];
        double t1 = (-h[i] - o[i]) * inv;
        double t2 = (h[i] - o[i]) * inv;
        if (t1 > t2) {
            const double tmp = t1;
            t1 = t2;
            t2 = tmp;
        }
        if (t1 > t_min) t_min = t1;
        if (t2 < t_max) t_max = t2;
        if (t_min > t_max) return {};
    }
    return {true, t_min};
}

// 球。dir 未归一化时先归一化再算 t，保证 t 的单位有意义。
[[nodiscard]] inline Hit ray_sphere(const Vec3& origin, const Vec3& dir, const Vec3& center,
                                    double radius, double eps = 1e-12) noexcept {
    const double dir_len = dir.length();
    if (!(dir_len > eps) || !(radius > 0.0)) return {};
    const Vec3 d = dir * (1.0 / dir_len);
    const Vec3 oc = origin - center;
    const double b = oc.dot(d);
    const double c = oc.dot(oc) - radius * radius;
    const double disc = b * b - c;
    if (disc < 0.0) return {};
    const double sq = std::sqrt(disc);
    const double t_far = -b + sq;
    if (t_far < 0.0) return {};              // 球在射线后方
    const double t_near = -b - sq;
    const double t = t_near >= 0.0 ? t_near : t_far;
    return {true, t / dir_len};              // 换算回原 dir 的参数
}

// 线段与平面求交（含端点，返回比例 t ∈ [0,1]）。
[[nodiscard]] inline Hit segment_plane(const Vec3& a, const Vec3& b, const Vec3& normal,
                                       double offset, double eps = 1e-12) noexcept {
    const double da = normal.dot(a) + offset;
    const double db = normal.dot(b) + offset;
    if (std::fabs(da - db) < eps) return {};  // 平行
    const double t = da / (da - db);
    if (t < 0.0 || t > 1.0) return {};
    return {true, t};
}

// 两个轴对齐盒是否重叠（中心 + 半长）。
[[nodiscard]] inline bool box_overlap(const Vec3& ca, const Vec3& ha, const Vec3& cb,
                                      const Vec3& hb) noexcept {
    return std::fabs(ca.x - cb.x) <= ha.x + hb.x && std::fabs(ca.y - cb.y) <= ha.y + hb.y &&
           std::fabs(ca.z - cb.z) <= ha.z + hb.z;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_INTERSECT3_HPP
