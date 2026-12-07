// math/vec/vec2.hpp —— 2D 向量别名（header-only）
//
// 策略 A：结构体只有 `Unit<Dim, Scalar>` 一份，本头只给 2D 常用组合起人话名字，
// 不引入新类型、不做任何运算转发（运算一律在 unit.hpp 的 UnitOps 里）。
#ifndef TERMCHART_MATH_VEC_VEC2_HPP
#define TERMCHART_MATH_VEC_VEC2_HPP

#include "termchart/math/vec/unit.hpp"

namespace termchart::math::vec {

using Vec2 = Unit<2, double>;
using Vec2f = Unit<2, float>;
using Vec2i = Unit<2, int>;

}  // namespace termchart::math::vec

#endif  // TERMCHART_MATH_VEC_VEC2_HPP
