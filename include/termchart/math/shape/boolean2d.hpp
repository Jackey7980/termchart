// math/shape/boolean2d.hpp —— 多边形布尔（并/交/差），Clipper 式区间扫描（header-only）
//
// 输出是**精确梯形带**而不是整行光栅区间：每条 BooleanSpan 覆盖一段 y∈[y0,y1]，左右
// 边界各自带 y0 / y1 处的 x，因此面积是解析值（不是行量化近似），满足
//     area(A∪B) + area(A∩B) == area(A) + area(B)     （误差只来自浮点，≤ 1e-12 量级）
//
// 做法（为什么这样做而不是直接逐行采样，见结构文档 5.7 关于半开区的约定）：
//   1. 事件 = 双方所有顶点 y + 所有边对的严格内点交点 y（含同集合自交）；
//   2. 相邻两个事件之间没有任何顶点、也没有任何边相交，所以这一带内每条边的
//      x(y) 都是同一条直线，带中点求出的区间在整带上成立；
//   3. 每个带内用**带边号**的区间求交，端点边号决定 y0 / y1 处的 x，面积 = 梯形公式。
//
// 复杂度：事件枚举 O((n+m)²)、每带 O(k log k)，比 Bentley-Ottmann 的
// O((n+m) log(n+m)) 差一档，换取的是"没有 O(n²) 交点枚举就不会漏 A×B 交点"的正确性。
// 折线环量级（几十到几百点）下这是划算的；真要万级点数再上扫描线求交。
//
// 失败形态：任一环点数 < 3 直接忽略；事件为空（无有效环）→ ok=false、area=0。
#ifndef TERMCHART_MATH_SHAPE_BOOLEAN2D_HPP
#define TERMCHART_MATH_SHAPE_BOOLEAN2D_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/shape/detail/scanline_core.hpp"
#include "termchart/math/shape/fill_rule.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

enum class BooleanOp { unite, intersect, difference };

// 一段 y∈[y0,y1] 的区域，左右边界是直线（由某条多边形边支撑）。
struct BooleanSpan {
    double y0 = 0.0;
    double y1 = 0.0;
    double left0 = 0.0;
    double left1 = 0.0;
    double right0 = 0.0;
    double right1 = 0.0;

    [[nodiscard]] double area() const noexcept {
        if (!(y1 > y0)) return 0.0;
        const double w0 = right0 > left0 ? right0 - left0 : 0.0;
        const double w1 = right1 > left1 ? right1 - left1 : 0.0;
        return (y1 - y0) * 0.5 * (w0 + w1);
    }
};

struct BooleanResult {
    std::vector<BooleanSpan> spans;
    double area = 0.0;
    bool ok = false;
};

