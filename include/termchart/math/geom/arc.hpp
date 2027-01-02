// arc —— math/geom/arc.hpp —— 圆弧/扇形/弓形（header-only）
// math/geom/arc.hpp —— 圆弧/扇形/弓形（header-only）
#ifndef TERMCHART_MATH_GEOM_ARC_HPP
#define TERMCHART_MATH_GEOM_ARC_HPP

#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/math/geom/circle.hpp"
#include "termchart/math/geom/ellipse.hpp"

namespace termchart::math::geom {

struct Arc {
    Circle circle{};
    double start = 0.0;  // 弧度
    double sweep = 0.0;  // 弧度，可负

    [[nodiscard]] double length() const noexcept {
        return circle.radius * std::abs(sweep);
    }
    [[nodiscard]] double sector_area() const noexcept {
        return 0.5 * circle.radius * circle.radius * std::abs(sweep);
    }
    [[nodiscard]] double segment_area() const noexcept {
        return 0.5 * circle.radius * circle.radius *
               (std::abs(sweep) - std::sin(std::abs(sweep)));
    }
    [[nodiscard]] std::vector<Point2> sample(std::size_t segments) const noexcept {
        std::vector<Point2> out;
        if (segments == 0) return out;
        out.reserve(segments + 1);
        for (std::size_t i = 0; i <= segments; ++i) {
            const double t = start + sweep * static_cast<double>(i) / static_cast<double>(segments);
            out.push_back({circle.center.x + circle.radius * std::cos(t),
                           circle.center.y + circle.radius * std::sin(t)});
        }
        return out;
    }
};

// 椭圆弧采样（与 Arc 分开：椭圆没有统一半径）。
[[nodiscard]] inline std::vector<Point2> sample_ellipse_arc(
    const Ellipse& ellipse, double start, double sweep, std::size_t segments) noexcept {
    std::vector<Point2> out;
    if (segments == 0 || !ellipse.valid()) return out;
    out.reserve(segments + 1);
    for (std::size_t i = 0; i <= segments; ++i) {
        out.push_back(ellipse.at(start + sweep * static_cast<double>(i) / static_cast<double>(segments)));
    }
    return out;
}

}  // namespace termchart::math::geom

#endif  // TERMCHART_MATH_GEOM_ARC_HPP
