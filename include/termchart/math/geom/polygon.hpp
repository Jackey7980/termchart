// polygon —— math/geom/polygon.hpp —— 多边形面积/重心/点包含（header-only）
// math/geom/polygon.hpp —— 多边形面积/重心/点包含（header-only）
#ifndef TERMCHART_MATH_GEOM_POLYGON_HPP
#define TERMCHART_MATH_GEOM_POLYGON_HPP

#include <cmath>
#include <cstddef>
#include <span>

#include "termchart/math/geom/aabb.hpp"

namespace termchart::math::geom {

// 带符号面积（逆序为正）；顶点少于 3 返回 0。
[[nodiscard]] inline double signed_area(std::span<const Point2> points) noexcept {
    if (points.size() < 3) return 0.0;
    double sum = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const Point2& a = points[i];
        const Point2& b = points[(i + 1) % points.size()];
        sum += a.x * b.y - b.x * a.y;
    }
    return 0.5 * sum;
}

[[nodiscard]] inline double polygon_area(std::span<const Point2> points) noexcept {
    return std::abs(signed_area(points));
}

[[nodiscard]] inline Point2 centroid(std::span<const Point2> points) noexcept {
    const double area2 = signed_area(points) * 2.0;
    if (area2 == 0.0) {
        Point2 sum{};
        for (const Point2& p : points) sum += p;
        return points.empty() ? Point2{} : sum * (1.0 / static_cast<double>(points.size()));
    }
    double cx = 0.0, cy = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const Point2& a = points[i];
        const Point2& b = points[(i + 1) % points.size()];
        const double cross = a.x * b.y - b.x * a.y;
        cx += (a.x + b.x) * cross;
        cy += (a.y + b.y) * cross;
    }
    return {cx / (3.0 * area2), cy / (3.0 * area2)};
}

// 射线法；边上的点结果未定义（浮点边界），调用方自行容差。
[[nodiscard]] inline bool point_in_polygon(std::span<const Point2> points,
                                           const Point2& p) noexcept {
    bool inside = false;
    for (std::size_t i = 0, j = points.size() - 1; i < points.size(); j = i++) {
        const Point2& a = points[i];
        const Point2& b = points[j];
        if (((a.y > p.y) != (b.y > p.y)) &&
            (p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x)) {
            inside = !inside;
        }
    }
    return inside;
}

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_POLYGON_HPP
