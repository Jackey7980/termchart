// math/spatial3d/cross2.hpp —— 2D 有向面积（header-only）
//
// 三角采样、三角化、点在多边形内判定都要同一份「2× 有向面积」。
// 曾经 sample_triangle / triangulate 各写一份，单头拼接时 ODR 冲突（同名同签名重定义），
// 因此抽到这里当唯一真源。本头自足：直接用 vec::Vec2，不依赖外部 using 别名。
#ifndef TERMCHART_MATH_SPATIAL3D_CROSS2_HPP
#define TERMCHART_MATH_SPATIAL3D_CROSS2_HPP

#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::spatial3d {

namespace detail {

// 2 × 三角形 (o, a, b) 的有向面积：逆时针为正，顺时针为负，共线为 0。
[[nodiscard]] inline double cross2(const vec::Vec2& o, const vec::Vec2& a, const vec::Vec2& b) noexcept {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

}  // namespace detail

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_CROSS2_HPP
