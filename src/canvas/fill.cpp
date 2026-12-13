// fill.cpp —— 扫描线填充实现
#include "termchart/canvas/fill.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "termchart/math/shape/fill_rule.hpp"

namespace termchart::canvas {
namespace {

constexpr double kSpanEps = 1e-9;

// 多边形顶点 -> math 的环视图（一次拷贝，之后走唯一的扫描线内核）。
std::vector<math::shape::Vec2> to_ring(const std::vector<Point>& polygon) {
    std::vector<math::shape::Vec2> ring;
    ring.reserve(polygon.size());
    for (const Point& p : polygon) {
        ring.push_back(math::shape::Vec2{p.x, p.y});
    }
    return ring;
}

}  // namespace

std::vector<Span> scanline_spans(const std::vector<Point>& polygon) {
    std::vector<Span> spans;
    if (polygon.size() < 3) {
        return spans;
    }
    const std::vector<math::shape::Vec2> ring = to_ring(polygon);
    const std::array<math::shape::Ring, 1> rings{math::shape::Ring{ring}};
    for (const math::shape::FillSpan& spanned :
         math::shape::fill_spans(rings, math::shape::FillRule::even_odd)) {
        if (spanned.y < 0) {
            continue;  // 画布上没有负行，直接跳过（也不折回第 0 行）
        }
        spans.push_back(Span{static_cast<std::uint32_t>(spanned.y), spanned.x0, spanned.x1});
    }
    return spans;
}

std::size_t fill_polygon(Canvas& canvas, const std::vector<Point>& polygon,
                         const FillOptions& opts) {
    if (polygon.size() < 3) {
        return 0;
    }
    const std::uint32_t sub_rows = std::max<std::uint32_t>(1, opts.supersample);

    double min_y = polygon.front().y;
    double max_y = polygon.front().y;
    for (const Point& p : polygon) {
        min_y = std::min(min_y, p.y);
        max_y = std::max(max_y, p.y);
    }
    const auto first_row = static_cast<std::int64_t>(std::floor(min_y));
    const auto last_row = static_cast<std::int64_t>(std::ceil(max_y));

    std::size_t written = 0;
    // 覆盖度累加器：本行每个候选格累计"被覆盖的纵向子行比例 × 横向重叠"。
    // 提到循环外只分配+清零一次，避免每行都触发一次堆分配与初始化（每帧/每多边形复用）。
    const auto width = canvas.width();
    std::vector<double> coverage(static_cast<std::size_t>(width) + 1, 0.0);

    const std::vector<math::shape::Vec2> ring = to_ring(polygon);
    const std::array<math::shape::Ring, 1> rings{math::shape::Ring{ring}};

    for (std::int64_t row = std::max<std::int64_t>(0, first_row); row < last_row; ++row) {
        if (row >= canvas.height()) {
            break;
        }
        std::fill(coverage.begin(), coverage.end(), 0.0);

        for (std::uint32_t sub = 0; sub < sub_rows; ++sub) {
            const double sample_y =
                static_cast<double>(row) + (static_cast<double>(sub) + 0.5) /
                                               static_cast<double>(sub_rows);
            for (const math::shape::FillSpan& interval :
                 math::shape::fill_spans_on(rings, math::shape::FillRule::even_odd, sample_y)) {
                const double x0 = std::max(0.0, interval.x0);
                const double x1 = std::min(static_cast<double>(width), interval.x1);
                if (x1 - x0 <= kSpanEps) {
                    continue;
                }
                const auto first_col = static_cast<std::size_t>(std::floor(x0));
                const auto last_col = static_cast<std::size_t>(std::ceil(x1));
                for (std::size_t col = first_col; col < last_col && col < width; ++col) {
                    const double left = std::max(x0, static_cast<double>(col));
                    const double right =
                        std::min(x1, static_cast<double>(col) + 1.0);
                    if (right > left) {
                        coverage[col] += (right - left) / static_cast<double>(sub_rows);
                    }
                }
            }
        }

        const auto row_index = static_cast<std::uint32_t>(row);
        for (std::uint32_t col = 0; col < width; ++col) {
            if (coverage[col] >= opts.coverage) {
                canvas.put(col, row_index, opts.on, opts.style);
                ++written;
            }
        }
    }
    return written;
}

}  // namespace termchart::canvas
