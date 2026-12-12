// math/shape/convex2d.hpp —— 凸包 / 最小面积矩形 / 最小外接圆（header-only）
//
// 凸包用 Andrew 单调链（先按 (x,y) 字典序排序，天然去重并给出 CCW）。
// 最小面积矩形用旋转卡壳的朴素版：对凸包每条边旋转到水平，取包围盒面积最小者
// （凸包点数通常在几十以内，O(n²) 完全够用，且结果逐位可复现）。
// 最小外接圆用固定种子 xorshift 洗牌后的增量算法（Welzl 的迭代形式）。
//
// 失败形态：点数 < 3 时凸包退化为 1/2 点；最小矩形/外接圆 ok=false 且面积/半径为 0。
#ifndef TERMCHART_MATH_SHAPE_CONVEX2D_HPP
#define TERMCHART_MATH_SHAPE_CONVEX2D_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

struct Obb2 {
    Vec2 center{};
    Vec2 axis_x{1.0, 0.0};
    Vec2 axis_y{0.0, 1.0};
    double half_width = 0.0;
    double half_height = 0.0;
    bool ok = false;

    [[nodiscard]] double area() const noexcept { return 4.0 * half_width * half_height; }
};

struct Circle2 {
    Vec2 center{};
    double radius = 0.0;
    bool ok = false;
};

// Andrew 单调链，逆时针，无重复顶点（共线点被剔除）。
[[nodiscard]] inline std::vector<Vec2> convex_hull_2d(std::span<const Vec2> points) {
    std::vector<Vec2> sorted(points.begin(), points.end());
    std::sort(sorted.begin(), sorted.end(), [](const Vec2& l, const Vec2& r) {
        return l.x < r.x || (l.x == r.x && l.y < r.y);
    });
    sorted.erase(std::unique(sorted.begin(), sorted.end(),
                             [](const Vec2& l, const Vec2& r) {
                                 return l.x == r.x && l.y == r.y;
                             }),
                 sorted.end());
    if (sorted.size() <= 2) return sorted;

    const auto cross = [](const Vec2& o, const Vec2& a, const Vec2& b) noexcept {
        return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
    };
    std::vector<Vec2> hull(sorted.size() * 2);
    std::size_t k = 0;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        while (k >= 2 && cross(hull[k - 2], hull[k - 1], sorted[i]) <= 0.0) --k;
        hull[k++] = sorted[i];
    }
    const std::size_t lower = k + 1;
    for (std::size_t i = sorted.size() - 1; i-- > 0;) {
        while (k >= lower && cross(hull[k - 2], hull[k - 1], sorted[i]) <= 0.0) --k;
        hull[k++] = sorted[i];
    }
    hull.resize(k - 1);  // 末点与首点重合
    return hull;
}

// 最小面积外接矩形（凸包上旋转卡壳）。hull 须是 CCW 凸包，会自行再求一次以容错。
[[nodiscard]] inline Obb2 min_area_rect(std::span<const Vec2> points) {
    Obb2 best;
    std::vector<Vec2> hull = convex_hull_2d(points);
    if (hull.size() < 3) {
        if (hull.size() == 2) {
            best.center = (hull[0] + hull[1]) * 0.5;
            const Vec2 delta = hull[1] - hull[0];
            const double length = delta.length();
            best.axis_x = length > 0.0 ? delta * (1.0 / length) : Vec2{1.0, 0.0};
            best.axis_y = Vec2{-best.axis_x.y, best.axis_x.x};
            best.half_width = length * 0.5;
            best.half_height = 0.0;
            best.ok = true;
        }
        return best;
    }

    double best_area = 1e300;
    for (std::size_t i = 0; i < hull.size(); ++i) {
        const Vec2& a = hull[i];
        const Vec2& b = hull[(i + 1) % hull.size()];
        const Vec2 edge = b - a;
        const double length = edge.length();
        if (!(length > 0.0)) continue;
        const Vec2 axis_x = edge * (1.0 / length);
        const Vec2 axis_y{-axis_x.y, axis_x.x};
        double min_u = 1e300;
        double max_u = -1e300;
        double min_v = 1e300;
        double max_v = -1e300;
        for (const Vec2& p : hull) {
            const double u = p.x * axis_x.x + p.y * axis_x.y;
            const double v = p.x * axis_y.x + p.y * axis_y.y;
            min_u = std::min(min_u, u);
            max_u = std::max(max_u, u);
            min_v = std::min(min_v, v);
            max_v = std::max(max_v, v);
        }
        const double area = (max_u - min_u) * (max_v - min_v);
        if (area < best_area) {
            best_area = area;
            const double mid_u = (min_u + max_u) * 0.5;
            const double mid_v = (min_v + max_v) * 0.5;
            best.center = Vec2{axis_x.x * mid_u + axis_y.x * mid_v,
                               axis_x.y * mid_u + axis_y.y * mid_v};
            best.axis_x = axis_x;
            best.axis_y = axis_y;
            best.half_width = (max_u - min_u) * 0.5;
            best.half_height = (max_v - min_v) * 0.5;
            best.ok = true;
        }
    }
    return best;
}

