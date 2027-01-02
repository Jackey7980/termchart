// aabb —— math/geom/aabb.hpp —— 轴对齐包围盒（header-only）
// math/geom/aabb.hpp —— 轴对齐包围盒（header-only）
#ifndef TERMCHART_MATH_GEOM_AABB_HPP
#define TERMCHART_MATH_GEOM_AABB_HPP

#include <algorithm>
#include <cmath>

#include "termchart/math/vec/unit.hpp"

namespace termchart::math::geom {

using Point2 = vec::Unit<2, double>;

struct Aabb2 {
    Point2 min{};
    Point2 max{};
    bool valid = false;

    void expand(const Point2& p) noexcept {
        if (!valid) { min = max = p; valid = true; return; }
        min.x = std::min(min.x, p.x);
        min.y = std::min(min.y, p.y);
        max.x = std::max(max.x, p.x);
        max.y = std::max(max.y, p.y);
    }
    [[nodiscard]] bool contains(const Point2& p) const noexcept {
        return valid && p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y;
    }
    [[nodiscard]] bool intersects(const Aabb2& o) const noexcept {
        return valid && o.valid && !(max.x < o.min.x || o.max.x < min.x ||
                                     max.y < o.min.y || o.max.y < min.y);
    }
    [[nodiscard]] Point2 center() const noexcept {
        return valid ? Point2{(min.x + max.x) * 0.5, (min.y + max.y) * 0.5} : Point2{};
    }
};

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_AABB_HPP
