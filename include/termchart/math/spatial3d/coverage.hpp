// coverage.hpp —— 纯几何覆盖率（header-only）
//
// 输出是"每个网格位置被三角形覆盖了多少"，值为 [0,1] 的比例，不是像素、不是颜色。
// 三种粒度：
//   * 中心采样（center）：0 或 1，等价 sample_triangle 的 coverage；
//   * MSAA 子样本：每格内固定 4/8/16 个偏移子样本，命中比例 = 覆盖率（离散近似）；
//   * 解析面积：只给整三角形的面积与每格的"边缘权重"（像素中心到边界的带符号距离），
//     供上层做无 MSAA 的抗锯齿。
//
// 子样本偏移是**规则格点 + 抖动**的固定表，不是蒙特卡洛随机：图表渲染要求同一输入
// 逐字节可复现（见文档 8.6 浮点确定性），随机采样会破坏 golden 比对。
#ifndef TERMCHART_MATH_SPATIAL3D_COVERAGE_HPP
#define TERMCHART_MATH_SPATIAL3D_COVERAGE_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/sample_triangle.hpp"

namespace termchart::math::spatial3d {

enum class SamplePattern { center, msaa4, msaa8, msaa16 };

// 单位格内的子样本偏移（(0,1)² 内，固定顺序）。
[[nodiscard]] inline std::vector<Vec2> subsample_offsets(SamplePattern pattern) {
    switch (pattern) {
        case SamplePattern::center:
            return {{0.5, 0.5}};
        case SamplePattern::msaa4:
            // 2×2 旋转 45° 的经典 4 样本位置（RGSS）。
            return {{0.375, 0.125}, {0.875, 0.375}, {0.625, 0.875}, {0.125, 0.625}};
        case SamplePattern::msaa8:
            return {{0.5625, 0.3125}, {0.4375, 0.6875}, {0.8125, 0.5625}, {0.3125, 0.1875},
                    {0.1875, 0.8125}, {0.0625, 0.4375}, {0.6875, 0.0625}, {0.9375, 0.9375}};
        case SamplePattern::msaa16: {
            std::vector<Vec2> out;
            out.reserve(16);
            // 4×4 规则子样本：可复现、无噪点、对轴向对齐边精确。
            for (int y = 0; y < 4; ++y) {
                for (int x = 0; x < 4; ++x) {
                    out.push_back({(static_cast<double>(x) + 0.5) / 4.0,
                                   (static_cast<double>(y) + 0.5) / 4.0});
                }
            }
            return out;
        }
    }
    return {{0.5, 0.5}};
}

struct CoverageGrid {
    int width = 0;
    int height = 0;
    GridBounds bounds{};
    std::vector<double> ratio;  // w*h，[0,1]

    [[nodiscard]] double at(int x, int y) const {
        if (x < 0 || y < 0 || x >= width || y >= height) return 0.0;
        return ratio[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                     static_cast<std::size_t>(x)];
    }

    [[nodiscard]] bool covered(int x, int y) const { return at(x, y) > 0.0; }

    // 覆盖率对整格求和 = 覆盖面积（单位：格）。
    [[nodiscard]] double covered_area() const {
        double sum = 0.0;
        for (double v : ratio) sum += v;
        return sum;
    }
};

// 子样本覆盖率：每格命中子样本数 / 子样本总数。
inline CoverageGrid rasterize_coverage(const Vec2& a, const Vec2& b, const Vec2& c, int w, int h,
                                      SamplePattern pattern = SamplePattern::msaa4) {
    CoverageGrid out;
    out.width = w;
    out.height = h;
    out.bounds = triangle_bounds(a, b, c, w, h);
    if (out.bounds.empty()) return out;

    const std::vector<Vec2> offsets = subsample_offsets(pattern);
    const double inv_count = 1.0 / static_cast<double>(offsets.size());
    const double area2 = detail::cross2(a, b, c);
    if (!(std::fabs(area2) > 1e-300)) return out;
    const double inv_area2 = 1.0 / area2;

    std::vector<double> grid(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 0.0);
    for (int y = out.bounds.y0; y < out.bounds.y1; ++y) {
        for (int x = out.bounds.x0; x < out.bounds.x1; ++x) {
            int hits = 0;
            for (const Vec2& off : offsets) {
                const Vec2 p{static_cast<double>(x) + off.x, static_cast<double>(y) + off.y};
                const double w0 = detail::cross2(b, c, p) * inv_area2;
                const double w1 = detail::cross2(c, a, p) * inv_area2;
                const double w2 = 1.0 - w0 - w1;
                if (w0 >= 0.0 && w1 >= 0.0 && w2 >= 0.0) ++hits;
            }
            if (hits > 0) {
                grid[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                     static_cast<std::size_t>(x)] = static_cast<double>(hits) * inv_count;
            }
        }
    }
    out.ratio = std::move(grid);
    return out;
}

// 三角形面积（无符号）。
[[nodiscard]] inline double triangle_area(const Vec2& a, const Vec2& b, const Vec2& c) {
    return std::fabs(detail::cross2(a, b, c)) * 0.5;
}

[[nodiscard]] inline double triangle_perimeter(const Vec2& a, const Vec2& b, const Vec2& c) {
    const double ab = std::hypot(b.x - a.x, b.y - a.y);
    const double bc = std::hypot(c.x - b.x, c.y - b.y);
    const double ca = std::hypot(a.x - c.x, a.y - c.y);
    return ab + bc + ca;
}

// 边缘权重：每个网格位置到三角形边界的最短距离（内部为负、外部为正）。
// 上层按 coverage + 该距离做 1 像素宽的抗锯齿过渡，不依赖 MSAA。
// 返回长度 w*h 的缓冲，包围盒外为 +∞ 以外的哨兵（用 +1e30 表示"远"）。
[[nodiscard]] inline std::vector<double> edge_distance(const Vec2& a, const Vec2& b, const Vec2& c, int w,
                                                       int h) {
    std::vector<double> out(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), 1e30);
    const GridBounds bounds = triangle_bounds(a, b, c, w, h);
    if (bounds.empty()) return out;

    const double area2 = detail::cross2(a, b, c);
    if (!(std::fabs(area2) > 1e-300)) return out;
    const double inv_area2 = 1.0 / area2;

    // 点到线段距离。
    const auto seg_dist = [](const Vec2& p, const Vec2& u, const Vec2& v) {
        const double dx = v.x - u.x;
        const double dy = v.y - u.y;
        const double len2 = dx * dx + dy * dy;
        double t = 0.0;
        if (len2 > 0.0) t = std::clamp(((p.x - u.x) * dx + (p.y - u.y) * dy) / len2, 0.0, 1.0);
        const double qx = u.x + dx * t;
        const double qy = u.y + dy * t;
        return std::hypot(p.x - qx, p.y - qy);
    };

    for (int y = bounds.y0; y < bounds.y1; ++y) {
        for (int x = bounds.x0; x < bounds.x1; ++x) {
            const Vec2 p{static_cast<double>(x) + 0.5, static_cast<double>(y) + 0.5};
            const double w0 = detail::cross2(b, c, p) * inv_area2;
            const double w1 = detail::cross2(c, a, p) * inv_area2;
            const double w2 = 1.0 - w0 - w1;
            const double d = std::fmin(seg_dist(p, a, b), std::fmin(seg_dist(p, b, c), seg_dist(p, c, a)));
            const bool inside = w0 >= 0.0 && w1 >= 0.0 && w2 >= 0.0;
            out[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] =
                inside ? -d : d;
        }
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_COVERAGE_HPP
