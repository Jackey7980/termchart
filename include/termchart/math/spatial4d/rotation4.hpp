// rotation4.hpp —— 六个平面生成元与双旋转（header-only）
//
// 4D 旋转的自由度是 6（三个两两正交的旋转平面两两组合）。`rotate_plane` 来自
// mat5，本文件只补"语义层"：把平面写成命名常量、给出**双旋转**（两个正交平面
// 同时旋转，等角或不等角）的构造与判定。
//
// 关键事实：SO(4) 里任意两个**正交平面**的旋转互不干扰，因此可以直接相乘；
// 两个不垂直的平面组合后不再是"绕平面转"，必须走 so4.hpp 的指数映射。
#ifndef TERMCHART_MATH_SPATIAL4D_ROTATION4_HPP
#define TERMCHART_MATH_SPATIAL4D_ROTATION4_HPP

#include <cmath>

#include "termchart/math/spatial4d/mat5.hpp"

namespace termchart::math::spatial4d {

// 六个旋转平面（用两轴下标标识）。
enum class Plane4 { xy = 0, xz = 1, xw = 2, yz = 3, yw = 4, zw = 5 };

namespace detail {
constexpr int kPlaneAxis[6][2] = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};
}  // namespace detail

[[nodiscard]] constexpr std::pair<int, int> plane_axes(Plane4 p) noexcept {
    return {detail::kPlaneAxis[static_cast<int>(p)][0], detail::kPlaneAxis[static_cast<int>(p)][1]};
}

// 绕给定平面的旋转（rad 为正时第 i 轴转向第 j 轴）。
[[nodiscard]] constexpr Mat5 rotate_about(Plane4 p, double radians) noexcept {
    const auto [i, j] = plane_axes(p);
    return rotate_plane(i, j, radians);
}

// 双旋转：两个正交平面各转一个角。angles 顺序与 Plane4 的顺序一致（6 个）。
// 正交平面之间可交换，直接连乘即可；非正交平面请改用 so4_exp。
[[nodiscard]] inline Mat5 double_rotation(Plane4 a, double angle_a, Plane4 b, double angle_b) noexcept {
    if (a == b) return rotate_about(a, angle_a + angle_b);
    return rotate_about(a, angle_a) * rotate_about(b, angle_b);
}

// 等角双旋转（isoclinic）：两个正交平面转同样的角。4D 里这类旋转是"左右乘同一
// 单位四元数"的那一半，可视化上表现为所有点都沿等距的螺旋线运动。
[[nodiscard]] inline Mat5 isoclinic_rotation(Plane4 a, Plane4 b, double radians) noexcept {
    return double_rotation(a, radians, b, radians);
}

// 判断两个平面是否正交（共享一条轴即正交：4D 里平面 {xy} 与 {zw} 正交，
// {xy} 与 {xz} 共享 x 轴也正交——判据是"轴集合交集为空 或 交集非空但不成同平面"。
// 这里采用严格定义：无公共轴才算正交平面，共享轴的组合不可交换。
[[nodiscard]] constexpr bool orthogonal_planes(Plane4 a, Plane4 b) noexcept {
    const auto [ai, aj] = plane_axes(a);
    const auto [bi, bj] = plane_axes(b);
    return ai != bi && ai != bj && aj != bi && aj != bj;
}

// 从 6 个平面角构造旋转（平面按 Plane4 顺序；非正交平面组合走指数映射）。
// 用"分块小角近似 + 乘积累加"不如直接走 so4_exp——这里直接委托，见头文件末尾。
[[nodiscard]] Mat5 from_plane_angles(const double angles[6]) noexcept;

}  // namespace termchart::math::spatial4d

#include "termchart/math/spatial4d/so4.hpp"

namespace termchart::math::spatial4d {

inline Mat5 from_plane_angles(const double angles[6]) noexcept {
    return so4_exp(angles);
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_ROTATION4_HPP
