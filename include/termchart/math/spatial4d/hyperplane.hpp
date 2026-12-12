// hyperplane.hpp —— 4D 超平面（3 维仿射子空间）（header-only）
//
// 4D 里的"平面"是 3 维超平面，由 单位法向量 + 偏移量 描述：n·p = offset。
// 四点确定一个超平面，法向量是三条边向量的 4D 叉积（3×3 余子式展开）。
// 退化判据必须用 |n| 而不是行列式符号：四点共面时叉积的模趋零，符号毫无意义。
#ifndef TERMCHART_MATH_SPATIAL4D_HYPERPLANE_HPP
#define TERMCHART_MATH_SPATIAL4D_HYPERPLANE_HPP

#include <cmath>
#include <vector>

#include "termchart/math/spatial4d/bounds4.hpp"
#include "termchart/math/spatial4d/cross4.hpp"

namespace termchart::math::spatial4d {

struct Hyperplane4 {
    Vec4 normal{0.0, 0.0, 0.0, 1.0};  // 单位法向量
    double offset = 0.0;              // n·p = offset
};

[[nodiscard]] inline Hyperplane4 hyperplane_from_point_normal(const Vec4& p, const Vec4& n) noexcept {
    Hyperplane4 out;
    const double len = n.length();
    if (!(len > 1e-12)) return out;
    out.normal = n * (1.0 / len);
    out.offset = out.normal[0] * p[0] + out.normal[1] * p[1] + out.normal[2] * p[2] + out.normal[3] * p[3];
    return out;
}

// 过四点的超平面：三条独立边做 4D 叉积得法向，再按 |a−origin| 定偏移。
// 法向的取反约定（首个非零分量为正）在 cross4.hpp 的 canonical_normal4 里统一，
// 保证同一张平面换点顺序后 (n, offset) 不变。
[[nodiscard]] inline bool hyperplane_from_points(const Vec4& a, const Vec4& b, const Vec4& c,
                                                const Vec4& d, Hyperplane4& out) noexcept {
    Vec4 unit{};
    if (!normal4_from_edges(b - a, c - a, d - a, unit)) return false;  // 四点共面/退化
    out.normal = unit;
    out.offset = out.normal[0] * a[0] + out.normal[1] * a[1] + out.normal[2] * a[2] + out.normal[3] * a[3];
    return true;
}

[[nodiscard]] inline double hyperplane_signed_distance(const Hyperplane4& h, const Vec4& p) noexcept {
    double acc = -h.offset;
    for (std::size_t i = 0; i < 4; ++i) acc += h.normal[i] * p[i];
    return acc;
}

// 到超平面的最近点：p − d·n（n 已单位化，所以 d 就是距离）。
[[nodiscard]] inline Vec4 hyperplane_project(const Hyperplane4& h, const Vec4& p) noexcept {
    const double d = hyperplane_signed_distance(h, p);
    return Vec4{p[0] - d * h.normal[0], p[1] - d * h.normal[1], p[2] - d * h.normal[2],
                p[3] - d * h.normal[3]};
}

// 线段与超平面的交点参数 t ∈ [0,1]；两端同侧返回 false（不相交）。
[[nodiscard]] inline bool hyperplane_intersect_segment(const Hyperplane4& h, const Vec4& a, const Vec4& b,
                                                     double& t) noexcept {
    const double da = hyperplane_signed_distance(h, a);
    const double db = hyperplane_signed_distance(h, b);
    if ((da > 0.0 && db > 0.0) || (da < 0.0 && db < 0.0)) return false;
    const double denom = da - db;
    t = (std::fabs(denom) > 1e-300) ? da / denom : 0.0;
    return t >= 0.0 && t <= 1.0;
}

// 超平面内的正交归一基（3 个向量）：用 Gram-Schmidt 把标准基投影下去。
// 4D 里画截面/做 3D 化都要它。
[[nodiscard]] inline int hyperplane_basis(const Hyperplane4& h, Vec4 basis[3]) noexcept {
    int found = 0;
    for (int k = 0; k < 4 && found < 3; ++k) {
        Vec4 v{};
        v[static_cast<std::size_t>(k)] = 1.0;
        // 去掉法向分量
        const double dn = v[0] * h.normal[0] + v[1] * h.normal[1] + v[2] * h.normal[2] + v[3] * h.normal[3];
        v = v - h.normal * dn;
        for (int f = 0; f < found; ++f) v = v - basis[f] * basis[f].dot(v);
        const double len = v.length();
        if (!(len > 1e-6)) continue;
        basis[found] = v * (1.0 / len);
        ++found;
    }
    return found;
}

// 凸多胞体（点集 + 面）被半空间 n·p ≤ offset 裁剪后的点集。
// 只裁点集（不重建面），够 slice / 体素化用。
[[nodiscard]] inline std::vector<Vec4> hyperplane_clip_points(const Hyperplane4& h,
                                                             const std::vector<Vec4>& points) noexcept {
    std::vector<Vec4> out;
    out.reserve(points.size());
    for (const Vec4& p : points) {
        if (hyperplane_signed_distance(h, p) <= 0.0) out.push_back(p);
    }
    return out;
}

}  // namespace termchart::math::spatial4d

#endif  // TERMCHART_MATH_SPATIAL4D_HYPERPLANE_HPP
