// slice4.hpp —— 4D 线框的超平面切片（header-only）
//
// 4D 形体的"截面"是 3D 的，但终端上看 4D 最省事的表达是：把每条边与切片超平面的
// 交点挑出来，连成一圈/一团点。这里只做前半段——**求交点集**，且只承认两类点：
//   1. 边跨过超平面（两端异侧）→ 一个交点；
//   2. 端点本身贴在超平面上（|d| ≤ eps）→ 该端点。
// 交点集是"形"的来源：想画成线框就按边顺序连，想画点云就逐点打点；排序/成环涉及
// 面上相邻关系，等真有消费者再加，不在这里猜。
//
// 落在超平面内的整条边会贡献两个端点，语义上正确（这条边属于截面）。
#ifndef TERMCHART_MATH_SPATIAL4D_SLICE4_HPP
#define TERMCHART_MATH_SPATIAL4D_SLICE4_HPP

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "termchart/math/spatial4d/hyperplane.hpp"
#include "termchart/math/spatial4d/polytope4.hpp"

namespace termchart::math::spatial4d {

// 线框被超平面切片 → 切片上的点集（已去重，顺序为"边遍历顺序"，不保证成环）。
// eps 同时用于「贴平面判据」和「点重复判据」（判据尺度一致，避免两套阈值打架）。
[[nodiscard]] inline std::vector<Vec4> slice_wire4(const std::vector<Vec4>& verts,
                                                   const std::vector<Edge4>& edges,
                                                   const Hyperplane4& h, double eps = 1e-9) {
    std::vector<Vec4> out;
    if (!(eps > 0.0)) eps = 1e-9;

    const auto push_unique = [&out, eps](const Vec4& p) {
        for (const Vec4& q : out) {
            double d2 = 0.0;
            for (int k = 0; k < 4; ++k) {
                const double d = q[static_cast<std::size_t>(k)] - p[static_cast<std::size_t>(k)];
                d2 += d * d;
            }
            if (d2 <= eps * eps) return;
        }
        out.push_back(p);
    };

    for (const Edge4& e : edges) {
        if (e.first >= verts.size() || e.second >= verts.size()) continue;
        const Vec4& a = verts[e.first];
        const Vec4& b = verts[e.second];
        const double da = hyperplane_signed_distance(h, a);
        const double db = hyperplane_signed_distance(h, b);
        if (std::fabs(da) <= eps) {
            push_unique(a);
            continue;
        }
        if (std::fabs(db) <= eps) {
            push_unique(b);
            continue;
        }
        if (da * db < 0.0) {
            const double t = da / (da - db);  // 两端异侧 ⇒ da−db 与 da 同号，分母不为 0
            push_unique(Vec4{a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t,
                             a[2] + (b[2] - a[2]) * t, a[3] + (b[3] - a[3]) * t});
        }
    }
    return out;
}

// 按坐标轴切片：超平面 x_axis = value。axis 越界返回空集（不抛异常）。
[[nodiscard]] inline std::vector<Vec4> slice_axis4(const std::vector<Vec4>& verts,
                                                   const std::vector<Edge4>& edges, int axis,
                                                   double value, double eps = 1e-9) {
    if (axis < 0 || axis > 3) return {};
    Hyperplane4 h{};
    Vec4 n{0.0, 0.0, 0.0, 0.0};
    n[static_cast<std::size_t>(axis)] = 1.0;
    h.normal = n;  // 已是单位向量，符号按 canonical（首个非零为正）——切片点集与符号无关
    h.offset = value;
    return slice_wire4(verts, edges, h, eps);
}

// 便捷重载：直接对一个多胞体切片。
[[nodiscard]] inline std::vector<Vec4> slice_polytope4(const Polytope4& p, const Hyperplane4& h,
                                                       double eps = 1e-9) {
    return slice_wire4(p.vertices, p.edges, h, eps);
}

[[nodiscard]] inline std::vector<Vec4> slice_polytope_axis4(const Polytope4& p, int axis,
                                                           double value, double eps = 1e-9) {
    return slice_axis4(p.vertices, p.edges, axis, value, eps);
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_SLICE4_HPP
