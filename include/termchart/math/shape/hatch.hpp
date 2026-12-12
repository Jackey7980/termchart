// math/shape/hatch.hpp —— 多边形阴影线（header-only）
//
// 做法：把环整体旋转 -angle，使阴影线变成水平线；在旋转坐标系里用扫描线内核
// 求每个间距的行为若干区间；再把端点旋转回来。这样不必为任意角度单独推导直线求交，
// 也保证与非零/奇偶填充规则共用同一份半开区间语义。
//
// 失败形态：spacing <= 0、环为空或无有效面积时返回空。
#ifndef TERMCHART_MATH_SHAPE_HATCH_HPP
#define TERMCHART_MATH_SHAPE_HATCH_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/geom/segment.hpp"
#include "termchart/math/shape/detail/scanline_core.hpp"
#include "termchart/math/shape/fill_rule.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

// 在环集合内生成等距平行线段。phase 是相对包围盒最小 y 的偏移（可为负）。
[[nodiscard]] inline std::vector<geom::Segment2> hatch_polygon(RingSet rings, double angle,
                                                               double spacing, double phase = 0.0,
                                                               FillRule rule = FillRule::nonzero) {
    std::vector<geom::Segment2> segments;
    if (!(spacing > 0.0)) return segments;

    const double c = std::cos(-angle);
    const double s = std::sin(-angle);
    const auto rotate_forward = [&](const Vec2& p) noexcept {
        return Vec2{p.x * c - p.y * s, p.x * s + p.y * c};
    };
    const auto rotate_back = [&](const Vec2& p) noexcept {
        return Vec2{p.x * c + p.y * s, -p.x * s + p.y * c};
    };

    std::vector<detail::ScanEdge> edges;
    double min_y = 0.0;
    double max_y = 0.0;
    bool valid = false;
    for (const Ring ring : rings) {
        if (ring.size() < 3) continue;
        std::vector<Vec2> rotated;
        rotated.reserve(ring.size());
        for (const Vec2& p : ring) rotated.push_back(rotate_forward(p));
        detail::append_ring_edges(rotated, true, edges);
        for (const Vec2& p : rotated) {
            if (!valid) {
                min_y = max_y = p.y;
                valid = true;
            } else {
                min_y = std::min(min_y, p.y);
                max_y = std::max(max_y, p.y);
            }
        }
    }
    if (!valid || edges.empty()) return segments;

    const bool nonzero = rule == FillRule::nonzero;
    std::vector<detail::Crossing> crossings;
    // 线族 y = min_y + phase + k*spacing；只从进入包围盒的第一根开始扫。
    const double start = min_y + phase;
    const double first = start + std::ceil((min_y - start) / spacing) * spacing;
    for (double y = first; y < max_y; y += spacing) {
        detail::collect_crossings(edges, y, crossings);
        detail::for_each_span(crossings, nonzero, [&](double x0, double x1) {
            segments.push_back(geom::Segment2{rotate_back(Vec2{x0, y}),
                                              rotate_back(Vec2{x1, y})});
        });
    }
    return segments;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_HATCH_HPP
