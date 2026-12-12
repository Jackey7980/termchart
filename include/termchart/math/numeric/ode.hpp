// math/numeric/ode.hpp —— 显式 Euler / 中点 / RK4 / Dormand-Prince 自适应 / Verlet（header-only）
//
// 派生函数签名统一为 `void f(double t, std::span<const double> y, std::span<double> dydt)`：
// 状态是**扁平 double 缓冲**（与 StridedSpan 的连续视图一致），不做向量泛型——
// 泛型会让每个算子重复实例化，而这里的调用方只有动画与物理积分。
//
// 工作区对象（Rk4Workspace / Rk45Workspace）是刻意的：热循环里每步 new 一次
// std::vector 在小维度上比积分本身还贵。size 变了才重新分配。
#ifndef TERMCHART_MATH_NUMERIC_ODE_HPP
#define TERMCHART_MATH_NUMERIC_ODE_HPP

#include "termchart/math/vec/vec3.hpp"

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

namespace termchart::math::numeric {

struct Rk4Workspace {
    explicit Rk4Workspace(std::size_t n = 0) : k1(n), k2(n), k3(n), k4(n), tmp(n) {}

    [[nodiscard]] std::size_t size() const noexcept { return k1.size(); }

    void resize(std::size_t n) {
        if (k1.size() == n) return;
        k1.resize(n);
        k2.resize(n);
        k3.resize(n);
        k4.resize(n);
        tmp.resize(n);
    }

