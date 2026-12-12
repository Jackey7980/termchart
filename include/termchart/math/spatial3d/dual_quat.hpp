// dual_quat.hpp —— 对偶四元数：刚性变换的插值正确表示（header-only）
//
// 为什么需要它：分别对旋转（slerp）与平移（lerp）做插值，得到的是"螺旋线以外"
// 的错误路径——轴心会漂移。对偶四元数把旋转与平移编码进同一个双四元数，
// 用 DLB（dual quaternion linear blending）插值，任意 t 的结果都是刚体变换，
// 且轴心保持不动。终端图表用它做相机/骨骼的平滑过渡。
#ifndef TERMCHART_MATH_SPATIAL3D_DUAL_QUAT_HPP
#define TERMCHART_MATH_SPATIAL3D_DUAL_QUAT_HPP

#include <cmath>

#include "termchart/math/spatial3d/quat.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

struct DualQuat {
    Quat real{};   // 旋转
    Quat dual{};   // 平移编码：dual = 0.5·t·real（t 作纯四元数）

    [[nodiscard]] static constexpr DualQuat identity() noexcept { return {}; }

    [[nodiscard]] static DualQuat from_rotation_translation(const Quat& rotation,
                                                            const Vec3& translation) noexcept {
        const Quat r = rotation.normalized();
        const Quat t{0.0, translation.x, translation.y, translation.z};
        return {r, (t * r) * 0.5};
    }

    // 组合：this ∘ rhs（先 rhs 再 this），与矩阵乘法同序。
    [[nodiscard]] DualQuat operator*(const DualQuat& rhs) const noexcept {
        return {real * rhs.real, real * rhs.dual + dual * rhs.real};
    }

    // 归一化：实部取单位长度，虚部按其与实部的点积修正（防止数值漂移破坏刚体性）。
    [[nodiscard]] DualQuat normalized() const noexcept {
        const double n = real.norm();
        if (!(n > 0.0)) return {};
        const double inv = 1.0 / n;
        Quat r{real.w * inv, real.x * inv, real.y * inv, real.z * inv};
        Quat d{dual.w * inv, dual.x * inv, dual.y * inv, dual.z * inv};
        const double dot_rd = r.dot(d);
        d = d - r * dot_rd;  // 正交化：保证 dual·real = 0
        return {r, d};
    }

    [[nodiscard]] Quat rotation() const noexcept { return real.normalized(); }

    // 平移 = 2·dual·conj(real)，取纯四元数的虚部。
    [[nodiscard]] Vec3 translation() const noexcept {
        const Quat r = real.normalized();
        const Quat t = (dual * r.conjugate()) * 2.0;
        return {t.x, t.y, t.z};
    }

    [[nodiscard]] Vec3 transform_point(const Vec3& p) const noexcept {
        return rotation().rotate(p) + translation();
    }

    [[nodiscard]] Vec3 transform_vector(const Vec3& v) const noexcept { return rotation().rotate(v); }

    // DLB 插值：短弧（real 点积为负时整体取反），退化到 lerp+归一化时仍保持刚体性。
    [[nodiscard]] static DualQuat blend(const DualQuat& a, const DualQuat& b, double t) noexcept {
        DualQuat qb = b;
        double sign = 1.0;
        if (a.real.dot(b.real) < 0.0) {
            qb = {-b.real, -b.dual};
            sign = -1.0;
        }
        (void)sign;
        DualQuat r{a.real + (qb.real - a.real) * t, a.dual + (qb.dual - a.dual) * t};
        return r.normalized();
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_DUAL_QUAT_HPP
