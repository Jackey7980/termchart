// math/vec/vec4.hpp —— 4D 向量别名（header-only）
//
// 同 vec2.hpp：别名头，真源是 unit.hpp 的 `Unit<4, Scalar>`。
// 注意 4×4 齐次变换本体在 math/spatial3d、math/spatial4d（L1），本层只提供向量代数。
#ifndef TERMCHART_MATH_VEC_VEC4_HPP
#define TERMCHART_MATH_VEC_VEC4_HPP

#include "termchart/math/vec/unit.hpp"

namespace termchart::math::vec {

using Vec4 = Unit<4, double>;
using Vec4f = Unit<4, float>;
using Vec4i = Unit<4, int>;

}  // namespace termchart::math::vec

#endif  // TERMCHART_MATH_VEC_VEC4_HPP
