// rotation.hpp —— 旋转的常用构造/分解（header-only）
//
// 这里放"由两个方向算一个旋转"这类几何语义，纯矩阵代数在 matrix/，旋转表示在
// quat.hpp；本文件只做**语义层**：从一个/两个向量直接得到旋转，避免调用方
// 反复手写 Rodrigues 公式与正交化。
#ifndef TERMCHART_MATH_SPATIAL3D_ROTATION_HPP
#define TERMCHART_MATH_SPATIAL3D_ROTATION_HPP

#include <cmath>

#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/quat.hpp"
#include "termchart/math/vec/vec_utils.hpp"

namespace termchart::math::spatial3d {

// 两个方向的旋转：把 from 转到 to，转过的是它们之间的**最短弧**（不引入额外的翻滚）。
// 反向（夹角 ≈ 180°）时最短弧不唯一，这里选与 from 最不平行的坐标轴做转轴，
// 结果确定且可复现——比"返回单位四元数"更有用，也不会产生 NaN。
[[nodiscard]] inline Quat rotation_between(const Vec3& from, const Vec3& to) noexcept {
    const double lf = from.length();
    const double lt = to.length();
    if (!(lf > 0.0) || !(lt > 0.0)) return {};
    const Vec3 a = from * (1.0 / lf);
    const Vec3 b = to * (1.0 / lt);
    const double d = a.dot(b);
    if (d < -0.999999) {
        // 反向：取与 a 最不平行的基底叉乘当转轴。
        const Vec3 helper = std::fabs(a.x) < 0.9 ? Vec3{1.0, 0.0, 0.0} : Vec3{0.0, 1.0, 0.0};
        const Vec3 axis = cross(a, helper).normalized();
        return Quat::from_axis_angle(axis, 3.14159265358979323846);
    }
    if (d > 0.999999) return {};
    const Vec3 axis = cross(a, b);  // 未归一化，长度 = sin θ
    return Quat{1.0 + d, axis.x, axis.y, axis.z}.normalized();
}

// 视线朝向：从 eye 看向 target，up 决定翻滚。up 与视线近平行时自动换备用上方向
// （与 Camera::basis() 同一判定阈值），保证 look_at 永远不退化。
[[nodiscard]] inline Quat look_rotation(const Vec3& eye, const Vec3& target,
                                        const Vec3& up = {0.0, 1.0, 0.0}) noexcept {
    const Vec3 fwd = (target - eye).normalized();
    Vec3 up_used = up;
    if (std::fabs(fwd.dot(up_used.normalized())) > 0.999) {
        up_used = std::fabs(fwd.y) < 0.9 ? Vec3{0.0, 1.0, 0.0} : Vec3{0.0, 0.0, 1.0};
    }
    const Vec3 right = cross(fwd, up_used).normalized();
    const Vec3 true_up = cross(right, fwd);
    // 列向量构成的旋转矩阵（right, up, -fwd）——相机看向 -Z 的约定。
    Mat4 m;
    m.at(0, 0) = right.x;  m.at(0, 1) = true_up.x;  m.at(0, 2) = -fwd.x;
    m.at(1, 0) = right.y;  m.at(1, 1) = true_up.y;  m.at(1, 2) = -fwd.y;
    m.at(2, 0) = right.z;  m.at(2, 1) = true_up.z;  m.at(2, 2) = -fwd.z;
    return Quat::from_mat4(m);
}

// 轴角 -> 矩阵（四元数中转，避免单独维护一套 Rodrigues 展开）。
[[nodiscard]] inline Mat4 axis_angle_mat4(const Vec3& axis, double radians) noexcept {
    return Quat::from_axis_angle(axis, radians).to_mat4();
}

// 绕任意过原点的轴旋转；pivot 非零时等价于 translate(pivot)·R·translate(-pivot)。
[[nodiscard]] inline Mat4 rotate_about(const Vec3& pivot, const Vec3& axis, double radians) noexcept {
    const Mat4 r = axis_angle_mat4(axis, radians);
    return Mat4::translate(pivot.x, pivot.y, pivot.z) * r *
           Mat4::translate(-pivot.x, -pivot.y, -pivot.z);
}

// 把向量的正交基取出来（右手系）：第一个分量归一化，第二个 Gram-Schmidt 正交化，
// 第三个直接叉乘。用于从法线快速造 TBN（切线空间）。
[[nodiscard]] inline bool orthonormal_basis(const Vec3& normal, Vec3& t, Vec3& b) noexcept {
    const double len = normal.length();
    if (!(len > 1e-12)) return false;
    const Vec3 n = normal * (1.0 / len);
    const Vec3 helper = std::fabs(n.x) < 0.9 ? Vec3{1.0, 0.0, 0.0} : Vec3{0.0, 1.0, 0.0};
    t = cross(helper, n).normalized();
    b = cross(n, t);
    return true;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_ROTATION_HPP
