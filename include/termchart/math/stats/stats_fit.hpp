// stats_fit —— math/stats_fit.hpp —— 线性/多项式拟合与 R²（header-only）
// math/stats_fit.hpp —— 线性/多项式拟合与 R²（header-only）
#ifndef TERMCHART_MATH_STATS_FIT_HPP
#define TERMCHART_MATH_STATS_FIT_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

namespace termchart::math::stats {

struct LinearFit {
    double slope = 0.0;
    double intercept = 0.0;
    bool valid = false;
};

[[nodiscard]] inline LinearFit linear_fit(std::span<const double> xs,
                                          std::span<const double> ys) noexcept {
    const std::size_t n = xs.size() < ys.size() ? xs.size() : ys.size();
    if (n < 2) return {};
    double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        if (!std::isfinite(xs[i]) || !std::isfinite(ys[i])) continue;
        sx += xs[i]; sy += ys[i];
        sxx += xs[i] * xs[i]; sxy += xs[i] * ys[i];
    }
    const double denom = static_cast<double>(n) * sxx - sx * sx;
    if (denom == 0.0) return {};
    const double slope = (static_cast<double>(n) * sxy - sx * sy) / denom;
    return {slope, (sy - slope * sx) / static_cast<double>(n), true};
}

[[nodiscard]] inline double r_squared(std::span<const double> xs,
                                      std::span<const double> ys,
                                      const LinearFit& fit) noexcept {
    if (!fit.valid) return std::nan("");
    const std::size_t n = xs.size() < ys.size() ? xs.size() : ys.size();
    double mean_y = 0.0;
    for (std::size_t i = 0; i < n; ++i) mean_y += ys[i];
    mean_y /= static_cast<double>(n);
    double ss_res = 0.0, ss_tot = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const double predicted = fit.intercept + fit.slope * xs[i];
        ss_res += (ys[i] - predicted) * (ys[i] - predicted);
        ss_tot += (ys[i] - mean_y) * (ys[i] - mean_y);
    }
    return ss_tot == 0.0 ? 1.0 : 1.0 - ss_res / ss_tot;
}

// 最小二乘多项式拟合（正规方程 + 部分主元高斯消元）。次数过高时病态，调用方控制。
[[nodiscard]] inline std::vector<double> polynomial_fit(std::span<const double> xs,
                                                        std::span<const double> ys,
                                                        std::size_t degree) noexcept {
    const std::size_t n = xs.size() < ys.size() ? xs.size() : ys.size();
    if (degree == 0 || n < degree + 1) return {};
    const std::size_t m = degree + 1;
    std::vector<std::vector<double>> a(m, std::vector<double>(m + 1, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        double power = 1.0;
        for (std::size_t j = 0; j < m; ++j) {
            for (std::size_t k = 0; k < m; ++k) a[j][k] += power * std::pow(xs[i], static_cast<double>(k));
            a[j][m] += power * ys[i];
            power *= xs[i];
        }
    }
    for (std::size_t col = 0; col < m; ++col) {
        std::size_t pivot = col;
        for (std::size_t row = col + 1; row < m; ++row) {
            if (std::abs(a[row][col]) > std::abs(a[pivot][col])) pivot = row;
        }
        if (a[pivot][col] == 0.0) return {};
        std::swap(a[col], a[pivot]);
        for (std::size_t row = 0; row < m; ++row) {
            if (row == col) continue;
            const double factor = a[row][col] / a[col][col];
            for (std::size_t k = col; k <= m; ++k) a[row][k] -= factor * a[col][k];
        }
    }
    std::vector<double> coefficients(m);
    for (std::size_t i = 0; i < m; ++i) coefficients[i] = a[i][m] / a[i][i];
    return coefficients;
}

}  // namespace termchart::math::stats

#endif  // TERMCHART_MATH_STATS_FIT_HPP
