// plane —— math/geom/plane.hpp —— 2D 直线/半平面（header-only）
// math/geom/plane.hpp —— 2D 直线/半平面（header-only）
#ifndef TERMCHART_MATH_GEOM_PLANE_HPP
#define TERMCHART_MATH_GEOM_PLANE_HPP

#include <cmath>

#include "termchart/math/geom/aabb.hpp"

namespace termchart::math::geom {

// 法线式：normal · p + offset = 0；normal 未归一化也可，距离会按模长归一。
struct Plane2 {
    Point2 normal{0.0, 1.0};
    double offset = 0.0;

    [[nodiscard]] double signed_distance(const Point2& p) const noexcept {
        const double n = normal.length();
        if (n == 0.0) return 0.0;
        return (normal.dot(p) + offset) / n;
    }
    [[nodiscard]] Point2 project(const Point2& p) const noexcept {
        const double n = normal.length();
        if (n == 0.0) return p;
        return p - normal * (signed_distance(p) / n);
    }
};

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_PLANE_HPP
