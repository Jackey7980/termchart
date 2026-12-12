// triangulate.hpp —— 耳切三角化（header-only）
//
// 输入二维简单多边形（可能带洞），输出指向输入点集的下标三元组。
// 只做耳切：O(n²)，对终端图表几十个轮廓点足够；不做约束 Delaunay（那需要
// 扫描线 + 鲁棒谓词，另一个量级）。
// 三条真实数据上必须过的边界：退化共线（严格凸才当耳）、洞（桥接进外环）、
// 绕序（内部统一按 CCW 处理，输出 CCW）。
#ifndef TERMCHART_MATH_SPATIAL3D_TRIANGULATE_HPP
#define TERMCHART_MATH_SPATIAL3D_TRIANGULATE_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/cross2.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::spatial3d {

using Vec2 = vec::Vec2;

namespace detail {

inline bool point_in_tri(const Vec2& p, const Vec2& a, const Vec2& b, const Vec2& c) noexcept {
    const double d1 = cross2(a, b, p);
    const double d2 = cross2(b, c, p);
    const double d3 = cross2(c, a, p);
    const bool neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
    const bool pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
    return !(neg && pos);  // 同号（含 0）即在内部
}

inline double signed_area(std::span<const Vec2> poly) noexcept {
    double s = 0.0;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Vec2& a = poly[i];
        const Vec2& b = poly[(i + 1) % poly.size()];
        s += a.x * b.y - b.x * a.y;
    }
    return 0.5 * s;
}

}  // namespace detail

// 简单多边形耳切；点集不动，只用下标表裁剪，所以输出下标始终指向入参。
[[nodiscard]] inline std::vector<std::uint32_t> triangulate_polygon(std::span<const Vec2> poly) {
    std::vector<std::uint32_t> tris;
    const std::size_t n = poly.size();
    if (n < 3) return tris;

    std::vector<std::uint32_t> idx(n);
    for (std::uint32_t i = 0; i < n; ++i) idx[i] = i;
    if (detail::signed_area(poly) < 0.0) {
        for (std::size_t i = 0; i < n / 2; ++i) std::swap(idx[i], idx[n - 1 - i]);
    }

    std::size_t guard = 0;
    const std::size_t guard_limit = n * n + 16;
    while (idx.size() > 3 && guard++ < guard_limit) {
        bool clipped = false;
        for (std::size_t i = 0; i < idx.size(); ++i) {
            const std::uint32_t ia = idx[(i + idx.size() - 1) % idx.size()];
            const std::uint32_t ib = idx[i];
            const std::uint32_t ic = idx[(i + 1) % idx.size()];
            // 严格凸才是候选耳；共线点（叉积≈0）直接跳过。
            if (!(detail::cross2(poly[ia], poly[ib], poly[ic]) > 1e-12)) continue;

            bool ear = true;
            for (std::size_t k = 0; k < idx.size(); ++k) {
                const std::uint32_t ip = idx[k];
                if (ip == ia || ip == ib || ip == ic) continue;
                if (detail::point_in_tri(poly[ip], poly[ia], poly[ib], poly[ic])) {
                    ear = false;
                    break;
                }
            }
            if (!ear) continue;

            tris.push_back(ia);
            tris.push_back(ib);
            tris.push_back(ic);
            idx.erase(idx.begin() + static_cast<std::ptrdiff_t>(i));
            clipped = true;
            break;
        }
        if (!clipped) {
            // 全共线/自交的退化输入：退化成扇形，保证有输出而不是空结果。
            for (std::size_t i = 1; i + 1 < idx.size(); ++i) {
                tris.push_back(idx[0]);
                tris.push_back(idx[i]);
                tris.push_back(idx[i + 1]);
            }
            return tris;
        }
    }
    if (idx.size() == 3) {
        tris.push_back(idx[0]);
        tris.push_back(idx[1]);
        tris.push_back(idx[2]);
    }
    return tris;
}

// 把洞桥接进外环：洞的最右顶点连到外环上最近的顶点，形成一条"来回走一趟"的
// 桥。合成后就是一个简单多边形，交给耳切。
// 注意输出下标的落点：它指向内部合并点表 `poly`（外环点在前、各洞点按桥起点续在后面，
// 桥端的外环点会重复出现一次），**不是** `merged`，也**不是**原始输入下标。
// 需要回到原始点/洞的下标时，必须自己按桥接规则重建这张映射表。
[[nodiscard]] inline std::vector<std::uint32_t> triangulate_with_holes(std::span<const Vec2> outer,
                                                                        std::span<const std::span<const Vec2>> holes) {
    if (holes.empty()) return triangulate_polygon(outer);

    std::vector<Vec2> merged(outer.begin(), outer.end());
    std::vector<std::uint32_t> ring(outer.size());
    for (std::uint32_t i = 0; i < outer.size(); ++i) ring[i] = i;

    for (const auto& hole : holes) {
        if (hole.size() < 3) continue;
        // 洞的最右点（x 最大，平手取 y 小）作为桥的起点。
        std::size_t bi = 0;
        for (std::size_t i = 1; i < hole.size(); ++i) {
            if (hole[i].x > hole[bi].x || (hole[i].x == hole[bi].x && hole[i].y < hole[bi].y)) bi = i;
        }
        // 外环上离它最近的顶点作为桥的另一端。
        const Vec2& bp = hole[bi];
        std::size_t oi = 0;
        double best = 1e300;
        for (std::size_t i = 0; i < merged.size(); ++i) {
            const double dx = merged[i].x - bp.x;
            const double dy = merged[i].y - bp.y;
            const double d = dx * dx + dy * dy;
            if (d < best) {
                best = d;
                oi = i;
            }
        }
        // 把洞的点按 bi 起头绕一圈插进外环 oi 之后，再回到 oi（桥边）。
        const std::uint32_t oi32 = static_cast<std::uint32_t>(oi);
        std::vector<std::uint32_t> hole_ring;
        hole_ring.reserve(hole.size());
        for (std::size_t k = 0; k < hole.size(); ++k) {
            const Vec2& p = hole[(bi + k) % hole.size()];
            hole_ring.push_back(static_cast<std::uint32_t>(merged.size()));
            merged.push_back(p);
        }
        std::vector<std::uint32_t> next;
        next.reserve(ring.size() + hole_ring.size() + 2);
        for (std::size_t i = 0; i < ring.size(); ++i) {
            next.push_back(ring[i]);
            if (ring[i] == oi32) {
                for (std::uint32_t hv : hole_ring) next.push_back(hv);
                next.push_back(oi32);  // 桥：回到外环
            }
        }
        ring = std::move(next);
    }

    // ring 是合并后的多边形索引链，但耳切需要与之对应的点序：直接构造点表。
    std::vector<Vec2> poly;
    poly.reserve(ring.size());
    for (std::uint32_t i : ring) poly.push_back(merged[i]);
    return triangulate_polygon(poly);
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_TRIANGULATE_HPP
