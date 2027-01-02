// ellipse —— math/geom/ellipse.hpp —— 椭圆（header-only）
// math/geom/ellipse.hpp —— 椭圆（header-only）
#ifndef TERMCHART_MATH_GEOM_ELLIPSE_HPP
#define TERMCHART_MATH_GEOM_ELLIPSE_HPP

#include <cmath>

#include "termchart/math/geom/aabb.hpp"

namespace termchart::math::geom {

struct Ellipse {
    Point2 center{};
    double radius_x = 0.0;
    double radius_y = 0.0;

    [[nodiscard]] bool valid() const noexcept { return radius_x > 0.0 && radius_y > 0.0; }
    [[nodiscard]] bool contains(const Point2& p) const noexcept {
        if (!valid()) return false;
        const double dx = (p.x - center.x) / radius_x;
        const double dy = (p.y - center.y) / radius_y;
        return dx * dx + dy * dy <= 1.0;
    }
    [[nodiscard]] Aabb2 bounds() const noexcept {
        Aabb2 box;
        box.min = {center.x - radius_x, center.y - radius_y};
        box.max = {center.x + radius_x, center.y + radius_y};
        box.valid = valid();
        return box;
    }
    [[nodiscard]] Point2 at(double radians) const noexcept {
        return {center.x + radius_x * std::cos(radians),
                center.y + radius_y * std::sin(radians)};
    }
};

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_ELLIPSE_HPP
