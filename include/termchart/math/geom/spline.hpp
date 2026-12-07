// math/geom/spline.hpp —— Catmull-Rom 样条（header-only）
//
// 与 math/interpolate.hpp 的自然三次样条互补：这里给的是**途经点**样条（图形/CAD），
// 那边是数据域插值（图表补点）。两者不互相替代。
#ifndef TERMCHART_MATH_GEOM_SPLINE_HPP
#define TERMCHART_MATH_GEOM_SPLINE_HPP

#include "termchart/math/geom/aabb.hpp"

namespace termchart::math::geom {

// 均匀 Catmull-Rom；p1→p2 段，t ∈ [0,1]。端点用镜像外推，无需额外控制点。
[[nodiscard]] inline Point2 catmull_rom(const Point2& p0, const Point2& p1,
                                        const Point2& p2, const Point2& p3,
                                        double t) noexcept {
    const double t2 = t * t;
    const double t3 = t2 * t;
    return (p1 * 2.0
         + (p2 - p0) * t
         + (p0 * 2.0 - p1 * 5.0 + p2 * 4.0 - p3) * t2
         + (-p0 + p1 * 3.0 - p2 * 3.0 + p3) * t3) * 0.5;
}

// Hermite：给定两端点与切线。
[[nodiscard]] constexpr Point2 hermite(const Point2& p0, const Point2& m0,
                                       const Point2& p1, const Point2& m1,
                                       double t) noexcept {
    const double t2 = t * t, t3 = t2 * t;
    return p0 * (2.0 * t3 - 3.0 * t2 + 1.0)
         + m0 * (t3 - 2.0 * t2 + t)
         + p1 * (-2.0 * t3 + 3.0 * t2)
         + m1 * (t3 - t2);
}

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_SPLINE_HPP
