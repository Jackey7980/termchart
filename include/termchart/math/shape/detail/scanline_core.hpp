// math/shape/detail/scanline_core.hpp —— 扫描线内核（header-only，仅供 shape/ 内部使用）
//
// 填充、阴影线、布尔运算三者共用同一份"求交 + 定区间"逻辑；分开写就会有三套
// 半开区间规则，而这三套迟早会因为某处的 <= / < 不一致而对不上（结构文档 5.7）。
//
// 半开区间规则（决定"顶点上的像素算不算"）：边只在 y ∈ [min(y0,y1), max(y0,y1)) 上
// 参与求交。这样"上下两半共享的顶点"只被算一次，奇偶规则才不会在接缝处裂开。
#ifndef TERMCHART_MATH_SHAPE_DETAIL_SCANLINE_CORE_HPP
#define TERMCHART_MATH_SHAPE_DETAIL_SCANLINE_CORE_HPP

#include "termchart/math/vec/vec2.hpp"

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

namespace termchart::math::shape::detail {

struct ScanEdge {
    vec::Vec2 a{};
    vec::Vec2 b{};
    int winding = 1;  // +1 向上（y 增），-1 向下；纯奇偶填充不看它
};

struct Crossing {
    double x = 0.0;
    int winding = 0;
};

// 把一条环展开成套边（closed 时补最后一条闭合边）。winding 由边的方向决定。
inline void append_ring_edges(std::span<const vec::Vec2> ring, bool closed,
                              std::vector<ScanEdge>& out) {
    const std::size_t n = ring.size();
    if (n < 2) return;
    const std::size_t count = closed ? n : n - 1;
    for (std::size_t i = 0; i < count; ++i) {
        const vec::Vec2& a = ring[i];
        const vec::Vec2& b = ring[(i + 1) % n];
        out.push_back(ScanEdge{a, b, b.y > a.y ? 1 : -1});
    }
}

// 收集 y 处的全部交点（半开区间），输出**已按 x 升序**。
inline void collect_crossings(std::span<const ScanEdge> edges, double y,
                              std::vector<Crossing>& out) {
    out.clear();
    for (const ScanEdge& e : edges) {
        const double lo = e.a.y < e.b.y ? e.a.y : e.b.y;
        const double hi = e.a.y < e.b.y ? e.b.y : e.a.y;
        if (!(y >= lo && y < hi)) continue;  // 半开区间：上端点归上一条边
        const double dy = e.b.y - e.a.y;
        if (dy == 0.0) continue;
        const double t = (y - e.a.y) / dy;
        out.push_back(Crossing{e.a.x + t * (e.b.x - e.a.x), e.winding});
    }
    std::sort(out.begin(), out.end(), [](const Crossing& l, const Crossing& r) { return l.x < r.x; });
}

// 按规则把排序后的交点转成区间；回调收到 [x0, x1)。
template <class Fn>
void for_each_span(std::vector<Crossing>& crossings, bool nonzero, Fn&& fn) {
    int winding = 0;
    bool even = false;
    bool inside = false;
    double start = 0.0;
    for (const Crossing& c : crossings) {
        winding += c.winding;
        even = !even;
        const bool now = nonzero ? (winding != 0) : even;
        if (now && !inside) {
            start = c.x;
            inside = true;
        } else if (!now && inside) {
            inside = false;
            if (c.x > start) fn(start, c.x);
        }
    }
}

// ── 带边号版本（布尔运算用：出区间时要知道左右端点是哪条边，才能在同一 y 带上
//    精确求出两端的 x，而不是拿带中点的 x 当整带宽度） ────────────────────────
struct EdgeHit {
    double x = 0.0;
    int winding = 0;
    std::size_t edge = 0;
};

struct EdgeInterval {
    double x0 = 0.0;
    double x1 = 0.0;
    std::size_t edge0 = 0;
    std::size_t edge1 = 0;
};

[[nodiscard]] inline double edge_x_at(const ScanEdge& e, double y) noexcept {
    const double dy = e.b.y - e.a.y;
    if (dy == 0.0) return e.a.x;
    return e.a.x + (y - e.a.y) / dy * (e.b.x - e.a.x);
}

// 与 collect_crossings 同一套半开区间规则，只是额外记住边号；按 (x, edge) 升序。
inline void collect_edge_hits(std::span<const ScanEdge> edges, double y,
                              std::vector<EdgeHit>& out) {
    out.clear();
    for (std::size_t i = 0; i < edges.size(); ++i) {
        const ScanEdge& e = edges[i];
        const double lo = e.a.y < e.b.y ? e.a.y : e.b.y;
        const double hi = e.a.y < e.b.y ? e.b.y : e.a.y;
        if (!(y >= lo && y < hi)) continue;
        if (e.b.y == e.a.y) continue;
        out.push_back(EdgeHit{edge_x_at(e, y), e.winding, i});
    }
    std::sort(out.begin(), out.end(), [](const EdgeHit& l, const EdgeHit& r) {
        return l.x < r.x || (l.x == r.x && l.edge < r.edge);
    });
}

inline void collect_edge_intervals(std::span<const ScanEdge> edges, double y, bool nonzero,
                                   std::vector<EdgeInterval>& out) {
    std::vector<EdgeHit> hits;
    collect_edge_hits(edges, y, hits);
    out.clear();
    int winding = 0;
    bool even = false;
    bool inside = false;
    double start = 0.0;
    std::size_t start_edge = 0;
    for (const EdgeHit& h : hits) {
        winding += h.winding;
        even = !even;
        const bool now = nonzero ? (winding != 0) : even;
        if (now && !inside) {
            start = h.x;
            start_edge = h.edge;
            inside = true;
        } else if (!now && inside) {
            inside = false;
            if (h.x > start) out.push_back(EdgeInterval{start, h.x, start_edge, h.edge});
        }
    }
}

// 有符号面积（逆时针为正）。奇偶规则对外环/孔洞不敏感，非零规则依赖它判方向。
[[nodiscard]] inline double signed_area(std::span<const vec::Vec2> ring) noexcept {
    const std::size_t n = ring.size();
    if (n < 3) return 0.0;
    double acc = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const vec::Vec2& a = ring[i];
        const vec::Vec2& b = ring[(i + 1) % n];
        acc += a.x * b.y - b.x * a.y;
    }
    return 0.5 * acc;
}

}  // namespace termchart::math::shape::detail

#endif  // TERMCHART_MATH_SHAPE_DETAIL_SCANLINE_CORE_HPP
