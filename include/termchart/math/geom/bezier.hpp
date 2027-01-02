// bezier —— math/geom/bezier.hpp —— 二次/三次贝塞尔（header-only）
// math/geom/bezier.hpp —— 二次/三次贝塞尔（header-only）
#ifndef TERMCHART_MATH_GEOM_BEZIER_HPP
#define TERMCHART_MATH_GEOM_BEZIER_HPP

#include <algorithm>

#include "termchart/math/geom/aabb.hpp"

namespace termchart::math::geom {

[[nodiscard]] inline Point2 bezier2(const Point2& p0, const Point2& p1,
                                    const Point2& p2, double t) noexcept {
    const double s = 1.0 - t;
    return p0 * (s * s) + p1 * (2.0 * s * t) + p2 * (t * t);
}

[[nodiscard]] inline Point2 bezier3(const Point2& p0, const Point2& p1,
                                    const Point2& p2, const Point2& p3, double t) noexcept {
    const double s = 1.0 - t;
    return p0 * (s * s * s) + p1 * (3.0 * s * s * t) +
           p2 * (3.0 * s * t * t) + p3 * (t * t * t);
}

[[nodiscard]] inline Point2 bezier2_derivative(const Point2& p0, const Point2& p1,
                                               const Point2& p2, double t) noexcept {
    return (p1 - p0) * (2.0 * (1.0 - t)) + (p2 - p1) * (2.0 * t);
}

// 控制点凸包即为曲线包围盒（比逐点采样更稳、更快）。
[[nodiscard]] inline Aabb2 bezier2_bounds(const Point2& p0, const Point2& p1,
                                          const Point2& p2) noexcept {
    Aabb2 box;
    box.expand(p0); box.expand(p1); box.expand(p2);
    return box;
}

[[nodiscard]] inline double bezier_length(const Point2& p0, const Point2& p1,
                                          const Point2& p2, std::size_t steps = 32) noexcept {
    if (steps == 0) return 0.0;
    double total = 0.0;
    Point2 prev = p0;
    for (std::size_t i = 1; i <= steps; ++i) {
        const Point2 next = bezier2(p0, p1, p2,
                                    static_cast<double>(i) / static_cast<double>(steps));
        total += (next - prev).length();
        prev = next;
    }
    return total;
}

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_BEZIER_HPP
