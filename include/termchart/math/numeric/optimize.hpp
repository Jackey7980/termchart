// math/numeric/optimize.hpp —— 梯度下降 / 共轭梯度 / Levenberg-Marquardt（header-only）
//
// 只做本库真正用得上的三种：
//   * 梯度下降（带回溯线搜索）—— 无约束光滑目标，最简单的一条路；
//   * 共轭梯度 —— 对称正定系统的迭代解（矩阵只以 matvec 回调出现，不绑存储格式）；
//   * Levenberg-Marquardt —— 非线性最小二乘（曲线拟合、相机标定、参数反解）。
//
// 失败语义：不抛异常。OptResult / LmResult 的 converged 明确区分"收敛"与"跑满轮数"；
// 线搜索找不到下降步、矩阵奇异、残差出现 NaN 都返回 converged=false 并保留最后可行点。
#ifndef TERMCHART_MATH_NUMERIC_OPTIMIZE_HPP
#define TERMCHART_MATH_NUMERIC_OPTIMIZE_HPP

#include "termchart/math/matrix/matrix_solve.hpp"

#include <cmath>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

namespace termchart::math::numeric {

struct OptResult {
    std::vector<double> x;
    double value = 0.0;
    int iterations = 0;
    bool converged = false;
};

namespace detail {

inline double dot_span(std::span<const double> a, std::span<const double> b) noexcept {
    double acc = 0.0;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) acc += a[i] * b[i];
    return acc;
}

}  // namespace detail

// 梯度下降 + Armijo 回溯线搜索。grad 签名为 void(span<const double> x, span<double> g)。
template <class F, class G>
[[nodiscard]] OptResult gradient_descent(F&& f, G&& grad, std::vector<double> x, double tol = 1e-9,
                                         int max_iter = 1000, double init_step = 1.0) {
    OptResult r;
    const std::size_t n = x.size();
    r.x = std::move(x);
    if (n == 0) return r;

    std::vector<double> g(n);
    std::vector<double> trial(n);
    double value = f(r.x);
    if (!std::isfinite(value)) return r;

    for (int it = 1; it <= max_iter; ++it) {
        grad(r.x, g);
        const double gnorm = std::sqrt(detail::dot_span(g, g));
        if (!std::isfinite(gnorm)) return r;
        if (gnorm <= tol) {
            r.value = value;
            r.iterations = it - 1;
            r.converged = true;
            return r;
        }
        double step = init_step;
        bool accepted = false;
        for (int halving = 0; halving < 40; ++halving) {
            for (std::size_t i = 0; i < n; ++i) trial[i] = r.x[i] - step * g[i];
            const double candidate = f(trial);
            if (std::isfinite(candidate) &&
                candidate <= value - 1e-4 * step * detail::dot_span(g, g)) {
                r.x.swap(trial);
                value = candidate;
                accepted = true;
                break;
            }
            step *= 0.5;
        }
        if (!accepted) return r;  // 找不到下降步：停在最后可行点
        r.iterations = it;
        if (step * gnorm <= tol) {
            r.value = value;
            r.converged = true;
            return r;
        }
    }
    r.value = value;
    return r;
}

// 共轭梯度：matvec(x, y) 计算 y = A x，A 对称正定。x 兼作初值/结果。
template <class MV>
[[nodiscard]] bool conjugate_gradient(MV&& matvec, std::span<const double> b, std::span<double> x,
                                      double tol = 1e-10, int max_iter = 1000) {
    const std::size_t n = b.size();
    if (n == 0 || x.size() < n) return false;
    auto& mv = matvec;

    std::vector<double> r(n), p(n), ap(n);
    mv(x, ap);
    for (std::size_t i = 0; i < n; ++i) {
        r[i] = b[i] - ap[i];
        p[i] = r[i];
    }
    double rr = detail::dot_span(r, r);
    double bnorm = std::sqrt(detail::dot_span(b, b));
    if (bnorm == 0.0) {
        for (std::size_t i = 0; i < n; ++i) x[i] = 0.0;
        return true;
    }
    if (std::sqrt(rr) <= tol * bnorm) return true;

    for (int it = 0; it < max_iter; ++it) {
        mv(p, ap);
        const double pap = detail::dot_span(p, ap);
        if (!(std::abs(pap) > 1e-300)) return false;
        const double alpha = rr / pap;
        for (std::size_t i = 0; i < n; ++i) {
            x[i] += alpha * p[i];
            r[i] -= alpha * ap[i];
        }
        const double rr_new = detail::dot_span(r, r);
        if (std::sqrt(rr_new) <= tol * bnorm) return true;
        const double beta = rr_new / rr;
        rr = rr_new;
        for (std::size_t i = 0; i < n; ++i) p[i] = r[i] + beta * p[i];
    }
    return false;
}