namespace detail {

// 两条边在**严格内部**相交时的 y；端点相交已经由顶点事件覆盖，平行/共线返回 false。
[[nodiscard]] inline bool edge_crossing_y(const ScanEdge& e, const ScanEdge& f,
                                          double& y) noexcept {
    const double d1x = e.b.x - e.a.x;
    const double d1y = e.b.y - e.a.y;
    const double d2x = f.b.x - f.a.x;
    const double d2y = f.b.y - f.a.y;
    const double den = d1x * d2y - d1y * d2x;
    if (!(std::abs(den) > 1e-300)) return false;
    const double dx = f.a.x - e.a.x;
    const double dy = f.a.y - e.a.y;
    const double t = (dx * d2y - dy * d2x) / den;
    const double s = (dx * d1y - dy * d1x) / den;
    constexpr double kEps = 1e-12;
    if (!(t > kEps && t < 1.0 - kEps && s > kEps && s < 1.0 - kEps)) return false;
    y = e.a.y + t * d1y;
    return true;
}

inline void collect_events(std::span<const ScanEdge> ea, std::span<const ScanEdge> eb,
                           std::vector<double>& ys) {
    ys.clear();
    ys.reserve(ea.size() * 2 + eb.size() * 2);
    for (const ScanEdge& e : ea) {
        ys.push_back(e.a.y);
        ys.push_back(e.b.y);
    }
    for (const ScanEdge& e : eb) {
        ys.push_back(e.a.y);
        ys.push_back(e.b.y);
    }
    double crossing = 0.0;
    for (std::size_t i = 0; i < ea.size(); ++i) {
        for (std::size_t j = i + 1; j < ea.size(); ++j) {
            if (edge_crossing_y(ea[i], ea[j], crossing)) ys.push_back(crossing);
        }
        for (std::size_t j = 0; j < eb.size(); ++j) {
            if (edge_crossing_y(ea[i], eb[j], crossing)) ys.push_back(crossing);
        }
    }
    for (std::size_t i = 0; i < eb.size(); ++i) {
        for (std::size_t j = i + 1; j < eb.size(); ++j) {
            if (edge_crossing_y(eb[i], eb[j], crossing)) ys.push_back(crossing);
        }
    }
    std::sort(ys.begin(), ys.end());
    // 去重：相对 1e-12 内的两个事件合并（合并后这一带宽度仍在浮点分辨率之上）。
    std::size_t out = 0;
    for (std::size_t i = 0; i < ys.size(); ++i) {
        if (out > 0) {
            const double prev = ys[out - 1];
            const double scale = std::max(1.0, std::max(std::abs(prev), std::abs(ys[i])));
            if (std::abs(ys[i] - prev) <= 1e-12 * scale) continue;
        }
        ys[out++] = ys[i];
    }
    ys.resize(out);
}

// 找 x == target 的来源边。x 都来自同一批 double，相等判定用精确比较。
//
// start=true 表示"这块区域在 target 处开始"：正常情况 target 是某个区间的 x0；
// 但差集里被挖掉的那块，其左边界恰是 B 的**右**端 x1（同理区域结束处可能是某区间的 x0），
// 所以各带主选失败时还要退化到另一端，否则整块区域会因为找不到边被丢弃、面积凭空消失。
[[nodiscard]] inline bool find_edge_at(const std::vector<EdgeInterval>& intervals,
                                       double target, bool start, std::size_t& edge) {
    if (start) {
        for (const EdgeInterval& it : intervals) {
            if (it.x0 == target) {
                edge = it.edge0;
                return true;
            }
        }
        for (const EdgeInterval& it : intervals) {
            if (it.x1 == target) {
                edge = it.edge1;
                return true;
            }
        }
    } else {
        for (const EdgeInterval& it : intervals) {
            if (it.x1 == target) {
                edge = it.edge1;
                return true;
            }
        }
        for (const EdgeInterval& it : intervals) {
            if (it.x0 == target) {
                edge = it.edge0;
                return true;
            }
        }
    }
    return false;
}

[[nodiscard]] inline bool covered(const std::vector<EdgeInterval>& intervals, double x) {
    for (const EdgeInterval& it : intervals) {
        if (x >= it.x0 && x <= it.x1) return true;
    }
    return false;
}

}  // namespace detail

