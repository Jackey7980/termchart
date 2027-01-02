// ray —— math/geom/ray.hpp —— 射线（header-only）
// math/geom/ray.hpp —— 射线（header-only）
#ifndef TERMCHART_MATH_GEOM_RAY_HPP
#define TERMCHART_MATH_GEOM_RAY_HPP

#include <algorithm>

#include "termchart/math/geom/segment.hpp"

namespace termchart::math::geom {

struct Ray2 {
    Point2 origin{};
    Point2 direction{};  // 不强制单位长度

    [[nodiscard]] Point2 at(double t) const noexcept { return origin + direction * t; }
};

// 与线段相交：返回射线参数 t（>=0），否则 false。
[[nodiscard]] inline bool intersects(const Ray2& ray, const Segment2& seg, double& out_t) noexcept {
    const Point2 s = seg.b - seg.a;
    const double denom = ray.direction.x * s.y - ray.direction.y * s.x;
    if (denom == 0.0) return false;
    const Point2 delta = seg.a - ray.origin;
    out_t = (delta.x * s.y - delta.y * s.x) / denom;
    const double u = (delta.x * ray.direction.y - delta.y * ray.direction.x) / denom;
    return out_t >= 0.0 && u >= 0.0 && u <= 1.0;
}

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_RAY_HPP
