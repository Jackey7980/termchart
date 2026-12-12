// pose.hpp —— 位姿：位置 + 朝向 + 缩放（header-only）
//
// `Pose` 是"场景里一个对象在哪、朝哪、多大"，与 `Affine3`（通用仿射）的区别是
// 它把缩放单独放且**总是可逆**（compute 时跳过零缩放）。场景图节点、拾取、
// 相机跟随都用它；要矩阵就 `to_mat4()`，要反变换就 `inverse()`。
#ifndef TERMCHART_MATH_SPATIAL3D_POSE_HPP
#define TERMCHART_MATH_SPATIAL3D_POSE_HPP

#include <cmath>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/quat.hpp"
#include "termchart/math/spatial3d/rotation.hpp"

namespace termchart::math::spatial3d {

struct Pose {
    Vec3 position{};
    Quat orientation{};
    Vec3 scale{1.0, 1.0, 1.0};

    [[nodiscard]] static constexpr Pose identity() noexcept { return {}; }

    [[nodiscard]] Mat4 to_mat4() const noexcept {
        return Mat4::translate(position.x, position.y, position.z) * orientation.to_mat4() *
               Mat4::scale(scale.x, scale.y, scale.z);
    }

    [[nodiscard]] Vec3 transform_point(const Vec3& p) const noexcept {
        const Vec3 s{p.x * scale.x, p.y * scale.y, p.z * scale.z};
        return orientation.rotate(s) + position;
    }

    // 方向只吃旋转与缩放，不吃平移。
    [[nodiscard]] Vec3 transform_vector(const Vec3& v) const noexcept {
        return orientation.rotate(Vec3{v.x * scale.x, v.y * scale.y, v.z * scale.z});
    }

    // 反变换：p_local = R⁻¹·(p_world - position) / scale。
    // 任一分量缩放为 0 时该分量按 0 处理（不产生 inf）——不可逆的位姿在
    // 拾取里表现为"该轴退化"，比抛异常或返回 NaN 更容易排查。
    [[nodiscard]] Vec3 inverse_point(const Vec3& p) const noexcept {
        const Vec3 d = orientation.conjugate().rotate(p - position);
        return {inv_or_zero(scale.x) * d.x, inv_or_zero(scale.y) * d.y, inv_or_zero(scale.z) * d.z};
    }

    [[nodiscard]] Vec3 forward() const noexcept { return orientation.rotate({0.0, 0.0, -1.0}); }
    [[nodiscard]] Vec3 up() const noexcept { return orientation.rotate({0.0, 1.0, 0.0}); }
    [[nodiscard]] Vec3 right() const noexcept { return orientation.rotate({1.0, 0.0, 0.0}); }

    // 朝目标看：朝向取 look_rotation（不是最短弧——相机要的是"看向 -Z"的完整基）。
    void look_at(const Vec3& target, const Vec3& up_hint = {0.0, 1.0, 0.0}) noexcept {
        orientation = look_rotation(position, target, up_hint);
    }

    // 前进（沿当前朝向平移），用于第一人称相机。
    void move_forward(double distance) noexcept { position = position + forward() * distance; }

private:
    [[nodiscard]] static double inv_or_zero(double s) noexcept {
        return std::fabs(s) > 1e-12 ? 1.0 / s : 0.0;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_POSE_HPP
