// interp_scattered.hpp —— 散点插值（IDW / 径向基），header-only

//
// 一维/网格插值在 interp_1d / interp_2d；这里是**无拓扑**的散点数据：
// 只给一堆 (x, y) 和对应的标量值，没有网格、没有连通关系。
//
// 两种方法的分工（5.7 默认实现唯一）：
//   - IdwModel（默认）：反距离加权 / Modified Shepard。局部、不需求解线性方程组、
//     绝不外插到离谱值（权重恒为非负且归一）；代价是极值点附近被"抹平"。
//   - RbfModel：径向基全局插值。过数据点、光滑，但需要解 N×N 稠密方程，
//     N 上千后 O(N³) 不可接受；核参数 epsilon 选错会病态。
//
// 失败形态：
//   - 样本为空或 points/values 长度不一致：ok() == false，operator() 返回 NaN；
//   - RBF 方程奇异（重复点、核参数极端）：make_rbf 返回 ok() == false 的模型；
//   - 查询点恰为样本点：IDW 直接返回该样本值（不做 0/0）。
#ifndef TERMCHART_MATH_INTERPOLATE_INTERP_SCATTERED_HPP
#define TERMCHART_MATH_INTERPOLATE_INTERP_SCATTERED_HPP

#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <utility>
#include <vector>

#include "termchart/math/matrix/matrix_solve.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::interpolate {

using Vec2 = vec::Vec2;

namespace detail {

[[nodiscard]] inline double scatter_distance2(const Vec2& a, const Vec2& b) noexcept {
    const double dx = a[0] - b[0];
    const double dy = a[1] - b[1];
    return dx * dx + dy * dy;
}

[[nodiscard]] inline constexpr double quiet_nan() noexcept {
    return std::numeric_limits<double>::quiet_NaN();
}

}  // namespace detail

// ---------------------------------------------------------------- IDW / Shepard

struct IdwModel {
    std::vector<Vec2> points;
    std::vector<double> values;
    double power = 2.0;       ///< 权重指数 p：w = 1 / d^p（内部按 (d² + s²)^(p/2) 算）
    double smoothing = 0.0;   ///< 平滑半径 s：s>0 时样本点附近不再奇异，也顺带抗噪
    double radius = 0.0;      ///< >0 时只用半径内的样本（Modified Shepard 局部化）

    [[nodiscard]] bool ok() const noexcept {
        return !points.empty() && points.size() == values.size() && power > 0.0;
    }

    [[nodiscard]] double operator()(const Vec2& q) const noexcept {
        if (!ok()) return detail::quiet_nan();
        const double s2 = smoothing * smoothing;
        const double r2 = radius * radius;
        double num = 0.0;
        double den = 0.0;
        double nearest_d2 = std::numeric_limits<double>::infinity();
        double nearest_value = detail::quiet_nan();
        for (std::size_t i = 0; i < points.size(); ++i) {
            const double d2 = detail::scatter_distance2(points[i], q);
            if (d2 < nearest_d2) {
                nearest_d2 = d2;
                nearest_value = values[i];
            }
            if (d2 <= s2) return values[i];  // 落在平滑半径内：直接取该样本值
            if (radius > 0.0 && d2 > r2) continue;
            const double w = 1.0 / std::pow(d2 + s2, 0.5 * power);
            num += w * values[i];
            den += w;
        }
        if (den == 0.0) return nearest_value;  // 半径内没有样本：退到最近样本（文档化行为）
        return num / den;
    }

    [[nodiscard]] double operator()(double x, double y) const noexcept {
        return (*this)(Vec2{x, y});
    }
};

[[nodiscard]] inline IdwModel make_idw(std::vector<Vec2> points, std::vector<double> values,
                                       double power = 2.0, double smoothing = 0.0,
                                       double radius = 0.0) {
    IdwModel model;
    model.points = std::move(points);
    model.values = std::move(values);
    model.power = power;
    model.smoothing = smoothing;
    model.radius = radius;
    return model;
}

// ---------------------------------------------------------------- RBF

enum class RbfKernel {
    thin_plate,             ///< r² log r（需再加 1 正则项，原点处极限为 0）
    gaussian,               ///< exp(-(εr)²)
    multiquadric,           ///< sqrt(1 + (εr)²)
    inverse_multiquadric,   ///< 1 / sqrt(1 + (εr)²)
    linear,                 ///< r
};

/// 核函数求值。r 为欧氏距离，epsilon 为形状参数（thin_plate / linear 忽略它）。
[[nodiscard]] inline double rbf_eval(RbfKernel kernel, double r, double epsilon) noexcept {
    const double er = epsilon * r;
    switch (kernel) {
        case RbfKernel::thin_plate:
            return r > 0.0 ? r * r * std::log(r) : 0.0;
        case RbfKernel::gaussian:
            return std::exp(-(er * er));
        case RbfKernel::multiquadric:
            return std::sqrt(1.0 + er * er);
        case RbfKernel::inverse_multiquadric:
            return 1.0 / std::sqrt(1.0 + er * er);
        case RbfKernel::linear:
            return r;
    }
    return 0.0;
}

struct RbfModel {
    std::vector<Vec2> points;
    std::vector<double> weights;
    RbfKernel kernel = RbfKernel::thin_plate;
    double epsilon = 1.0;
    bool solved = false;

    [[nodiscard]] bool ok() const noexcept { return solved && !points.empty(); }

    [[nodiscard]] double operator()(const Vec2& q) const noexcept {
        if (!ok()) return detail::quiet_nan();
        double sum = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i) {
            const double r = std::sqrt(detail::scatter_distance2(points[i], q));
            sum += weights[i] * rbf_eval(kernel, r, epsilon);
        }
        return sum;
    }

    [[nodiscard]] double operator()(double x, double y) const noexcept {
        return (*this)(Vec2{x, y});
    }
};

/// 解 RBF 方程组 A w = values。A_ij = φ(‖p_i − p_j‖)，thin_plate 额外加 1e-10 正则
/// （φ(0)=0 时纯 thin plate 矩阵常数值向量落在零空间，不加正则会直接奇异）。
[[nodiscard]] inline RbfModel make_rbf(const std::vector<Vec2>& points,
                                       std::span<const double> values,
                                       RbfKernel kernel = RbfKernel::thin_plate,
                                       double epsilon = 1.0) {
    RbfModel model;
    model.points = points;
    model.kernel = kernel;
    model.epsilon = epsilon;
    const std::size_t n = points.size();
    if (n == 0 || values.size() != n) return model;

    std::vector<double> a(n * n, 0.0);
    const double regularization = (kernel == RbfKernel::thin_plate) ? 1e-10 : 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        a[i * n + i] = rbf_eval(kernel, 0.0, epsilon) + regularization;
        for (std::size_t j = i + 1; j < n; ++j) {
            const double r = std::sqrt(detail::scatter_distance2(points[i], points[j]));
            const double value = rbf_eval(kernel, r, epsilon);
            a[i * n + j] = value;
            a[j * n + i] = value;
        }
    }

    const matrix::LuFactors factors = matrix::lu_decompose(a, n);
    if (!factors.ok) return model;
    model.weights.assign(n, 0.0);
    if (!matrix::lu_solve(factors, values, model.weights)) return model;
    model.solved = true;
    return model;
}

}  // namespace termchart::math::interpolate

#endif  // TERMCHART_MATH_INTERPOLATE_INTERP_SCATTERED_HPP