[[nodiscard]] inline BooleanResult boolean_regions(std::span<const Ring> a,
                                                   std::span<const Ring> b, BooleanOp op) {
    BooleanResult result;
    std::vector<detail::ScanEdge> ea;
    std::vector<detail::ScanEdge> eb;
    for (const Ring ring : a) detail::append_ring_edges(ring, true, ea);
    for (const Ring ring : b) detail::append_ring_edges(ring, true, eb);
    if (ea.empty() && eb.empty()) return result;

    std::vector<double> ys;
    detail::collect_events(ea, eb, ys);
    if (ys.size() < 2) return result;

    std::vector<detail::EdgeInterval> ia;
    std::vector<detail::EdgeInterval> ib;
    std::vector<double> xs;
    for (std::size_t band = 0; band + 1 < ys.size(); ++band) {
        const double y0 = ys[band];
        const double y1 = ys[band + 1];
        if (!(y1 > y0)) continue;
        const double ym = 0.5 * (y0 + y1);
        detail::collect_edge_intervals(ea, ym, true, ia);
        detail::collect_edge_intervals(eb, ym, true, ib);

        xs.clear();
        xs.reserve(ia.size() * 2 + ib.size() * 2);
        for (const detail::EdgeInterval& it : ia) {
            xs.push_back(it.x0);
            xs.push_back(it.x1);
        }
        for (const detail::EdgeInterval& it : ib) {
            xs.push_back(it.x0);
            xs.push_back(it.x1);
        }
        std::sort(xs.begin(), xs.end());
        xs.erase(std::unique(xs.begin(), xs.end()), xs.end());

        // 第 k 个间隙 [xs[k], xs[k+1]] 是否属于结果。用中点判定：带上没有事件，
        // 所以中点落在哪一侧，整个间隙就都属于同一侧。
        auto keep_gap = [&](std::size_t k) -> bool {
            const double xl = xs[k];
            const double xr = xs[k + 1];
            if (!(xr > xl)) return false;
            const double xm = 0.5 * (xl + xr);
            const bool in_a = detail::covered(ia, xm);
            const bool in_b = detail::covered(ib, xm);
            switch (op) {
                case BooleanOp::unite:
                    return in_a || in_b;
                case BooleanOp::intersect:
                    return in_a && in_b;
                case BooleanOp::difference:
                    return in_a && !in_b;
            }
            return false;
        };

        // 相邻的 keep 间隙必须**合并成一条带**再溯源边界：逐间隙输出会把一条连续的
        // 区域切成碎片，而碎片的内侧端点只是另一个多边形的端点（union 时可能是左端
        // x0），按"左端找 x0、右端找 x1"去溯源就会失败整块丢弃，面积随之失真。
        std::size_t k = 0;
        while (k + 1 < xs.size()) {
            if (!keep_gap(k)) {
                ++k;
                continue;
            }
            const std::size_t k0 = k;
            while (k + 1 < xs.size() && keep_gap(k)) ++k;
            const double xl = xs[k0];
            const double xr = xs[k];  // 合并后横跨 [xl, xr]

            std::size_t index = 0;
            const detail::ScanEdge* le = nullptr;
            const detail::ScanEdge* re = nullptr;
            if (detail::find_edge_at(ia, xl, true, index)) {
                le = &ea[index];
            } else if (detail::find_edge_at(ib, xl, true, index)) {
                le = &eb[index];
            }
            if (detail::find_edge_at(ia, xr, false, index)) {
                re = &ea[index];
            } else if (detail::find_edge_at(ib, xr, false, index)) {
                re = &eb[index];
            }
            if (le == nullptr || re == nullptr) continue;

            BooleanSpan span;
            span.y0 = y0;
            span.y1 = y1;
            span.left0 = detail::edge_x_at(*le, y0);
            span.left1 = detail::edge_x_at(*le, y1);
            span.right0 = detail::edge_x_at(*re, y0);
            span.right1 = detail::edge_x_at(*re, y1);
            result.area += span.area();
            result.spans.push_back(span);
        }
    }
    result.ok = !result.spans.empty();
    return result;
}

// 点是否在布尔结果内（非零规则判双方，再套布尔式）。精确判定，不经光栅。
[[nodiscard]] inline bool boolean_contains(std::span<const Ring> a, std::span<const Ring> b,
                                          const Vec2& point, BooleanOp op) {
    const bool in_a = filled_contains(a, point, FillRule::nonzero);
    const bool in_b = filled_contains(b, point, FillRule::nonzero);
    switch (op) {
        case BooleanOp::unite:
            return in_a || in_b;
        case BooleanOp::intersect:
            return in_a && in_b;
        case BooleanOp::difference:
            return in_a && !in_b;
    }
    return false;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_BOOLEAN2D_HPP
