// math/shape/bezier_fit.hpp —— 采样点拟合三次贝塞尔（Schneider 算法，header-only）
//
// 与"插值"不同：拟合不要求曲线穿过每个采样点，只要求最大偏差 <= max_error。
// 步骤：弦长参数化 → 最小二乘解两个切线长度 → 牛顿法重新参数化 → 在最大误差处
// 二分 → 递归。递归深度有硬上限，超限时直接接受当前段（宁可误差略大，不无限递归）。
//
// 失败形态：点数 < 2 返回空；max_error <= 0 时按 0 处理（仍会递归到深度上限）。
#ifndef TERMCHART_MATH_SHAPE_BEZIER_FIT_HPP
#define TERMCHART_MATH_SHAPE_BEZIER_FIT_HPP

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::shape {

using Vec2 = vec::Vec2;

struct CubicBezier {
    Vec2 p0{};
    Vec2 p1{};
    Vec2 p2{};
    Vec2 p3{};

    [[nodiscard]] Vec2 at(double t) const noexcept {
        const double u = 1.0 - t;
        return p0 * (u * u * u) + p1 * (3.0 * u * u * t) + p2 * (3.0 * u * t * t) +
               p3 * (t * t * t);
    }

    [[nodiscard]] Vec2 derivative(double t) const noexcept {
        const double u = 1.0 - t;
        return (p1 - p0) * (3.0 * u * u) + (p2 - p1) * (6.0 * u * t) + (p3 - p2) * (3.0 * t * t);
    }
};

namespace detail {

[[nodiscard]] inline Vec2 bezier_second_derivative(const CubicBezier& c, double t) noexcept {
    return (c.p2 - c.p1 * 2.0 + c.p0) * (6.0 * (1.0 - t)) + (c.p3 - c.p2 * 2.0 + c.p1) * (6.0 * t);
}

[[nodiscard]] inline std::vector<double> chord_length_parameters(std::span<const Vec2> points) {
    std::vector<double> u(points.size(), 0.0);
    for (std::size_t i = 1; i < points.size(); ++i) {
        u[i] = u[i - 1] + (points[i] - points[i - 1]).length();
    }
    const double total = u.back();
    if (total > 0.0) {
        for (double& value : u) value /= total;
    }
    return u;
}

// 固定端点与切线方向，最小二乘解两个切线的长度。
[[nodiscard]] inline CubicBezier generate_bezier(std::span<const Vec2> points,
                                                 std::span<const double> u,
                                                 const Vec2& left_tangent,
                                                 const Vec2& right_tangent) {
    const Vec2 p0 = points.front();
    const Vec2 p3 = points.back();
    double c00 = 0.0;
    double c01 = 0.0;
    double c11 = 0.0;
    double x0 = 0.0;
    double x1 = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double t = u[i];
        const double s = 1.0 - t;
        const double b0 = s * s * s;
        const double b1 = 3.0 * t * s * s;
        const double b2 = 3.0 * t * t * s;
        const double b3 = t * t * t;
        const Vec2 a0 = left_tangent * b1;
        const Vec2 a1 = right_tangent * b2;
        c00 += a0.dot(a0);
        c01 += a0.dot(a1);
        c11 += a1.dot(a1);
        const Vec2 tmp = points[i] - (p0 * (b0 + b1) + p3 * (b2 + b3));
        x0 += a0.dot(tmp);
        x1 += a1.dot(tmp);
    }
    const double chord = (p3 - p0).length();
    const double fallback = chord > 0.0 ? chord / 3.0 : 0.0;
    const double det = c00 * c11 - c01 * c01;
    double alpha_l = fallback;
    double alpha_r = fallback;
    if (std::abs(det) > 1e-12) {
        alpha_l = (x0 * c11 - x1 * c01) / det;
        alpha_r = (c00 * x1 - c01 * x0) / det;
    }
    if (!(alpha_l > 1e-6) || !(alpha_r > 1e-6) || !std::isfinite(alpha_l) ||
        !std::isfinite(alpha_r)) {
        alpha_l = fallback;
        alpha_r = fallback;
    }
    CubicBezier curve;
    curve.p0 = p0;
    curve.p3 = p3;
    curve.p1 = p0 + left_tangent * alpha_l;
    curve.p2 = p3 + right_tangent * alpha_r;
    return curve;
}

// 牛顿法把参数拉回"曲线上离采样点最近"的位置。
[[nodiscard]] inline double reparameterize(const CubicBezier& curve, const Vec2& point,
                                           double u) noexcept {
    const Vec2 q = curve.at(u) - point;
    const Vec2 q1 = curve.derivative(u);
    const Vec2 q2 = bezier_second_derivative(curve, u);
    const double denominator = q1.dot(q1) + q.dot(q2);
    if (std::abs(denominator) < 1e-12) return u;
    double next = u - q.dot(q1) / denominator;
    if (!(next > 0.0)) next = 0.0;
    if (next > 1.0) next = 1.0;
    return next;
}

// 返回最大误差，并通过 split_index 给出"最坏点"下标。
[[nodiscard]] inline double max_error(std::span<const Vec2> points, std::span<const double> u,
                                      const CubicBezier& curve, std::size_t& split_index) {
    double worst = 0.0;
    split_index = points.size() / 2;
    for (std::size_t i = 1; i + 1 < points.size(); ++i) {
        const double d = (curve.at(u[i]) - points[i]).length();
        if (d >= worst) {
            worst = d;
            split_index = i;
        }
    }
    return worst;
}

inline void fit_recursive(std::span<const Vec2> points, const Vec2& left_tangent,
                          const Vec2& right_tangent, double error, int depth,
                          std::vector<CubicBezier>& out) {
    const std::size_t n = points.size();
    if (n == 2) {
        const double dist = (points[1] - points[0]).length() / 3.0;
        CubicBezier curve;
        curve.p0 = points[0];
        curve.p1 = points[0] + left_tangent * dist;
        curve.p2 = points[1] + right_tangent * dist;
        curve.p3 = points[1];
        out.push_back(curve);
        return;
    }

    std::vector<double> u = chord_length_parameters(points);
    CubicBezier curve = generate_bezier(points, u, left_tangent, right_tangent);
    std::size_t split_index = 0;
    double worst = max_error(points, u, curve, split_index);

    if (worst <= error || depth >= 24) {
        out.push_back(curve);
        return;
    }

    // 最多 4 轮牛顿重参数化，误差达标就提前收手。
    for (int round = 0; round < 4 && worst > error; ++round) {
        for (std::size_t i = 1; i + 1 < n; ++i) u[i] = reparameterize(curve, points[i], u[i]);
        curve = generate_bezier(points, u, left_tangent, right_tangent);
        worst = max_error(points, u, curve, split_index);
    }
    if (worst <= error || split_index == 0 || split_index + 1 >= n) {
        out.push_back(curve);
        return;
    }

    Vec2 center_tangent = points[split_index - 1] - points[split_index + 1];
    if (center_tangent.dot(center_tangent) > 0.0) {
        center_tangent = center_tangent.normalized();
    } else {
        center_tangent = left_tangent;
    }
    fit_recursive(points.first(split_index + 1), left_tangent, center_tangent, error, depth + 1,
                  out);
    fit_recursive(points.subspan(split_index), center_tangent * -1.0, right_tangent, error,
                  depth + 1, out);
}

}  // namespace detail

// 把一串采样点拟合成若干段三次贝塞尔；段与段首尾相接。
[[nodiscard]] inline std::vector<CubicBezier> fit_cubic_chain(std::span<const Vec2> points,
                                                             double max_deviation = 0.5) {
    std::vector<CubicBezier> out;
    if (points.size() < 2) return out;
    const double error = max_deviation > 0.0 ? max_deviation : 0.0;

    Vec2 left = points[1] - points[0];
    Vec2 right = points[points.size() - 2] - points.back();
    left = left.dot(left) > 0.0 ? left.normalized() : Vec2{1.0, 0.0};
    right = right.dot(right) > 0.0 ? right.normalized() : Vec2{-1.0, 0.0};
    detail::fit_recursive(points, left, right, error, 0, out);
    return out;
}

}  // namespace termchart::math::shape

#endif  // TERMCHART_MATH_SHAPE_BEZIER_FIT_HPP