namespace detail {

[[nodiscard]] inline bool circle_contains(const Circle2& circle, const Vec2& p) noexcept {
    const Vec2 delta = p - circle.center;
    return delta.dot(delta) <= circle.radius * circle.radius * (1.0 + 1e-12) + 1e-18;
}

[[nodiscard]] inline Circle2 circle_from_two(const Vec2& a, const Vec2& b) noexcept {
    Circle2 circle;
    circle.center = (a + b) * 0.5;
    circle.radius = (b - a).length() * 0.5;
    circle.ok = true;
    return circle;
}

[[nodiscard]] inline Circle2 circle_from_three(const Vec2& a, const Vec2& b, const Vec2& c) {
    const double d = 2.0 * (a.x * (b.y - c.y) + b.x * (c.y - a.y) + c.x * (a.y - b.y));
    if (std::abs(d) < 1e-18) {
        // 共线：取相距最远两点。
        Circle2 best = circle_from_two(a, b);
        const Circle2 other = circle_from_two(a, c);
        if (other.radius > best.radius) best = other;
        const Circle2 third = circle_from_two(b, c);
        if (third.radius > best.radius) best = third;
        return best;
    }
    const double a2 = a.dot(a);
    const double b2 = b.dot(b);
    const double c2 = c.dot(c);
    Circle2 circle;
    circle.center.x = (a2 * (b.y - c.y) + b2 * (c.y - a.y) + c2 * (a.y - b.y)) / d;
    circle.center.y = (a2 * (c.x - b.x) + b2 * (a.x - c.x) + c2 * (b.x - a.x)) / d;
    circle.radius = (circle.center - a).length();
    circle.ok = true;
    return circle;
}

}  // namespace detail

// 最小外接圆（固定洗牌，结果确定）。
[[nodiscard]] inline Circle2 min_enclosing_circle(std::span<const Vec2> points) {
    Circle2 best;
    if (points.empty()) return best;
    std::vector<Vec2> work(points.begin(), points.end());
    if (work.size() == 1) {
        best.center = work[0];
        best.radius = 0.0;
        best.ok = true;
        return best;
    }

    std::uint32_t state = 0x9E3779B9u;
    const auto next_random = [&state]() noexcept {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    };
    for (std::size_t i = work.size(); i > 1; --i) {
        const std::size_t j = static_cast<std::size_t>(next_random()) % i;
        std::swap(work[i - 1], work[j]);
    }

    best.center = work[0];
    best.radius = 0.0;
    best.ok = true;
    for (std::size_t i = 1; i < work.size(); ++i) {
        if (detail::circle_contains(best, work[i])) continue;
        best = Circle2{work[i], 0.0, true};
        for (std::size_t j = 0; j < i; ++j) {
            if (detail::circle_contains(best, work[j])) continue;
            best = detail::circle_from_two(work[i], work[j]);
            for (std::size_t k = 0; k < j; ++k) {
                if (detail::circle_contains(best, work[k])) continue;
                best = detail::circle_from_three(work[i], work[j], work[k]);
            }
        }
    }
    return best;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_CONVEX2D_HPP
