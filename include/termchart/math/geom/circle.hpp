// circle —— math/geom/circle.hpp —— 圆（header-only）
// math/geom/circle.hpp —— 圆（header-only）
#ifndef TERMCHART_MATH_GEOM_CIRCLE_HPP
#define TERMCHART_MATH_GEOM_CIRCLE_HPP

#include <cmath>

#include "termchart/math/geom/aabb.hpp"
#include "termchart/math/geom/segment.hpp"

namespace termchart::math::geom {

struct Circle {
    Point2 center{};
    double radius = 0.0;

    [[nodiscard]] bool contains(const Point2& p) const noexcept {
        return (p - center).length() <= radius;
    }
    [[nodiscard]] Aabb2 bounds() const noexcept {
        Aabb2 box;
        box.min = {center.x - radius, center.y - radius};
        box.max = {center.x + radius, center.y + radius};
        box.valid = radius >= 0.0;
        return box;
    }
    [[nodiscard]] double circumference() const noexcept {
        return 2.0 * 3.14159265358979323846 * radius;
    }
    [[nodiscard]] double area() const noexcept {
        return 3.14159265358979323846 * radius * radius;
    }
};

// 线段与圆是否相交（含端点在圆内）。
[[nodiscard]] inline bool intersects(const Segment2& seg, const Circle& circle) noexcept {
    return seg.distance(circle.center) <= circle.radius;
}

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_CIRCLE_HPP