struct LmResult {
    std::vector<double> params;
    double cost = 0.0;  // 0.5 * ||r||²
    int iterations = 0;
    bool converged = false;
};

// Levenberg-Marquardt：residual(p, r) 写 m 个残差，jacobian(p, j) 写 m×k 行主序雅可比。
template <class RF, class JF>
[[nodiscard]] LmResult levenberg_marquardt(RF&& residual, JF&& jacobian, std::vector<double> params,
                                           std::size_t residual_count, double tol = 1e-10,
                                           int max_iter = 100, double lambda0 = 1e-3) {
    LmResult out;
    const std::size_t k = params.size();
    const std::size_t m = residual_count;
    out.params = std::move(params);
    if (k == 0 || m < k) return out;

    auto& res = residual;
    auto& jac = jacobian;
    std::vector<double> r(m);
    std::vector<double> j(m * k);
    std::vector<double> jtj(k * k);
    std::vector<double> jtr(k);
    std::vector<double> aug(k * k);
    std::vector<double> rhs(k);
    std::vector<double> delta(k);
    std::vector<double> trial(k);
    std::vector<double> trial_r(m);

    auto evaluate = [&](const std::vector<double>& p, double& cost) {
        res(p, r);
        cost = 0.0;
        for (std::size_t i = 0; i < m; ++i) {
            if (!std::isfinite(r[i])) return false;
            cost += 0.5 * r[i] * r[i];
        }
        return true;
    };

    double cost = 0.0;
    if (!evaluate(out.params, cost)) return out;
    double lambda = lambda0;

    for (int it = 1; it <= max_iter; ++it) {
        jac(out.params, j);
        bool finite = true;
        for (std::size_t i = 0; i < m * k; ++i) {
            if (!std::isfinite(j[i])) finite = false;
        }
        if (!finite) break;

        for (std::size_t i = 0; i < k * k; ++i) jtj[i] = 0.0;
        for (std::size_t i = 0; i < k; ++i) jtr[i] = 0.0;
        for (std::size_t row = 0; row < m; ++row) {
            for (std::size_t a = 0; a < k; ++a) {
                const double ja = j[row * k + a];
                jtr[a] += ja * r[row];
                for (std::size_t b = 0; b < k; ++b) jtj[a * k + b] += ja * j[row * k + b];
            }
        }

        bool improved = false;
        for (int attempt = 0; attempt < 20; ++attempt) {
            aug = jtj;
            for (std::size_t i = 0; i < k; ++i) aug[i * k + i] += lambda * (jtj[i * k + i] + 1e-12);
            for (std::size_t i = 0; i < k; ++i) rhs[i] = -jtr[i];
            const matrix::LuFactors f = matrix::lu_decompose(aug, k);
            if (!f.ok || !matrix::lu_solve(f, rhs, delta)) {
                lambda *= 10.0;
                continue;
            }
            for (std::size_t i = 0; i < k; ++i) trial[i] = out.params[i] + delta[i];
            double trial_cost = 0.0;
            if (!evaluate(trial, trial_cost)) {
                lambda *= 10.0;
                continue;
            }
            if (trial_cost < cost) {
                out.params = trial;
                cost = trial_cost;
                lambda = lambda > 1e-12 ? lambda * 0.3 : lambda;
                improved = true;
                break;
            }
            lambda *= 10.0;
        }
        out.iterations = it;
        if (!improved) break;

        double step_norm = 0.0;
        for (std::size_t i = 0; i < k; ++i) step_norm += delta[i] * delta[i];
        if (std::sqrt(step_norm) <= tol * (1.0 + std::sqrt(detail::dot_span(out.params, out.params)))) {
            out.cost = cost;
            out.converged = true;
            return out;
        }
    }
    out.cost = cost;
    return out;
}

}  // namespace termchart::math::numeric

#endif  // TERMCHART_MATH_NUMERIC_OPTIMIZE_HPP
