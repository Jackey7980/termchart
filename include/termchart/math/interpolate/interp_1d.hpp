// math/interp_1d.hpp —— 一维插值子命名空间入口（header-only）
//
// 实现真源在 math/interpolate.hpp（linear_at / CubicSpline / PchipSpline 已全量落地），
// 本文件只按结构文档 5.4 暴露 math::interpolate 子命名空间，不复制算法。
#ifndef TERMCHART_MATH_INTERP_1D_HPP
#define TERMCHART_MATH_INTERP_1D_HPP

#include "termchart/math/interpolate/interpolate.hpp"

namespace termchart::math::interpolate {
using ::termchart::math::linear_at;
using ::termchart::math::CubicSpline;
using ::termchart::math::PchipSpline;
using ::termchart::math::smooth_step;
}  // namespace termchart::math::interpolate

#endif  // TERMCHART_MATH_INTERP_1D_HPP
