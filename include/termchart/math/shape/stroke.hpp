// math/shape/stroke.hpp —— 折线描边成可填充区域（header-only）
//
// 输出是一组简单环（每段一个矩形、每个拐点一个楔形/斜接四边形、端点一个端帽）。
// 环之间可以重叠，交给 fill_rule 的非零绕数一次性吸收——这比"拼一条不自交的
// 布尔轮廓"简单得多，也不会在尖角处产生自交轮廓常见的反向三角形。
//
// 失败形态：width <= 0、点数 < 2 返回空；零长段被跳过；dash <= 0 视为实线，
// dash > 0 且 gap <= 0 时按 gap = dash 处理（避免死循环）。
#ifndef TERMCHART_MATH_SHAPE_STROKE_HPP
#define TERMCHART_MATH_SHAPE_STROKE_HPP

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/shape/curve_measure.hpp"
#include "termchart/math/shape/polyline_offset.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;
using LineJoin = OffsetJoin;
using StrokeRings = std::vector<std::vector<Vec2>>;

enum class LineCap { butt, round, square };

struct StrokeStyle {
    double width = 1.0;
    LineJoin join = LineJoin::miter;
    LineCap cap = LineCap::butt;
    double miter_limit = 4.0;
    double dash = 0.0;
    double gap = 0.0;
    double dash_phase = 0.0;
};

