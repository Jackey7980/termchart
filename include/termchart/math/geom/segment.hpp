// segment —— math/geom/segment.hpp —— 线段度量与相交（header-only）
// math/geom/segment.hpp —— 线段度量与相交（header-only）
#ifndef TERMCHART_MATH_GEOM_SEGMENT_HPP
#define TERMCHART_MATH_GEOM_SEGMENT_HPP

#include <algorithm>
#include <cmath>

#include "termchart/math/geom/aabb.hpp"

namespace termchart::math::geom {

struct Segment2 {
    Point2 a{};
    Point2 b{};

    [[nodiscard]] double length() const noexcept { return (b - a).length(); }

    [[nodiscard]] Point2 closest_point(const Point2& p) const noexcept {
        const Point2 ab = b - a;
        const double denom = ab.dot(ab);
        if (denom == 0.0) return a;
        const double t = std::clamp(((p - a).dot(ab)) / denom, 0.0, 1.0);
        return a + ab * t;
    }
    [[nodiscard]] double distance(const Point2& p) const noexcept {
        return (p - closest_point(p)).length();
    }
};

// 交点参数 out_t/out_u ∈ [0,1]；平行或不相交返回 false。
[[nodiscard]] inline bool intersects(const Segment2& s1, const Segment2& s2,
                                     double& out_t, double& out_u) noexcept {
    const Point2 r = s1.b - s1.a;
    const Point2 q = s2.b - s2.a;
    const double cross = r.x * q.y - r.y * q.x;
    if (cross == 0.0) return false;
    const Point2 delta = s2.a - s1.a;
    out_t = (delta.x * q.y - delta.y * q.x) / cross;
    out_u = (delta.x * r.y - delta.y * r.x) / cross;
    return out_t >= 0.0 && out_t <= 1.0 && out_u >= 0.0 && out_u <= 1.0;
}

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_SEGMENT_HPP
