// triangle.hpp —— 三角形语义（法线/面积/重心/包含判定，header-only）
//
// 2D/3D 的通用多边形算法在 geom/，这里只放**三角形**这一种最常用的形状：
// 它的重心坐标有解析解、包含判定无歧义，因此值得单独一个类型而不是走通用多边形。
#ifndef TERMCHART_MATH_SPATIAL3D_TRIANGLE_HPP
#define TERMCHART_MATH_SPATIAL3D_TRIANGLE_HPP

#include <cmath>

#include "termchart/math/vec/vec3.hpp"
#include "termchart/math/vec/vec_utils.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

struct Triangle3 {
    Vec3 a{};
    Vec3 b{};
    Vec3 c{};

    [[nodiscard]] Vec3 edge_ab() const noexcept { return b - a; }
    [[nodiscard]] Vec3 edge_ac() const noexcept { return c - a; }

    // 未归一化法线 = 边长乘积 × sin(夹角)；退化三角形返回零向量。
    [[nodiscard]] Vec3 normal_unnormalized() const noexcept { return cross(edge_ab(), edge_ac()); }

    [[nodiscard]] Vec3 normal() const noexcept {
        const Vec3 n = normal_unnormalized();
        const double len = n.length();
        return len > 1e-15 ? n * (1.0 / len) : Vec3{0.0, 0.0, 0.0};
    }

    [[nodiscard]] double area() const noexcept { return 0.5 * normal_unnormalized().length(); }

    [[nodiscard]] Vec3 centroid() const noexcept { return (a + b + c) * (1.0 / 3.0); }

    [[nodiscard]] Vec3 barycentric(const Vec3& p) const noexcept {
        const Vec3 v0 = b - a;
        const Vec3 v1 = c - a;
        const Vec3 v2 = p - a;
        const double d00 = v0.dot(v0);
        const double d01 = v0.dot(v1);
        const double d11 = v1.dot(v1);
        const double d20 = v2.dot(v0);
        const double d21 = v2.dot(v1);
        const double denom = d00 * d11 - d01 * d01;
        if (std::fabs(denom) < 1e-18) return {1.0, 0.0, 0.0};  // 退化：全部算在 a 上
        const double v = (d11 * d20 - d01 * d21) / denom;
        const double w = (d00 * d21 - d01 * d20) / denom;
        return {1.0 - v - w, v, w};
    }

    // 包含判定用重心坐标 + 容差：投影到三角平面后判，因此点略高于平面也能判为内含
    // （终端渲染的坐标精度只有 1e-3 量级，严格共面判定会误判）。
    [[nodiscard]] bool contains(const Vec3& p, double eps = 1e-9) const noexcept {
        const Vec3 bc = barycentric(p);
        return bc.x >= -eps && bc.y >= -eps && bc.z >= -eps;
    }

    // 按重心坐标插值（颜色/UV/法线都走这一个入口）。
    [[nodiscard]] Vec3 interpolate(const Vec3& bc) const noexcept {
        return a * bc.x + b * bc.y + c * bc.z;
    }

    // 绕序是否与参考方向一致（用于背面剔除：与视线方向点乘）。
    [[nodiscard]] bool faces(const Vec3& view_dir) const noexcept {
        return normal().dot(view_dir) < 0.0;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_TRIANGLE_HPP
