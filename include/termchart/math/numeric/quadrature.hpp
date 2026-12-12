// math/numeric/quadrature.hpp —— Gauss-Legendre / 自适应 Simpson / 四面体质量属性（header-only）
//
// 为什么节点现场算而不是查表：结构文档 5.8 要求"需要的表必须由生成器产出"。这里
// 用 Legendre 递推 + 牛顿迭代现算节点，结果是确定性的、无表可漂，也就不需要生成器。
// 阶数上限 64（更高阶的舍入误差反而变大，且 64 点已覆盖本库所有需求）。
//
// 面积 / 质心不在这里重复实现：二维多边形走 geom/polygon.hpp 的 area / centroid
// （结构文档 5.7：已有实现只做替换，不新增第二份）。
#ifndef TERMCHART_MATH_NUMERIC_QUADRATURE_HPP
#define TERMCHART_MATH_NUMERIC_QUADRATURE_HPP

#include "termchart/math/vec/vec3.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

namespace termchart::math::numeric {

namespace detail {

inline constexpr double kPi = 3.14159265358979323846;

// 计算第 i 个 Legendre 根（i 从 1 开始）与对应权重：P_n(x) 的牛顿迭代。
inline void legendre_node(int order, int i, double& node, double& weight) noexcept {
    double x = std::cos(kPi * (static_cast<double>(i) - 0.25) / (static_cast<double>(order) + 0.5));
    for (int it = 0; it < 100; ++it) {
        double p0 = 1.0;
        double p1 = x;
        for (int k = 2; k <= order; ++k) {
            const double p2 = ((2.0 * k - 1.0) * x * p1 - (k - 1.0) * p0) / static_cast<double>(k);
            p0 = p1;
            p1 = p2;
        }
        const double dp = static_cast<double>(order) * (x * p1 - p0) / (x * x - 1.0);
        const double dx = p1 / dp;
        x -= dx;
        if (std::abs(dx) < 1e-15) break;
    }
    double p0 = 1.0;
    double p1 = x;
    for (int k = 2; k <= order; ++k) {
        const double p2 = ((2.0 * k - 1.0) * x * p1 - (k - 1.0) * p0) / static_cast<double>(k);
        p0 = p1;
        p1 = p2;
    }
    const double dp = static_cast<double>(order) * (x * p1 - p0) / (x * x - 1.0);
    node = x;
    weight = 2.0 / ((1.0 - x * x) * dp * dp);
}

inline auto cross3(const vec::Vec3& a, const vec::Vec3& b) noexcept -> vec::Vec3 {
    return vec::Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

}  // namespace detail

// n 点 Gauss-Legendre：2n-1 次以下多项式精确（光滑被积函数默认选它）。
template <class F>
[[nodiscard]] double gauss_legendre(F&& f, double a, double b, int order = 5) {
    if (order < 1) return 0.0;
    if (order > 64) order = 64;
    const double mid = 0.5 * (a + b);
    const double half = 0.5 * (b - a);
    double acc = 0.0;
    for (int i = 1; i <= (order + 1) / 2; ++i) {
        double node = 0.0;
        double weight = 0.0;
        detail::legendre_node(order, i, node, weight);
        acc += weight * f(mid + half * node);
        if (i - 1 != order - i) acc += weight * f(mid - half * node);  // 奇阶中心点只算一次
    }
    return acc * half;
}

namespace detail {

[[nodiscard]] inline double simpson_rule(double a, double b, double fa, double fm, double fb) {
    return (b - a) / 6.0 * (fa + 4.0 * fm + fb);
}

template <class F>
[[nodiscard]] double adaptive_simpson_rec(F& f, double a, double b, double fa, double fm, double fb,
                                          double whole, double tol, int depth) {
    const double m = 0.5 * (a + b);
    const double lm = 0.5 * (a + m);
    const double rm = 0.5 * (m + b);
    const double flm = f(lm);
    const double frm = f(rm);
    const double left = simpson_rule(a, m, fa, flm, fm);
    const double right = simpson_rule(m, b, fm, frm, fb);
    const double delta = left + right - whole;
    if (depth <= 0 || std::abs(delta) <= 15.0 * tol) return left + right + delta / 15.0;
    return adaptive_simpson_rec(f, a, m, fa, flm, fm, left, tol * 0.5, depth - 1) +
           adaptive_simpson_rec(f, m, b, fm, frm, fb, right, tol * 0.5, depth - 1);
}

}  // namespace detail

// 自适应 Simpson：不光滑（含拐点/尖峰）的被积函数用它。max_depth 限制递归深度。
template <class F>
[[nodiscard]] double adaptive_simpson(F&& f, double a, double b, double tol = 1e-9, int max_depth = 20) {
    auto& g = f;
    const double fa = g(a);
    const double fb = g(b);
    const double fm = g(0.5 * (a + b));
    const double whole = detail::simpson_rule(a, b, fa, fm, fb);
    return detail::adaptive_simpson_rec(g, a, b, fa, fm, fb, whole, tol, max_depth);
}

// 有符号四面体六倍体积：det[b-a, c-a, d-a]。
[[nodiscard]] inline double tetra_six_volume(const vec::Vec3& a, const vec::Vec3& b, const vec::Vec3& c,
                                             const vec::Vec3& d) noexcept {
    const vec::Vec3 u = b - a;
    const vec::Vec3 v = c - a;
    const vec::Vec3 w = d - a;
    return u.dot(detail::cross3(v, w));
}

[[nodiscard]] inline double tetra_volume(const vec::Vec3& a, const vec::Vec3& b, const vec::Vec3& c,
                                         const vec::Vec3& d) noexcept {
    return tetra_six_volume(a, b, c, d) / 6.0;
}

struct MassProperties {
    double volume = 0.0;
    vec::Vec3 centroid{};
};

// 四面体网格的质量属性：输入顶点表 + 每 4 个下标一组。下标越界或长度非 4 的倍数
// 返回 false 且不改 out（8.4）。
[[nodiscard]] inline bool volume_and_centroid(std::span<const vec::Vec3> vertices,
                                              std::span<const std::uint32_t> tetra_indices,
                                              MassProperties& out) noexcept {
    if (vertices.empty() || tetra_indices.empty() || tetra_indices.size() % 4 != 0) return false;
    for (const std::uint32_t idx : tetra_indices) {
        if (idx >= vertices.size()) return false;
    }

    double total = 0.0;
    vec::Vec3 weighted{};
    for (std::size_t t = 0; t < tetra_indices.size(); t += 4) {
        const vec::Vec3& a = vertices[tetra_indices[t]];
        const vec::Vec3& b = vertices[tetra_indices[t + 1]];
        const vec::Vec3& c = vertices[tetra_indices[t + 2]];
        const vec::Vec3& d = vertices[tetra_indices[t + 3]];
        const double vol = tetra_six_volume(a, b, c, d) / 6.0;
        total += vol;
        weighted += (a + b + c + d) * (vol * 0.25);
    }
    if (total == 0.0 || !std::isfinite(total)) return false;

    out.volume = total;
    out.centroid = weighted / total;
    return true;
}

}  // namespace termchart::math::numeric

#endif  // TERMCHART_MATH_NUMERIC_QUADRATURE_HPP
