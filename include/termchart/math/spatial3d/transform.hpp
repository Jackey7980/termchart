// transform.hpp —— 变换的组合/分解与相机投影构造（header-only）
//
// 本文件是"语义层薄壳"：组合/分解、look_at、perspective、auto_fit 都在这里，
// 底层仍然只调用 Mat4 的成员构造，不重新推导矩阵公式。分解出的平移/旋转/缩放
// 与 `Affine3`（分离存储）配合使用；需要四元数就直接取 `rotation()`。
#ifndef TERMCHART_MATH_SPATIAL3D_TRANSFORM_HPP
#define TERMCHART_MATH_SPATIAL3D_TRANSFORM_HPP

#include <cmath>

#include "termchart/math/spatial3d/affine3.hpp"
#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/quat.hpp"

namespace termchart::math::spatial3d {

// 绘制顺序友好的组合：translate(t) · rotate(r) · scale(s)
// （先缩放、再旋转、最后平移——这是建模软件的通行语义，也是 SRT 的名字来源）。
[[nodiscard]] inline Mat4 compose(const Vec3& translation, const Quat& rotation, const Vec3& scale) noexcept {
    return Mat4::translate(translation.x, translation.y, translation.z) * rotation.to_mat4() *
           Mat4::scale(scale.x, scale.y, scale.z);
}

struct Decomposed {
    Vec3 translation{};
    Quat rotation{};
    Vec3 scale{1.0, 1.0, 1.0};
    bool mirrored = false;  // 行列式为负（含镜像），rotation 已按右手旋转修正
};

// 分解为 T/R/S。假设矩阵是"平移 + 旋转 + 正/负缩放"（不含错切）；含错切时
// 结果是最接近的 T/R/S（Gram-Schmidt 取正交部分），不报错也不猜测错切量。
[[nodiscard]] inline Decomposed decompose(const Mat4& m) noexcept {
    Decomposed d;
    d.translation = {m.at(0, 3), m.at(1, 3), m.at(2, 3)};
    Vec3 c0{m.at(0, 0), m.at(1, 0), m.at(2, 0)};
    Vec3 c1{m.at(0, 1), m.at(1, 1), m.at(2, 1)};
    Vec3 c2{m.at(0, 2), m.at(1, 2), m.at(2, 2)};
    d.scale = {c0.length(), c1.length(), c2.length()};
    // 行列式为负说明有一轴被翻转；把 Z 缩放记成负值，旋转仍是右手系。
    const double det = c0.dot(cross(c1, c2));
    if (det < 0.0) {
        d.mirrored = true;
        d.scale.z = -d.scale.z;
        c2 = c2 * -1.0;
    }
    Affine3 a;
    a.linear.at(0, 0) = c0.x; a.linear.at(0, 1) = c1.x; a.linear.at(0, 2) = c2.x;
    a.linear.at(1, 0) = c0.y; a.linear.at(1, 1) = c1.y; a.linear.at(1, 2) = c2.y;
    a.linear.at(2, 0) = c0.z; a.linear.at(2, 1) = c1.z; a.linear.at(2, 2) = c2.z;
    d.rotation = a.rotation();
    return d;
}

// 视图矩阵：与 Mat4::look_at 同一实现，这里只是给它一个"语义名"，
// 便于调用方在读代码时区分"视图矩阵"与"模型矩阵"。
[[nodiscard]] inline Mat4 view_matrix(const Vec3& eye, const Vec3& center,
                                      const Vec3& up = {0.0, 1.0, 0.0}) noexcept {
    return Mat4::look_at(eye, center, up);
}

// 透视投影：fovy 用**角度**（用户输入层），内部转弧度。
// 与 mat4.hpp 的自由函数 `perspective(fovy_rad, ...)` 刻意分开命名，避免误传角度。
[[nodiscard]] inline Mat4 perspective_deg(double fovy_deg, double aspect, double near_plane,
                                          double far_plane) noexcept {
    return Mat4::perspective_mutable(fovy_deg * 0.017453292519943295769, aspect, near_plane, far_plane);
}

// 正交投影：围绕原点、给定半宽半高。
[[nodiscard]] inline Mat4 ortho_extent(double half_width, double half_height, double near_plane,
                                       double far_plane) noexcept {
    return Mat4::ortho(-half_width, half_width, -half_height, half_height, near_plane, far_plane);
}

// 自动取景：把半径为 radius 的包围球完整放进 fovy/aspect 的视锥，
// 返回相机到目标的距离。给 `make_camera` 之外的自定义相机用。
// 注意要同时满足垂直与水平两个方向：横向视场更窄时按横向算。
[[nodiscard]] inline double fit_distance(double radius, double fovy_deg, double aspect) noexcept {
    if (!(radius > 0.0)) return 1.0;
    const double fovy = fovy_deg * 0.017453292519943295769;
    const double half_v = fovy * 0.5;
    const double half_h = std::atan(std::tan(half_v) * (aspect > 0.0 ? aspect : 1.0));
    const double half = std::fmin(half_v, half_h);
    const double s = std::sin(half > 1e-6 ? half : 1e-6);
    return radius / (s > 1e-6 ? s : 1e-6);
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_TRANSFORM_HPP
