// math/shape/curve_measure.hpp —— 折线的弧长参数化（header-only）
//
// 折线本身没有解析弧长，因此这里的一切都以"累计弦长表"为准：
// 先 build 一份 cumulative（与顶点一一对应），之后按弧长取点/取切线/等距重采样
// 都只做一次二分查找。调用方持有顶点与累计表，本头不保存任何视图（避免悬垂）。
//
// 失败形态：空折线返回原点、长度 0、切线 (0,0)；弧长超出两端时夹到端点。
#ifndef TERMCHART_MATH_SHAPE_CURVE_MEASURE_HPP
#define TERMCHART_MATH_SHAPE_CURVE_MEASURE_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

// 累计弧长表：cumulative[i] = 从首点到第 i 个顶点的距离，cumulative[0] == 0。
[[nodiscard]] inline std::vector<double> cumulative_lengths(std::span<const Vec2> points) {
    std::vector<double> cumulative(points.size(), 0.0);
    for (std::size_t i = 1; i < points.size(); ++i) {
        cumulative[i] = cumulative[i - 1] + (points[i] - points[i - 1]).length();
    }
    return cumulative;
}

[[nodiscard]] inline double polyline_length(std::span<const Vec2> points) {
    if (points.size() < 2) return 0.0;
    double total = 0.0;
    for (std::size_t i = 1; i < points.size(); ++i) {
        total += (points[i] - points[i - 1]).length();
    }
    return total;
}

// 按弧长取点。cumulative 必须由 cumulative_lengths 生成且长度与 points 一致。
[[nodiscard]] inline Vec2 point_at_length(std::span<const Vec2> points,
                                          std::span<const double> cumulative, double s) noexcept {
    if (points.empty()) return Vec2{};
    if (points.size() == 1 || cumulative.size() != points.size()) return points.front();
    const double total = cumulative.back();
    if (!(s > 0.0)) return points.front();
    if (s >= total) return points.back();
    // 二分定位所在段：cumulative[i] <= s < cumulative[i+1]
    std::size_t lo = 0;
    std::size_t hi = points.size() - 1;
    while (hi - lo > 1) {
        const std::size_t mid = (lo + hi) / 2;
        if (cumulative[mid] <= s) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    const double seg = cumulative[lo + 1] - cumulative[lo];
    const double t = seg > 0.0 ? (s - cumulative[lo]) / seg : 0.0;
    return points[lo] + (points[lo + 1] - points[lo]) * t;
}

// 按弧长取单位切线；端点处取相邻段方向，零长段退化为 (0,0)。
[[nodiscard]] inline Vec2 tangent_at_length(std::span<const Vec2> points,
                                            std::span<const double> cumulative,
                                            double s) noexcept {
    if (points.size() < 2 || cumulative.size() != points.size()) return Vec2{};
    const double total = cumulative.back();
    const double clamped = s < 0.0 ? 0.0 : (s > total ? total : s);
    std::size_t seg = 0;
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        if (clamped <= cumulative[i + 1] || i + 2 == points.size()) {
            seg = i;
            break;
        }
    }
    // 目标段可能零长：先看本段，再向后、向前找第一根非零段。
    const Vec2 own = points[seg + 1] - points[seg];
    if (own.dot(own) > 0.0) return own.normalized();
    for (std::size_t i = seg + 1; i + 1 < points.size(); ++i) {
        const Vec2 d = points[i + 1] - points[i];
        if (d.dot(d) > 0.0) return d.normalized();
    }
    for (std::size_t i = seg + 1; i > 0; --i) {
        const Vec2 d = points[i] - points[i - 1];
        if (d.dot(d) > 0.0) return d.normalized();
    }
    return Vec2{};
}

// 等距重采样：在总弧长上均匀取 count 个点（含首尾）。count < 2 返回单点。
[[nodiscard]] inline std::vector<Vec2> resample_equal_arc(std::span<const Vec2> points,
                                                          std::size_t count) {
    if (count == 0) return {};
    const std::vector<double> cumulative = cumulative_lengths(points);
    if (points.empty()) return std::vector<Vec2>(count, Vec2{});
    if (count == 1) return {points.front()};
    const double total = cumulative.back();
    std::vector<Vec2> out;
    out.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double s = total * static_cast<double>(i) / static_cast<double>(count - 1);
        out.push_back(point_at_length(points, cumulative, s));
    }
    return out;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_CURVE_MEASURE_HPP
