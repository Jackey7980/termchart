// sdf.hpp —— 有符号距离场原语与布尔运算（header-only）
//
// 约定：**负值在内、正值在外**、单位与世界坐标一致（欧氏距离）。
// 这些函数直接可以喂给 `marching_cubes_from_field` 或 `VolumeGrid` 采样。
//
// 只提供解析原语 + min/max 布尔：不做 BSP、不做网格到 SDF 的烘焙（后者需要
// 距离查询加速结构，落地在 `bbox_tree.hpp` 之外，属于离线工具而非运行时）。
#ifndef TERMCHART_MATH_SPATIAL3D_SDF_HPP
#define TERMCHART_MATH_SPATIAL3D_SDF_HPP

#include <cmath>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

namespace sdf {

[[nodiscard]] inline Vec3 vabs(const Vec3& v) noexcept {
    return {std::fabs(v.x), std::fabs(v.y), std::fabs(v.z)};
}

[[nodiscard]] inline double sphere(const Vec3& p, const Vec3& center, double radius) noexcept {
    return (p - center).length() - radius;
}

// 轴对齐盒：half_extents 是半长。
[[nodiscard]] inline double box(const Vec3& p, const Vec3& center, const Vec3& half_extents) noexcept {
    const Vec3 q = vabs(p - center) - half_extents;
    const double outside = Vec3{std::fmax(q.x, 0.0), std::fmax(q.y, 0.0), std::fmax(q.z, 0.0)}.length();
    const double inside = std::fmin(std::fmax(q.x, std::fmax(q.y, q.z)), 0.0);
    return outside + inside;
}

// 圆环：axis 决定环所在的平面法线（此处默认绕 XZ 平面法线 = Y）。
[[nodiscard]] inline double torus(const Vec3& p, const Vec3& center, double major_radius,
                                  double minor_radius) noexcept {
    const Vec3 d = p - center;
    const double q = std::sqrt(d.x * d.x + d.z * d.z) - major_radius;
    return std::sqrt(q * q + d.y * d.y) - minor_radius;
}

// 胶囊（线段 + 半径）：a、b 为两端点。
[[nodiscard]] inline double capsule(const Vec3& p, const Vec3& a, const Vec3& b, double radius) noexcept {
    const Vec3 ab = b - a;
    const double len2 = ab.dot(ab);
    const double t = len2 > 1e-15 ? std::fmax(0.0, std::fmin(1.0, (p - a).dot(ab) / len2)) : 0.0;
    return (p - (a + ab * t)).length() - radius;
}

// 平面：normal 单位化、offset 为平面到原点距离；正值在半空间外侧。
[[nodiscard]] inline double plane(const Vec3& p, const Vec3& normal, double offset) noexcept {
    const double len = normal.length();
    const Vec3 n = len > 1e-15 ? normal * (1.0 / len) : Vec3{0.0, 1.0, 0.0};
    return p.dot(n) + offset;
}

// —— 布尔运算 ——
[[nodiscard]] inline double union_of(double a, double b) noexcept { return std::fmin(a, b); }
[[nodiscard]] inline double intersect_of(double a, double b) noexcept { return std::fmax(a, b); }
[[nodiscard]] inline double subtract_of(double a, double b) noexcept { return std::fmax(a, -b); }

// 平滑并集：k 越大过渡越圆（k→0 退化为硬并集）。经典多项式版本。
[[nodiscard]] inline double smooth_union(double a, double b, double k) noexcept {
    if (!(k > 0.0)) return std::fmin(a, b);
    const double h = std::fmax(k - std::fabs(a - b), 0.0) / k;
    return std::fmin(a, b) - h * h * k * 0.25;
}

[[nodiscard]] inline double smooth_intersect(double a, double b, double k) noexcept {
    return -smooth_union(-a, -b, k);
}

// 数值法线（中心差分）。解析梯度只对原语有效，组合后只能数值求——
// 统一用数值版本，避免为每个组合维护梯度函数。
[[nodiscard]] inline Vec3 normal_of(const Vec3& p, const Vec3& center, const Vec3& half_extents,
                                    double eps = 1e-3) noexcept {
    const double dx = box({p.x + eps, p.y, p.z}, center, half_extents) -
                      box({p.x - eps, p.y, p.z}, center, half_extents);
    const double dy = box({p.x, p.y + eps, p.z}, center, half_extents) -
                      box({p.x, p.y - eps, p.z}, center, half_extents);
    const double dz = box({p.x, p.y, p.z + eps}, center, half_extents) -
                      box({p.x, p.y, p.z - eps}, center, half_extents);
    const Vec3 g{dx, dy, dz};
    const double len = g.length();
    return len > 1e-15 ? g * (1.0 / len) : Vec3{0.0, 1.0, 0.0};
}

}  // namespace sdf

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SDF_HPP
