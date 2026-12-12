// obb.hpp —— 有向包围盒（OBB，header-only）
//
// OBB 存在的意义是**倾斜物体的紧包围**：AABB 对旋转 45° 的长条会膨胀到 2 倍，
// 剔除精度直接掉一半。这里只做"中心 + 三个正交半轴"的表示与最常用的两个判定
// （点包含、OBB-OBB），不实现最紧 OBB 拟合（需要协方差 + PCA 特征向量）。
#ifndef TERMCHART_MATH_SPATIAL3D_OBB_HPP
#define TERMCHART_MATH_SPATIAL3D_OBB_HPP

#include <cmath>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/sphere.hpp"

namespace termchart::math::spatial3d {

struct Obb3 {
    Vec3 center{};
    Vec3 half_extents{1.0, 1.0, 1.0};
    Mat4 orientation{};  // 只用左上 3×3，三个列向量为局部轴

    [[nodiscard]] Vec3 axis(int i) const noexcept {
        return {orientation.at(0, i), orientation.at(1, i), orientation.at(2, i)};
    }

    // 世界坐标 -> 局部坐标（减去中点后投影到三个轴上）。
    [[nodiscard]] Vec3 to_local(const Vec3& p) const noexcept {
        const Vec3 d = p - center;
        return {d.dot(axis(0)), d.dot(axis(1)), d.dot(axis(2))};
    }

    [[nodiscard]] Vec3 to_world(const Vec3& local) const noexcept {
        return center + axis(0) * local.x + axis(1) * local.y + axis(2) * local.z;
    }

    [[nodiscard]] bool contains(const Vec3& p) const noexcept {
        const Vec3 l = to_local(p);
        return std::fabs(l.x) <= half_extents.x && std::fabs(l.y) <= half_extents.y &&
               std::fabs(l.z) <= half_extents.z;
    }

    // 与盒子中心的最近点（内部点返回自身）。
    [[nodiscard]] Vec3 closest_point(const Vec3& p) const noexcept {
        const Vec3 l = to_local(p);
        const Vec3 clamped{std::fmax(-half_extents.x, std::fmin(half_extents.x, l.x)),
                           std::fmax(-half_extents.y, std::fmin(half_extents.y, l.y)),
                           std::fmax(-half_extents.z, std::fmin(half_extents.z, l.z))};
        return to_world(clamped);
    }

    [[nodiscard]] Sphere3 bounding_sphere() const noexcept {
        Sphere3 s;
        s.center = center;
        s.radius = half_extents.length() * 1.02;
        return s;
    }

    // OBB-OBB：分离轴定理，15 根轴（3+3+9）。任一根轴上投影区间不重叠即分离。
    // 交叉轴（Ai×Bj）长度接近 0（两轴近平行）时跳过——那根轴退化，测它只会引入
    // 数值噪声，标准做法就是跳过。
    [[nodiscard]] bool intersects(const Obb3& o, double eps = 1e-12) const noexcept {
        const Vec3 a0 = axis(0), a1 = axis(1), a2 = axis(2);
        const Vec3 b0 = o.axis(0), b1 = o.axis(1), b2 = o.axis(2);
        const Vec3 t = o.center - center;
        const Vec3 ha = half_extents;
        const Vec3 hb = o.half_extents;

        const Vec3 axes_self[3] = {a0, a1, a2};
        const Vec3 axes_other[3] = {b0, b1, b2};
        const double ha_arr[3] = {ha.x, ha.y, ha.z};
        const double hb_arr[3] = {hb.x, hb.y, hb.z};

        for (int i = 0; i < 3; ++i) {
            const double ra = ha_arr[i];
            const double rb = hb_arr[0] * std::fabs(axes_other[0].dot(axes_self[i])) +
                              hb_arr[1] * std::fabs(axes_other[1].dot(axes_self[i])) +
                              hb_arr[2] * std::fabs(axes_other[2].dot(axes_self[i]));
            if (std::fabs(t.dot(axes_self[i])) > ra + rb) return false;
        }
        for (int j = 0; j < 3; ++j) {
            const double ra = ha_arr[0] * std::fabs(axes_other[j].dot(axes_self[0])) +
                              ha_arr[1] * std::fabs(axes_other[j].dot(axes_self[1])) +
                              ha_arr[2] * std::fabs(axes_other[j].dot(axes_self[2]));
            const double rb = hb_arr[j];
            if (std::fabs(t.dot(axes_other[j])) > ra + rb) return false;
        }
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                const Vec3 axis = cross(axes_self[i], axes_other[j]);
                const double len = axis.length();
                if (len < eps) continue;  // 近平行：这根本身退化
                const Vec3 n = axis * (1.0 / len);
                const double ra = ha_arr[0] * std::fabs(n.dot(axes_self[0])) +
                                  ha_arr[1] * std::fabs(n.dot(axes_self[1])) +
                                  ha_arr[2] * std::fabs(n.dot(axes_self[2]));
                const double rb = hb_arr[0] * std::fabs(n.dot(axes_other[0])) +
                                  hb_arr[1] * std::fabs(n.dot(axes_other[1])) +
                                  hb_arr[2] * std::fabs(n.dot(axes_other[2]));
                if (std::fabs(n.dot(t)) > ra + rb) return false;
            }
        }
        return true;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_OBB_HPP
