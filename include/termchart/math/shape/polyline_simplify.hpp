// math/shape/polyline_simplify.hpp —— 折线简化（header-only）
//
// 两个默认实现并存不是重复：Douglas-Peucker 保"到弦的最大偏差"，适合阈值语义
// （"误差不超过 0.5 像素"）；Visvalingam 保"有效面积"，适合视觉重要性排序
// （先删最不起眼的拐点）。两者都保端点，都不改变首尾。
//
// 失败形态：点数 < 2 原样返回；容差为负按 0 处理（等价于"只删严格共线点"）。
// 全部输入只读，输出为新建 vector。
#ifndef TERMCHART_MATH_SHAPE_POLYLINE_SIMPLIFY_HPP
#define TERMCHART_MATH_SHAPE_POLYLINE_SIMPLIFY_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

namespace detail {

[[nodiscard]] inline double point_segment_distance(const Vec2& p, const Vec2& a,
                                                   const Vec2& b) noexcept {
    const Vec2 ab = b - a;
    const double denom = ab.dot(ab);
    if (denom == 0.0) return (p - a).length();
    double t = (p - a).dot(ab) / denom;
    t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    return (p - (a + ab * t)).length();
}

// 三角形有效面积（Visvalingam 的权重）。
[[nodiscard]] inline double triangle_area(const Vec2& a, const Vec2& b,
                                          const Vec2& c) noexcept {
    return 0.5 * std::abs((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y));
}

}  // namespace detail

// Douglas-Peucker：显式栈，深度只受点数限制（不递归，避免十万点折线爆栈）。
[[nodiscard]] inline std::vector<Vec2> simplify_douglas_peucker(std::span<const Vec2> points,
                                                               double tolerance) {
    const std::size_t n = points.size();
    if (n <= 2) return std::vector<Vec2>(points.begin(), points.end());

    const double tol = tolerance > 0.0 ? tolerance : 0.0;
    std::vector<char> keep(n, 0);
    keep.front() = 1;
    keep.back() = 1;

    struct Range {
        std::size_t first;
        std::size_t last;
    };
    std::vector<Range> stack;
    stack.push_back({0, n - 1});
    while (!stack.empty()) {
        const Range range = stack.back();
        stack.pop_back();
        if (range.last <= range.first + 1) continue;
        double max_dist = -1.0;
        std::size_t max_index = range.first;
        for (std::size_t i = range.first + 1; i < range.last; ++i) {
            const double d = detail::point_segment_distance(points[i], points[range.first],
                                                            points[range.last]);
            if (d > max_dist) {
                max_dist = d;
                max_index = i;
            }
        }
        if (max_dist > tol) {
            keep[max_index] = 1;
            stack.push_back({range.first, max_index});
            stack.push_back({max_index, range.last});
        }
    }

    std::vector<Vec2> out;
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        if (keep[i]) out.push_back(points[i]);
    }
    return out;
}

// Visvalingam-Whyatt：反复删掉有效面积最小的内部点，直到最小面积 >= min_area。
// 面积按"当前邻居"现算（不做堆缓存），O(n²)；地图/图表折线点数在千级以内足够。
// 平局取下标最小者，保证同一输入逐位可复现。
[[nodiscard]] inline std::vector<Vec2> simplify_visvalingam(std::span<const Vec2> points,
                                                           double min_area) {
    const std::size_t n = points.size();
    if (n <= 2) return std::vector<Vec2>(points.begin(), points.end());

    std::vector<Vec2> work(points.begin(), points.end());
    const double threshold = min_area > 0.0 ? min_area : 0.0;
    while (work.size() > 2) {
        double best_area = threshold;
        std::size_t best_index = 0;
        bool found = false;
        for (std::size_t i = 1; i + 1 < work.size(); ++i) {
            const double area = detail::triangle_area(work[i - 1], work[i], work[i + 1]);
            if (area < best_area) {
                best_area = area;
                best_index = i;
                found = true;
            }
        }
        if (!found) break;
        work.erase(work.begin() + static_cast<std::ptrdiff_t>(best_index));
    }
    return work;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_POLYLINE_SIMPLIFY_HPP
