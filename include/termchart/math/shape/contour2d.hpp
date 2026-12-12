// math/shape/contour2d.hpp —— 标量场等值线（marching squares，header-only）
//
// 输入是行主序 w×h 标量场（values[y*w+x]），输出若干条折线。格子编号约定：
// v0=(x,y) 左下、v1=(x+1,y) 右下、v2=(x+1,y+1) 右上、v3=(x,y+1) 左上；
// 边 0=下、1=右、2=上、3=左。鞍点（case 5/10）用四角均值与 level 比较决定连接方式，
// 同一输入永远得到同一连接方式。
//
// 失败形态：w<2 或 h<2 或 values 尺寸不足返回空；level 恰好等于某角值时按 >= 处理。
#ifndef TERMCHART_MATH_SHAPE_CONTOUR2D_HPP
#define TERMCHART_MATH_SHAPE_CONTOUR2D_HPP

#include <cmath>
#include <cstddef>
#include <map>
#include <span>
#include <utility>
#include <vector>

#include "termchart/math/shape/polyline_simplify.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

struct ContourLine {
    std::vector<Vec2> points;
    bool closed = false;
};

namespace detail {

using ContourKey = std::pair<long long, long long>;

[[nodiscard]] inline ContourKey contour_key(const Vec2& p) noexcept {
    constexpr double kScale = 1e7;
    return {static_cast<long long>(std::llround(p.x * kScale)),
            static_cast<long long>(std::llround(p.y * kScale))};
}

[[nodiscard]] inline Vec2 contour_interpolate(const Vec2& a, const Vec2& b, double va, double vb,
                                              double level) noexcept {
    const double denom = vb - va;
    const double t = std::abs(denom) > 1e-300 ? (level - va) / denom : 0.5;
    return a + (b - a) * t;
}

// 一条边上的交点：edge 0=下(0-1) 1=右(1-2) 2=上(2-3) 3=左(3-0)
[[nodiscard]] inline Vec2 contour_edge_point(int edge, const Vec2 corners[4],
                                             const double values[4], double level) noexcept {
    switch (edge) {
        case 0:
            return contour_interpolate(corners[0], corners[1], values[0], values[1], level);
        case 1:
            return contour_interpolate(corners[1], corners[2], values[1], values[2], level);
        case 2:
            return contour_interpolate(corners[2], corners[3], values[2], values[3], level);
        default:
            return contour_interpolate(corners[3], corners[0], values[3], values[0], level);
    }
}

struct ContourSegment {
    Vec2 a{};
    Vec2 b{};
};

}  // namespace detail

// 等值线段（未连接），主要给需要自己按拓扑重连的调用方。
[[nodiscard]] inline std::vector<detail::ContourSegment> marching_squares_segments(
    std::span<const double> values, int w, int h, double level) {
    std::vector<detail::ContourSegment> segments;
    if (w < 2 || h < 2 || values.size() < static_cast<std::size_t>(w) * static_cast<std::size_t>(h)) {
        return segments;
    }

    // 每种 case 的边对（-1 表示无）。
    static constexpr int kTable[16][4] = {
        {-1, -1, -1, -1}, {3, 0, -1, -1}, {0, 1, -1, -1}, {3, 1, -1, -1},
        {1, 2, -1, -1},   {3, 0, 1, 2},   {0, 2, -1, -1}, {3, 2, -1, -1},
        {2, 3, -1, -1},   {0, 2, -1, -1}, {0, 1, 2, 3},   {1, 2, -1, -1},
        {1, 3, -1, -1},   {0, 1, -1, -1}, {0, 3, -1, -1}, {-1, -1, -1, -1},
    };

    for (int y = 0; y + 1 < h; ++y) {
        for (int x = 0; x + 1 < w; ++x) {
            const std::size_t base = static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                                     static_cast<std::size_t>(x);
            const double v[4] = {values[base], values[base + 1],
                                 values[base + static_cast<std::size_t>(w) + 1],
                                 values[base + static_cast<std::size_t>(w)]};
            const Vec2 corners[4] = {Vec2{static_cast<double>(x), static_cast<double>(y)},
                                     Vec2{static_cast<double>(x + 1), static_cast<double>(y)},
                                     Vec2{static_cast<double>(x + 1), static_cast<double>(y + 1)},
                                     Vec2{static_cast<double>(x), static_cast<double>(y + 1)}};
            int code = 0;
            if (v[0] >= level) code |= 1;
            if (v[1] >= level) code |= 2;
            if (v[2] >= level) code |= 4;
            if (v[3] >= level) code |= 8;
            if (code == 0 || code == 15) continue;

            int pairs[4] = {kTable[code][0], kTable[code][1], kTable[code][2], kTable[code][3]};
            if (code == 5 || code == 10) {
                // 鞍点：均值在 level 之上时把"内部"视为连通，选择另一组边对。
                const double average = (v[0] + v[1] + v[2] + v[3]) * 0.25;
                if (average >= level) {
                    if (code == 5) {
                        pairs[0] = 3;
                        pairs[1] = 2;
                        pairs[2] = 0;
                        pairs[3] = 1;
                    } else {
                        pairs[0] = 3;
                        pairs[1] = 0;
                        pairs[2] = 1;
                        pairs[3] = 2;
                    }
                }
            }
            for (int pair = 0; pair < 4; pair += 2) {
                if (pairs[pair] < 0) continue;
                detail::ContourSegment segment;
                segment.a = detail::contour_edge_point(pairs[pair], corners, v, level);
                segment.b = detail::contour_edge_point(pairs[pair + 1], corners, v, level);
                if ((segment.b - segment.a).dot(segment.b - segment.a) > 0.0) {
                    segments.push_back(segment);
                }
            }
        }
    }
    return segments;
}