namespace detail {

inline void push_ring(StrokeRings& out, std::vector<Vec2> ring) {
    if (ring.size() >= 3) out.push_back(std::move(ring));
}

inline void push_join_round(StrokeRings& out, const Vec2& vertex, double half_width,
                            const Vec2& n0, const Vec2& n1, int steps = 6) {
    const double a0 = std::atan2(n0.y, n0.x);
    double delta = std::atan2(n1.y, n1.x) - a0;
    constexpr double kPi = 3.14159265358979323846;
    while (delta > kPi) delta -= 2.0 * kPi;
    while (delta < -kPi) delta += 2.0 * kPi;
    std::vector<Vec2> ring;
    ring.reserve(static_cast<std::size_t>(steps) + 2);
    ring.push_back(vertex);
    for (int k = 0; k <= steps; ++k) {
        const double angle = a0 + delta * static_cast<double>(k) / static_cast<double>(steps);
        ring.push_back(Vec2{vertex.x + std::cos(angle) * half_width,
                            vertex.y + std::sin(angle) * half_width});
    }
    push_ring(out, std::move(ring));
}

inline void push_cap(StrokeRings& out, const Vec2& endpoint, double half_width,
                     const Vec2& unit_direction, const Vec2& outward, LineCap cap, int steps = 8) {
    constexpr double kPi = 3.14159265358979323846;
    const Vec2 normal{-unit_direction.y, unit_direction.x};
    if (cap == LineCap::butt) return;
    if (cap == LineCap::square) {
        std::vector<Vec2> ring;
        ring.push_back(endpoint + normal * half_width);
        ring.push_back(endpoint - normal * half_width);
        ring.push_back(endpoint - normal * half_width + outward * half_width);
        ring.push_back(endpoint + normal * half_width + outward * half_width);
        push_ring(out, std::move(ring));
        return;
    }
    const double a0 = std::atan2(normal.y, normal.x);
    const double mid = a0 + 0.5 * kPi;
    const bool counter_clockwise =
        std::cos(mid) * outward.x + std::sin(mid) * outward.y > 0.0;
    const double delta = counter_clockwise ? kPi : -kPi;
    std::vector<Vec2> ring;
    ring.reserve(static_cast<std::size_t>(steps) + 2);
    ring.push_back(endpoint);
    for (int k = 0; k <= steps; ++k) {
        const double angle = a0 + delta * static_cast<double>(k) / static_cast<double>(steps);
        ring.push_back(Vec2{endpoint.x + std::cos(angle) * half_width,
                            endpoint.y + std::sin(angle) * half_width});
    }
    push_ring(out, std::move(ring));
}

inline void stroke_open(StrokeRings& out, std::span<const Vec2> points, double half_width,
                        const StrokeStyle& style) {
    std::vector<Vec2> vertices;
    std::vector<Vec2> dirs;
    clean_polyline(points, vertices, dirs);
    if (vertices.size() < 2) return;

    for (std::size_t i = 0; i < dirs.size(); ++i) {
        const Vec2& a = vertices[i];
        const Vec2& b = vertices[i + 1];
        const Vec2 n{-dirs[i].y * half_width, dirs[i].x * half_width};
        std::vector<Vec2> quad{a + n, b + n, b - n, a - n};
        push_ring(out, std::move(quad));
    }

    for (std::size_t i = 1; i + 1 < vertices.size(); ++i) {
        const Vec2& d0 = dirs[i - 1];
        const Vec2& d1 = dirs[i];
        const double cross = d0.x * d1.y - d0.y * d1.x;
        if (std::abs(cross) < 1e-12) continue;
        const double side = cross > 0.0 ? -1.0 : 1.0;  // 外角所在侧
        const Vec2 n0{-d0.y * side, d0.x * side};
        const Vec2 n1{-d1.y * side, d1.x * side};
        const Vec2& vertex = vertices[i];
        if (style.join == LineJoin::round) {
            push_join_round(out, vertex, half_width, n0, n1);
            continue;
        }
        if (style.join == LineJoin::miter) {
            Vec2 bisector = n0 + n1;
            const double length = bisector.length();
            if (length > 1e-12) {
                bisector = bisector * (1.0 / length);
                const double cos_half = bisector.dot(n0);
                const double limit = style.miter_limit > 0.0 ? style.miter_limit : 0.0;
                const double miter_length = cos_half > 1e-12 ? half_width / cos_half : 1e300;
                if (miter_length <= half_width * limit) {
                    std::vector<Vec2> ring{vertex, vertex + n0 * half_width,
                                           vertex + bisector * miter_length,
                                           vertex + n1 * half_width};
                    push_ring(out, std::move(ring));
                    continue;
                }
            }
        }
        // bevel（或被 miter_limit 否决的 miter）
        std::vector<Vec2> ring{vertex, vertex + n0 * half_width, vertex + n1 * half_width};
        push_ring(out, std::move(ring));
    }

    push_cap(out, vertices.front(), half_width, dirs.front(), dirs.front() * -1.0, style.cap);
    push_cap(out, vertices.back(), half_width, dirs.back(), dirs.back(), style.cap);
}

// 从折线中按弧长取出 [s0, s1] 子折线（含两端插值点）。
inline std::vector<Vec2> sub_polyline(std::span<const Vec2> points,
                                      std::span<const double> cumulative, double s0, double s1) {
    std::vector<Vec2> out;
    if (!(s1 > s0) || points.size() < 2) return out;
    out.push_back(point_at_length(points, cumulative, s0));
    for (std::size_t i = 1; i + 1 < points.size(); ++i) {
        if (cumulative[i] > s0 && cumulative[i] < s1) out.push_back(points[i]);
    }
    out.push_back(point_at_length(points, cumulative, s1));
    return out;
}

}  // namespace detail

// 折线描边。返回的是"可交给非零绕数填充"的环集合。
[[nodiscard]] inline StrokeRings stroke_polyline(std::span<const Vec2> points,
                                                 const StrokeStyle& style) {
    StrokeRings out;
    if (!(style.width > 0.0) || points.size() < 2) return out;
    const double half_width = style.width * 0.5;

    if (style.dash <= 0.0) {
        detail::stroke_open(out, points, half_width, style);
        return out;
    }

    const double dash = style.dash;
    const double gap = style.gap > 0.0 ? style.gap : style.dash;
    const double pattern = dash + gap;
    double phase = std::fmod(style.dash_phase, pattern);
    if (phase < 0.0) phase += pattern;
    bool on = phase < dash;
    double remaining = on ? dash - phase : pattern - phase;

    const std::vector<double> cumulative = cumulative_lengths(points);
    const double total = cumulative.back();
    double cursor = 0.0;
    while (cursor < total) {
        const double next = cursor + remaining < total ? cursor + remaining : total;
        if (on) {
            std::vector<Vec2> piece = detail::sub_polyline(points, cumulative, cursor, next);
            if (piece.size() >= 2) detail::stroke_open(out, piece, half_width, style);
        }
        cursor = next;
        on = !on;
        remaining = on ? dash : gap;
    }
    return out;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_STROKE_HPP
