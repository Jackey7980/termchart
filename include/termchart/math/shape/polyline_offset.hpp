// math/shape/polyline_offset.hpp —— 折线等距偏移（header-only）
//
// 顶点偏移取两侧法向的角平分方向，长度按 1/cos(θ/2) 放大（即斜接）。
// 斜接过长（尖角）时按 miter_limit 退化为斜切：在同一点先后放入两条边的偏移点，
// 形成一个小缺口——这是刻意的"宁可缺口，不要长刺"。
//
// 失败形态：distance 为 0、点数 < 2、零长段全部被跳过；输出点数可能与输入不同
// （180° 折返处会插入两点）。不做偏移曲线的自交消解：自交是几何事实，
// 需要的话应由 fill_rule 的非零绕数在填充阶段吸收。
#ifndef TERMCHART_MATH_SHAPE_POLYLINE_OFFSET_HPP
#define TERMCHART_MATH_SHAPE_POLYLINE_OFFSET_HPP

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

enum class OffsetJoin { miter, bevel, round };

namespace detail {

[[nodiscard]] inline Vec2 left_normal(const Vec2& direction) noexcept {
    return Vec2{-direction.y, direction.x};
}

// 去掉零长段，返回单位方向序列与去重后的顶点。
inline void clean_polyline(std::span<const Vec2> points, std::vector<Vec2>& cleaned,
                           std::vector<Vec2>& directions) {
    cleaned.clear();
    directions.clear();
    for (const Vec2& p : points) {
        if (cleaned.empty() || (p - cleaned.back()).dot(p - cleaned.back()) > 0.0) {
            cleaned.push_back(p);
        }
    }
    for (std::size_t i = 1; i < cleaned.size(); ++i) {
        directions.push_back((cleaned[i] - cleaned[i - 1]).normalized());
    }
}

}  // namespace detail

// 把折线沿左法向偏移 distance（负值为右法向）。closed 时首尾按环处理。
[[nodiscard]] inline std::vector<Vec2> offset_polyline(std::span<const Vec2> points,
                                                       double distance,
                                                       OffsetJoin join = OffsetJoin::miter,
                                                       double miter_limit = 4.0,
                                                       bool closed = false) {
    std::vector<Vec2> vertices;
    std::vector<Vec2> dirs;
    detail::clean_polyline(points, vertices, dirs);
    if (vertices.size() < 2 || distance == 0.0) return vertices;

    const double limit = miter_limit > 0.0 ? miter_limit : 0.0;
    const double abs_distance = std::abs(distance);
    std::vector<Vec2> out;
    out.reserve(vertices.size() * 2);

    const auto emit_vertex = [&](const Vec2& position, const Vec2& d_prev, const Vec2& d_next) {
        const Vec2 n0 = detail::left_normal(d_prev);
        const Vec2 n1 = detail::left_normal(d_next);
        Vec2 bisector = n0 + n1;
        const double bisector_length = bisector.length();
        if (bisector_length < 1e-12) {
            // 180° 折返：斜接不存在，退化为两条偏移边的端点。
            out.push_back(position + n0 * distance);
            out.push_back(position + n1 * distance);
            return;
        }
        bisector = bisector * (1.0 / bisector_length);
        const double cos_half = bisector.dot(n0);
        const double miter_length =
            cos_half > 1e-12 ? abs_distance / cos_half : abs_distance * (limit + 1.0);
        if (join == OffsetJoin::miter && miter_length <= abs_distance * limit) {
            out.push_back(position + bisector * (miter_length * (distance < 0.0 ? -1.0 : 1.0)));
            return;
        }
        if (join == OffsetJoin::round) {
            const double a0 = std::atan2(n0.y, n0.x);
            double delta = std::atan2(n1.y, n1.x) - a0;
            while (delta > 3.14159265358979323846) delta -= 2.0 * 3.14159265358979323846;
            while (delta < -3.14159265358979323846) delta += 2.0 * 3.14159265358979323846;
            const int steps = 6;
            for (int k = 0; k <= steps; ++k) {
                const double angle = a0 + delta * static_cast<double>(k) / static_cast<double>(steps);
                out.push_back(Vec2{position.x + std::cos(angle) * distance,
                                   position.y + std::sin(angle) * distance});
            }
            return;
        }
        // bevel（或被 miter_limit 否决的 miter）
        out.push_back(position + n0 * distance);
        out.push_back(position + n1 * distance);
    };

    if (closed) {
        const std::size_t n = vertices.size();
        for (std::size_t i = 0; i < n; ++i) {
            emit_vertex(vertices[i], dirs[(i + n - 1) % n], dirs[i % n]);
        }
    } else {
        out.push_back(vertices.front() + detail::left_normal(dirs.front()) * distance);
        for (std::size_t i = 0; i + 1 < vertices.size(); ++i) {
            if (i + 1 == vertices.size() - 1) break;
            emit_vertex(vertices[i + 1], dirs[i], dirs[i + 1]);
        }
        out.push_back(vertices.back() + detail::left_normal(dirs.back()) * distance);
    }
    return out;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_POLYLINE_OFFSET_HPP
