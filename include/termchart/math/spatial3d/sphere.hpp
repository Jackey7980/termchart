// sphere.hpp —— 包围球与球体求交（header-only）
//
// 包围球只用于**剔除与自动取景**，不追求最紧：中心取包围盒中心、半径取到最远点，
// 加 2% 余量吸收浮点误差。最紧包围球（Welzl）在 3D 里代价高而收益仅几个百分点，
// 对终端图表毫无意义，因此刻意不做。
#ifndef TERMCHART_MATH_SPATIAL3D_SPHERE_HPP
#define TERMCHART_MATH_SPATIAL3D_SPHERE_HPP

#include <cmath>
#include <span>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

struct Sphere3 {
    Vec3 center{};
    double radius = 0.0;

    [[nodiscard]] bool contains(const Vec3& p) const noexcept {
        return (p - center).length() <= radius;
    }

    [[nodiscard]] bool intersects(const Sphere3& o) const noexcept {
        return (o.center - center).length() <= radius + o.radius;
    }

    // 与轴对齐盒（中心 + 半长）求交：把中心夹到盒内取最近点。
    [[nodiscard]] bool intersects_box(const Vec3& box_center, const Vec3& half_extents) const noexcept {
        const double dx = std::fmax(0.0, std::fabs(center.x - box_center.x) - half_extents.x);
        const double dy = std::fmax(0.0, std::fabs(center.y - box_center.y) - half_extents.y);
        const double dz = std::fmax(0.0, std::fabs(center.z - box_center.z) - half_extents.z);
        return dx * dx + dy * dy + dz * dz <= radius * radius;
    }

    // 由点集求包围球（空点集返回零球）。
    [[nodiscard]] static Sphere3 from_points(std::span<const Vec3> points) noexcept {
        if (points.empty()) return {};
        Vec3 lo = points[0];
        Vec3 hi = points[0];
        for (const Vec3& p : points) {
            lo = {std::fmin(lo.x, p.x), std::fmin(lo.y, p.y), std::fmin(lo.z, p.z)};
            hi = {std::fmax(hi.x, p.x), std::fmax(hi.y, p.y), std::fmax(hi.z, p.z)};
        }
        Sphere3 s;
        s.center = (lo + hi) * 0.5;
        double r2 = 0.0;
        for (const Vec3& p : points) {
            const Vec3 d = p - s.center;
            r2 = std::fmax(r2, d.dot(d));
        }
        s.radius = std::sqrt(r2) * 1.02;
        return s;
    }

    // 从"盒子中心 + 半长"构造（与 from_points 同一余量约定）。
    [[nodiscard]] static Sphere3 from_box(const Vec3& box_center, const Vec3& half_extents) noexcept {
        Sphere3 s;
        s.center = box_center;
        s.radius = half_extents.length() * 1.02;
        return s;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SPHERE_HPP