    std::vector<double> k1;
    std::vector<double> k2;
    std::vector<double> k3;
    std::vector<double> k4;
    std::vector<double> tmp;
};

// 经典四阶 Runge-Kutta 单步：out = y + h*(k1 + 2k2 + 2k3 + k4)/6。
template <class F>
[[nodiscard]] bool rk4_step(F&& f, Rk4Workspace& ws, double t, std::span<const double> y, double h,
                            std::span<double> out) {
    const std::size_t n = y.size();
    if (n == 0 || out.size() < n) return false;
    ws.resize(n);
    auto& g = f;
    auto& k1 = ws.k1;
    auto& k2 = ws.k2;
    auto& k3 = ws.k3;
    auto& k4 = ws.k4;
    auto& tmp = ws.tmp;

    g(t, y, k1);
    for (std::size_t i = 0; i < n; ++i) tmp[i] = y[i] + 0.5 * h * k1[i];
    g(t + 0.5 * h, tmp, k2);
    for (std::size_t i = 0; i < n; ++i) tmp[i] = y[i] + 0.5 * h * k2[i];
    g(t + 0.5 * h, tmp, k3);
    for (std::size_t i = 0; i < n; ++i) tmp[i] = y[i] + h * k3[i];
    g(t + h, tmp, k4);
    for (std::size_t i = 0; i < n; ++i) {
        out[i] = y[i] + h / 6.0 * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
    return true;
}

// 显式 Euler 单步（只在教学 / 一阶近似里用）。
template <class F>
[[nodiscard]] bool euler_step(F&& f, double t, std::span<const double> y, double h,
                             std::span<double> out) {
    const std::size_t n = y.size();
    if (n == 0 || out.size() < n) return false;
    std::vector<double> k(n);
    f(t, y, k);
    for (std::size_t i = 0; i < n; ++i) out[i] = y[i] + h * k[i];
    return true;
}

// 中点法（二阶）。
template <class F>
[[nodiscard]] bool midpoint_step(F&& f, double t, std::span<const double> y, double h,
                                std::span<double> out) {
    const std::size_t n = y.size();
    if (n == 0 || out.size() < n) return false;
    std::vector<double> k1(n), k2(n), tmp(n);
    f(t, y, k1);
    for (std::size_t i = 0; i < n; ++i) tmp[i] = y[i] + 0.5 * h * k1[i];
    f(t + 0.5 * h, tmp, k2);
    for (std::size_t i = 0; i < n; ++i) out[i] = y[i] + h * k2[i];
    return true;
}

struct OdeReport {
    int accepted = 0;
    int rejected = 0;
    double h_final = 0.0;
    bool ok = false;
};

// 定步长 RK4 积分 [t0, t1]，就地更新 y。末段步长自动缩短到恰好落在 t1。
template <class F>
[[nodiscard]] OdeReport integrate_rk4(F&& f, double t0, double t1, double h, std::span<double> y) {
    OdeReport report;
    if (h <= 0.0 || t1 <= t0 || y.empty()) return report;
    Rk4Workspace ws(y.size());
    std::vector<double> next(y.size());
    double t = t0;
    while (t < t1) {
        const double step = (t + h > t1) ? (t1 - t) : h;
        if (!rk4_step(f, ws, t, y, step, next)) return report;
        for (std::size_t i = 0; i < y.size(); ++i) y[i] = next[i];
        t += step;
        ++report.accepted;
        if (report.accepted > 10000000) return report;  // 防御：h 小到几乎不推进
    }
    report.h_final = h;
    report.ok = true;
    return report;
}

// 自适应 Dormand-Prince 5(4)：容差 tol 按无穷范数判据，步长按 0.9*(1/err)^(1/5) 调整。
template <class F>
[[nodiscard]] OdeReport rk45_adaptive(F&& f, double t0, double t1, std::span<double> y,
                                      double tol = 1e-6, double h_init = 1e-3,
                                      int max_steps = 200000) {
    OdeReport report;
    const std::size_t n = y.size();
    if (n == 0 || t1 <= t0 || h_init <= 0.0 || tol <= 0.0) return report;

    std::vector<double> k1(n), k2(n), k3(n), k4(n), k5(n), k6(n), k7(n);
    std::vector<double> tmp(n), y_new(n), y_err(n);
    auto& g = f;
    double t = t0;
    double h = h_init;

    auto stage = [&](double hh, std::span<const double> base, std::span<double> out_k) {
        g(t + hh, base, out_k);
    };

    for (int step = 0; step < max_steps && t < t1; ++step) {
        if (t + h > t1) h = t1 - t;
        g(t, y, k1);
        for (std::size_t i = 0; i < n; ++i) tmp[i] = y[i] + h * (k1[i] / 5.0);
        stage(h / 5.0, tmp, k2);
        for (std::size_t i = 0; i < n; ++i) tmp[i] = y[i] + h * (3.0 / 40.0 * k1[i] + 9.0 / 40.0 * k2[i]);
        stage(3.0 * h / 10.0, tmp, k3);
        for (std::size_t i = 0; i < n; ++i) {
            tmp[i] = y[i] + h * (44.0 / 45.0 * k1[i] - 56.0 / 15.0 * k2[i] + 32.0 / 9.0 * k3[i]);
        }
        stage(4.0 * h / 5.0, tmp, k4);
        for (std::size_t i = 0; i < n; ++i) {
            tmp[i] = y[i] + h * (19372.0 / 6561.0 * k1[i] - 25360.0 / 2187.0 * k2[i] +
                                 64448.0 / 6561.0 * k3[i] - 212.0 / 729.0 * k4[i]);
        }
        stage(8.0 * h / 9.0, tmp, k5);
        for (std::size_t i = 0; i < n; ++i) {
            tmp[i] = y[i] + h * (9017.0 / 3168.0 * k1[i] - 355.0 / 33.0 * k2[i] +
                                 46732.0 / 5247.0 * k3[i] + 49.0 / 176.0 * k4[i] -
                                 5103.0 / 18656.0 * k5[i]);
        }
        stage(h, tmp, k6);
        for (std::size_t i = 0; i < n; ++i) {
            y_new[i] = y[i] + h * (35.0 / 384.0 * k1[i] + 500.0 / 1113.0 * k3[i] +
                                   125.0 / 192.0 * k4[i] - 2187.0 / 6784.0 * k5[i] +
                                   11.0 / 84.0 * k6[i]);
        }
        stage(h, y_new, k7);
        for (std::size_t i = 0; i < n; ++i) {
            y_err[i] = h * (71.0 / 57600.0 * k1[i] - 71.0 / 16695.0 * k3[i] +
                            71.0 / 1920.0 * k4[i] - 17253.0 / 339200.0 * k5[i] +
                            22.0 / 525.0 * k6[i] - 1.0 / 40.0 * k7[i]);
        }

        double err = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            const double scale = tol + tol * std::abs(y[i]);
            const double ratio = std::abs(y_err[i]) / scale;
            if (!std::isfinite(ratio)) return report;
            if (ratio > err) err = ratio;
        }

        if (err <= 1.0) {
            for (std::size_t i = 0; i < n; ++i) y[i] = y_new[i];
            t += h;
            ++report.accepted;
        } else {
            ++report.rejected;
        }

        const double factor = err == 0.0 ? 5.0 : 0.9 * std::pow(err, -0.2);
        h *= (factor < 0.2 ? 0.2 : (factor > 5.0 ? 5.0 : factor));
        if (h < 1e-12) return report;
        report.h_final = h;
    }
    report.ok = t >= t1;
    return report;
}

// Verlet / Störmer 单步（约束稳定，能量守恒优于显式 Euler）。
inline void verlet_step(vec::Vec3& position, vec::Vec3& velocity, const vec::Vec3& acceleration,
                        double dt) noexcept {
    position += velocity * dt + acceleration * (0.5 * dt * dt);
    velocity += acceleration * dt;
}

}  // namespace termchart::math::numeric

#endif  // TERMCHART_MATH_NUMERIC_ODE_HPP
