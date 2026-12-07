// math/signal_deriv_integral.hpp —— 离散差分与累加（header-only）
//
// 命名空间 math::signal 下刻意不叫 mean()，避免与 stats::mean 冲突（结构文档 5.4）。
#ifndef TERMCHART_MATH_SIGNAL_DERIV_INTEGRAL_HPP
#define TERMCHART_MATH_SIGNAL_DERIV_INTEGRAL_HPP

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

namespace termchart::math::signal {

// 前向差分，长度 n-1；dt <= 0 时退化为裸差分。
[[nodiscard]] inline std::vector<double> derivative(std::span<const double> xs,
                                                    double dt = 1.0) noexcept {
    std::vector<double> out;
    if (xs.size() < 2) return out;
    out.reserve(xs.size() - 1);
    for (std::size_t i = 1; i < xs.size(); ++i) {
        const double diff = xs[i] - xs[i - 1];
        out.push_back(dt > 0.0 ? diff / dt : diff);
    }
    return out;
}

// 梯形积分（不等步长时传 dt 向量，长度需 >= n-1）。
[[nodiscard]] inline std::vector<double> cumulative_integral(
    std::span<const double> xs, double dt = 1.0) noexcept {
    std::vector<double> out;
    out.reserve(xs.size());
    if (xs.empty()) return out;
    out.push_back(0.0);
    for (std::size_t i = 1; i < xs.size(); ++i) {
        out.push_back(out.back() + 0.5 * (xs[i] + xs[i - 1]) * dt);
    }
    return out;
}

[[nodiscard]] inline double total_integral(std::span<const double> xs, double dt = 1.0) noexcept {
    const auto cumulative = cumulative_integral(xs, dt);
    return cumulative.empty() ? 0.0 : cumulative.back();
}

}  // namespace termchart::math::signal

#endif  // TERMCHART_MATH_SIGNAL_DERIV_INTEGRAL_HPP
