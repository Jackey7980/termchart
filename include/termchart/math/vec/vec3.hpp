// math/vec/vec3.hpp —— 3D 向量别名（header-only）
//
// 同 vec2.hpp：别名头，真源是 unit.hpp 的 `Unit<3, Scalar>`。
#ifndef TERMCHART_MATH_VEC_VEC3_HPP
#define TERMCHART_MATH_VEC_VEC3_HPP

#include "termchart/math/vec/unit.hpp"

namespace termchart::math::vec {

using Vec3 = Unit<3, double>;
using Vec3f = Unit<3, float>;
using Vec3i = Unit<3, int>;

}  // namespace termchart::math::vec

#endif  // TERMCHART_MATH_VEC_VEC3_HPP