// 等值线（把线段按共享端点串成折线）。closed 表示首尾闭合（环）。
[[nodiscard]] inline std::vector<ContourLine> marching_squares(std::span<const double> values,
                                                               int w, int h, double level) {
    std::vector<detail::ContourSegment> segments = marching_squares_segments(values, w, h, level);
    std::vector<ContourLine> lines;
    if (segments.empty()) return lines;

    using detail::contour_key;
    std::map<detail::ContourKey, std::vector<std::size_t>> adjacency;
    for (std::size_t i = 0; i < segments.size(); ++i) {
        adjacency[contour_key(segments[i].a)].push_back(i);
        adjacency[contour_key(segments[i].b)].push_back(i);
    }

    std::vector<char> used(segments.size(), 0);
    const auto neighbour = [&](const Vec2& point, std::size_t& index, Vec2& other) -> bool {
        const auto it = adjacency.find(contour_key(point));
        if (it == adjacency.end()) return false;
        for (const std::size_t candidate : it->second) {
            if (used[candidate]) continue;
            used[candidate] = 1;
            index = candidate;
            const detail::ContourSegment& segment = segments[candidate];
            other = contour_key(segment.a) == contour_key(point) ? segment.b : segment.a;
            return true;
        }
        return false;
    };

    for (std::size_t seed = 0; seed < segments.size(); ++seed) {
        if (used[seed]) continue;
        used[seed] = 1;
        std::vector<Vec2> chain{segments[seed].a, segments[seed].b};

        std::size_t index = 0;
        Vec2 next{};
        while (neighbour(chain.back(), index, next)) chain.push_back(next);

        std::vector<Vec2> head;
        while (neighbour(chain.front(), index, next)) head.push_back(next);

        ContourLine line;
        line.points.reserve(head.size() + chain.size());
        for (auto it = head.rbegin(); it != head.rend(); ++it) line.points.push_back(*it);
        line.points.insert(line.points.end(), chain.begin(), chain.end());
        if (line.points.size() > 2 &&
            contour_key(line.points.front()) == contour_key(line.points.back())) {
            line.points.pop_back();
            line.closed = true;
        }
        if (line.points.size() >= 2) lines.push_back(std::move(line));
    }
    return lines;
}

// 对每条等值线做 Douglas-Peucker 简化；闭合线的首尾视为同一点。
[[nodiscard]] inline std::vector<ContourLine> simplify_contours(const std::vector<ContourLine>& lines,
                                                                double tolerance) {
    std::vector<ContourLine> out;
    out.reserve(lines.size());
    for (const ContourLine& line : lines) {
        ContourLine simplified;
        simplified.closed = line.closed;
        if (line.closed && line.points.size() > 2) {
            std::vector<Vec2> ring = line.points;
            ring.push_back(line.points.front());
            ring = simplify_douglas_peucker(ring, tolerance);
            if (ring.size() > 1) ring.pop_back();
            simplified.points = std::move(ring);
        } else {
            simplified.points = simplify_douglas_peucker(line.points, tolerance);
        }
        if (simplified.points.size() >= 2) out.push_back(std::move(simplified));
    }
    return out;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_CONTOUR2D_HPP
