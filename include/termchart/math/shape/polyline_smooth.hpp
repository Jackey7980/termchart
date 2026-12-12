// math/shape/polyline_smooth.hpp —— 折线平滑（header-only）
//
// Chaikin 切角：每段取 1/4、3/4 两点，点数翻倍但曲线被"切角"；
// Catmull-Rom 重采样：曲线穿过所有原始点（插值型），适合先平滑再等距取点。
//
// 失败形态：点数 < 2 原样返回；iterations <= 0 原样返回；closed 环不重复首点。
#ifndef TERMCHART_MATH_SHAPE_POLYLINE_SMOOTH_HPP
#define TERMCHART_MATH_SHAPE_POLYLINE_SMOOTH_HPP

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

// Chaikin 切角。closed=true 时输入视为环（首尾自动相连），输出也是环。
[[nodiscard]] inline std::vector<Vec2> chaikin(std::span<const Vec2> points, int iterations,
                                               bool closed = false) {
    std::vector<Vec2> current(points.begin(), points.end());
    if (current.size() < 2) return current;
    const int rounds = iterations > 0 ? iterations : 0;
    for (int step = 0; step < rounds; ++step) {
        if (current.size() < 2) break;
        const std::size_t n = current.size();
        std::vector<Vec2> next;
        next.reserve(n * 2);
        const std::size_t segments = closed ? n : n - 1;
        if (!closed) next.push_back(current.front());
        for (std::size_t i = 0; i < segments; ++i) {
            const Vec2& a = current[i];
            const Vec2& b = current[(i + 1) % n];
            next.push_back(a * 0.75 + b * 0.25);
            next.push_back(a * 0.25 + b * 0.75);
        }
        if (!closed) next.push_back(current.back());
        current.swap(next);
    }
    return current;
}

// Chaikin 直到"控制点相对原折线的最大偏移 <= tolerance"。
// 用原折线的点到新折线的最近距离近似偏差；迭代次数上限兜底。
[[nodiscard]] inline std::vector<Vec2> chaikin_until(std::span<const Vec2> points,
                                                     double tolerance, int max_iterations = 8,
                                                     bool closed = false) {
    std::vector<Vec2> result = chaikin(points, 1, closed);
    if (tolerance <= 0.0) return result;
    const int limit = max_iterations > 0 ? max_iterations : 1;
    for (int i = 1; i < limit; ++i) {
        double worst = 0.0;
        for (const Vec2& p : result) {
            double best = 1e300;
            const std::size_t n = points.size();
            const std::size_t segs = closed ? n : (n > 1 ? n - 1 : 0);
            for (std::size_t k = 0; k < segs; ++k) {
                const Vec2& a = points[k];
                const Vec2& b = points[(k + 1) % n];
                const Vec2 ab = b - a;
                const double denom = ab.dot(ab);
                double t = denom > 0.0 ? (p - a).dot(ab) / denom : 0.0;
                t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
                const double d = (p - (a + ab * t)).length();
                if (d < best) best = d;
            }
            if (best > worst) worst = best;
        }
        if (worst <= tolerance) break;
        result = chaikin(result, 1, closed);
    }
    return result;
}

// Catmull-Rom 重采样：每段采样 samples_per_segment 个点（不含段首，含段尾）。
// 端点切线用"镜像虚拟点"补，曲线穿过所有原始点。
[[nodiscard]] inline std::vector<Vec2> catmull_rom(std::span<const Vec2> points,
                                                   int samples_per_segment = 8,
                                                   bool closed = false) {
    const std::size_t n = points.size();
    if (n < 2) return std::vector<Vec2>(points.begin(), points.end());
    const int samples = samples_per_segment > 0 ? samples_per_segment : 1;
    std::vector<Vec2> out;
    out.reserve(n * static_cast<std::size_t>(samples) + 1);

    const auto at = [&](std::ptrdiff_t i) -> Vec2 {
        if (closed) {
            const std::ptrdiff_t m = static_cast<std::ptrdiff_t>(n);
            std::ptrdiff_t k = i % m;
            if (k < 0) k += m;
            return points[static_cast<std::size_t>(k)];
        }
        const std::ptrdiff_t m = static_cast<std::ptrdiff_t>(n);
        if (i < 0) i = 0;
        if (i >= m) i = m - 1;
        return points[static_cast<std::size_t>(i)];
    };

    const std::size_t segments = closed ? n : n - 1;
    out.push_back(points.front());
    for (std::size_t seg = 0; seg < segments; ++seg) {
        const Vec2 p0 = at(static_cast<std::ptrdiff_t>(seg) - 1);
        const Vec2 p1 = at(static_cast<std::ptrdiff_t>(seg));
        const Vec2 p2 = at(static_cast<std::ptrdiff_t>(seg) + 1);
        const Vec2 p3 = at(static_cast<std::ptrdiff_t>(seg) + 2);
        for (int k = 1; k <= samples; ++k) {
            const double t = static_cast<double>(k) / static_cast<double>(samples);
            const double t2 = t * t;
            const double t3 = t2 * t;
            const Vec2 point = (p1 * 2.0 + (p2 - p0) * t +
                                (p0 * 2.0 - p1 * 5.0 + p2 * 4.0 - p3) * t2 +
                                (p1 * 3.0 - p0 - p2 * 3.0 + p3) * t3) * 0.5;
            out.push_back(point);
        }
    }
    if (!closed) {
        // 上面最后一段已把终点算进去；此处不重复追加。
        out.back() = points.back();
    } else {
        out.pop_back();  // 环不重复首点
    }
    return out;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_POLYLINE_SMOOTH_HPP
