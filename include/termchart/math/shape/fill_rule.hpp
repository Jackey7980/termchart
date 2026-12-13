// math/shape/fill_rule.hpp —— 多边形填充规则与扫描线区间（header-only）
//
// 输入是"环集合"：外环逆时针、孔洞顺时针；奇偶规则不看方向，非零规则看。
// 输出是整数行号上的半开区间 [x0, x1)，行采样点固定在 y = row + 0.5，
// 因此同一份环集合的"填充 / 阴影线 / 布尔"三条通路采样行完全一致。
//
// 失败形态：环少于 3 个点不产生边界；空集合返回空；区间永不产生 x1 <= x0。
#ifndef TERMCHART_MATH_SHAPE_FILL_RULE_HPP
#define TERMCHART_MATH_SHAPE_FILL_RULE_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/shape/detail/scanline_core.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;
using Ring = std::span<const Vec2>;
using RingSet = std::span<const Ring>;

enum class FillRule { even_odd, nonzero };

// y 是整数行号（行中心 = y + 0.5），[x0, x1) 是半开区间。
struct FillSpan {
    int y = 0;
    double x0 = 0.0;
    double x1 = 0.0;

    [[nodiscard]] double width() const noexcept { return x1 - x0; }
};

namespace detail {

struct RingBounds {
    double min_x = 0.0;
    double min_y = 0.0;
    double max_x = 0.0;
    double max_y = 0.0;
    bool valid = false;
};

[[nodiscard]] inline RingBounds ring_set_bounds(RingSet rings) noexcept {
    RingBounds bounds;
    for (const Ring ring : rings) {
        for (const Vec2& p : ring) {
            if (!bounds.valid) {
                bounds.min_x = bounds.max_x = p.x;
                bounds.min_y = bounds.max_y = p.y;
                bounds.valid = true;
            } else {
                bounds.min_x = std::min(bounds.min_x, p.x);
                bounds.min_y = std::min(bounds.min_y, p.y);
                bounds.max_x = std::max(bounds.max_x, p.x);
                bounds.max_y = std::max(bounds.max_y, p.y);
            }
        }
    }
    return bounds;
}

inline void append_ring_set_edges(RingSet rings, std::vector<ScanEdge>& edges) {
    for (const Ring ring : rings) append_ring_edges(ring, true, edges);
}

}  // namespace detail

// 在 [y_begin, y_end) 的行带上按规则填充。y_begin/y_end 是实数坐标（不必是整数）。
[[nodiscard]] inline std::vector<FillSpan> fill_spans(RingSet rings, FillRule rule, double y_begin,
                                                      double y_end) {
    std::vector<FillSpan> spans;
    if (!(y_end > y_begin)) return spans;

    std::vector<detail::ScanEdge> edges;
    detail::append_ring_set_edges(rings, edges);
    if (edges.empty()) return spans;

    const bool nonzero = rule == FillRule::nonzero;
    std::vector<detail::Crossing> crossings;
    for (double y = std::floor(y_begin) + 0.5; y < y_end; y += 1.0) {
        detail::collect_crossings(edges, y, crossings);
        const int row = static_cast<int>(std::floor(y));
        detail::for_each_span(crossings, nonzero, [&](double x0, double x1) {
            spans.push_back(FillSpan{row, x0, x1});
        });
    }
    return spans;
}

// 便捷重载：按环集合包围盒自动取行带。
[[nodiscard]] inline std::vector<FillSpan> fill_spans(RingSet rings, FillRule rule) {
    const detail::RingBounds bounds = detail::ring_set_bounds(rings);
    if (!bounds.valid) return {};
    return fill_spans(rings, rule, bounds.min_y, bounds.max_y);
}

// 单条采样线 y 上的半开区间（行号取 floor(y)，仅作标记）。不做行网格对齐，
// 供调用方自定采样行（子行超采样、非整数行）；行网格版见 fill_spans()。
// 两个入口共用同一份 collect_crossings / for_each_span，半开规则不会分叉。
[[nodiscard]] inline std::vector<FillSpan> fill_spans_on(RingSet rings, FillRule rule, double y) {
    std::vector<FillSpan> spans;
    std::vector<detail::ScanEdge> edges;
    detail::append_ring_set_edges(rings, edges);
    if (edges.empty()) return spans;

    std::vector<detail::Crossing> crossings;
    detail::collect_crossings(edges, y, crossings);
    const int row = static_cast<int>(std::floor(y));
    detail::for_each_span(crossings, rule == FillRule::nonzero,
                          [&](double x0, double x1) { spans.push_back(FillSpan{row, x0, x1}); });
    return spans;
}

// 点是否在填充区域内（射线向 +x）。
[[nodiscard]] inline bool filled_contains(RingSet rings, const Vec2& point, FillRule rule) {
    std::vector<detail::ScanEdge> edges;
    detail::append_ring_set_edges(rings, edges);
    std::vector<detail::Crossing> crossings;
    detail::collect_crossings(edges, point.y, crossings);
    int winding = 0;
    bool even = false;
    for (const detail::Crossing& c : crossings) {
        if (c.x > point.x) {
            winding += c.winding;
            even = !even;
        }
    }
    return rule == FillRule::nonzero ? (winding != 0) : even;
}

// 区间集合的面积（行高按 1 计）。作为布尔运算的守恒量使用。
[[nodiscard]] inline double spans_area(std::span<const FillSpan> spans) noexcept {
    double area = 0.0;
    for (const FillSpan& span : spans) area += span.width();
    return area;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_FILL_RULE_HPP
