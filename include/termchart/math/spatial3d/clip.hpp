// clip.hpp —— Sutherland–Hodgman 多边形裁剪 + Liang–Barsky 线段裁剪（header-only）
//
// 3D 多边形裁剪按**半空间**做（可以裁到视锥任一平面、也可以裁到用户切面）；
// 2D 线段裁剪只裁矩形（终端画布就是矩形），用 Liang–Barsky 一次算完参数区间。
#ifndef TERMCHART_MATH_SPATIAL3D_CLIP_HPP
#define TERMCHART_MATH_SPATIAL3D_CLIP_HPP

#include <cmath>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/frustum.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

// 保留 plane.signed_distance >= 0 的一侧。退化输入（<3 顶点）返回空。
[[nodiscard]] inline std::vector<Vec3> clip_polygon(std::span<const Vec3> polygon,
                                                    const Plane3& plane, double eps = 1e-12) {
    std::vector<Vec3> out;
    if (polygon.size() < 3) return out;
    out.reserve(polygon.size() + 1);
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec3& cur = polygon[i];
        const Vec3& nxt = polygon[(i + 1) % polygon.size()];
        const double d_cur = plane.signed_distance(cur);
        const double d_nxt = plane.signed_distance(nxt);
        const bool cur_in = d_cur >= -eps;
        const bool nxt_in = d_nxt >= -eps;
        if (cur_in) out.push_back(cur);
        if (cur_in != nxt_in) {
            const double denom = d_cur - d_nxt;
            if (std::fabs(denom) > eps) {
                const double t = d_cur / denom;
                out.push_back(cur + (nxt - cur) * t);
            }
        }
    }
    return out;
}

// 依次裁到多个平面（视锥 6 面 / 用户多个切面）。
[[nodiscard]] inline std::vector<Vec3> clip_polygon_against(std::span<const Vec3> polygon,
                                                            const Frustum& frustum, double eps = 1e-12) {
    std::vector<Vec3> poly(polygon.begin(), polygon.end());
    for (const Plane3& pl : frustum.planes) {
        if (poly.size() < 3) return {};
        poly = clip_polygon(poly, pl, eps);
    }
    return poly;
}

// 2D 矩形裁剪（半开区间 [x0,x1)×[y0,y1) 的闭包）：
// 返回是否与矩形相交，并把参数区间写回 t0/t1（沿 a→b 的比例）。
// 线段完全在外返回 false 且不修改 t0/t1。
[[nodiscard]] inline bool clip_segment_2d(double ax, double ay, double bx, double by, double x0, double y0,
                                          double x1, double y1, double& t0, double& t1) noexcept {
    double lo = 0.0;
    double hi = 1.0;
    const double dx = bx - ax;
    const double dy = by - ay;
    const double p[4] = {-dx, dx, -dy, dy};
    const double q[4] = {ax - x0, x1 - ax, ay - y0, y1 - ay};
    for (int i = 0; i < 4; ++i) {
        if (p[i] == 0.0) {
            if (q[i] < 0.0) return false;  // 平行且在边界外
            continue;
        }
        const double r = q[i] / p[i];
        if (p[i] < 0.0) {
            if (r > hi) return false;
            if (r > lo) lo = r;
        } else {
            if (r < lo) return false;
            if (r < hi) hi = r;
        }
    }
    t0 = lo;
    t1 = hi;
    return true;
}

// 3D 线段裁剪：保留 plane 内侧部分，写回裁剪后的端点。
[[nodiscard]] inline bool clip_segment(std::pair<Vec3, Vec3>& seg, const Plane3& plane,
                                       double eps = 1e-12) noexcept {
    const double d0 = plane.signed_distance(seg.first);
    const double d1 = plane.signed_distance(seg.second);
    if (d0 >= -eps && d1 >= -eps) return true;   // 全在内
    if (d0 < -eps && d1 < -eps) return false;    // 全在外
    const double denom = d0 - d1;
    if (std::fabs(denom) < eps) return false;
    const double t = d0 / denom;
    const Vec3 hit = seg.first + (seg.second - seg.first) * t;
    if (d0 < 0.0) {
        seg.first = hit;
    } else {
        seg.second = hit;
    }
    return true;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_CLIP_HPP
