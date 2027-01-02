// stats_filter —— math/stats_filter.hpp —— 滑动统计滤波（header-only）
// math/stats_filter.hpp —— 滑动统计滤波（header-only）
#ifndef TERMCHART_MATH_STATS_FILTER_HPP
#define TERMCHART_MATH_STATS_FILTER_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

namespace termchart::math::stats {

// 居中滑动平均；窗口钳到 [1, n]。NaN 用邻域均值补。
[[nodiscard]] inline std::vector<double> moving_average(std::span<const double> xs,
                                                        std::size_t window) noexcept {
    std::vector<double> out(xs.size(), std::nan(""));
    if (xs.empty()) return out;
    const std::size_t w = std::max<std::size_t>(1, std::min(window, xs.size()));
    const std::size_t half = w / 2;
    for (std::size_t i = 0; i < xs.size(); ++i) {
        const std::size_t lo = i > half ? i - half : 0;
        const std::size_t hi = std::min(xs.size(), i + w - half);
        double sum = 0.0;
        std::size_t count = 0;
        for (std::size_t j = lo; j < hi; ++j) {
            if (!std::isnan(xs[j])) { sum += xs[j]; ++count; }
        }
        out[i] = count == 0 ? std::nan("") : sum / static_cast<double>(count);
    }
    return out;
}

// 高斯平滑：半径 sigma 决定核宽（截断到 ±3sigma），边界夹取。
[[nodiscard]] inline std::vector<double> gaussian_smooth(std::span<const double> xs,
                                                         double sigma) noexcept {
    std::vector<double> out(xs.size(), std::nan(""));
    if (xs.empty() || !(sigma > 0.0)) return xs.empty() ? out : std::vector<double>(xs.begin(), xs.end());
    const int radius = std::max(1, static_cast<int>(3.0 * sigma));
    std::vector<double> weights;
    double total = 0.0;
    for (int k = -radius; k <= radius; ++k) {
        const double w = std::exp(-0.5 * static_cast<double>(k * k) / (sigma * sigma));
        weights.push_back(w);
        total += w;
    }
    for (std::size_t i = 0; i < xs.size(); ++i) {
        double sum = 0.0;
        double norm = 0.0;
        for (int k = -radius; k <= radius; ++k) {
            const long long idx = static_cast<long long>(i) + k;
            if (idx < 0 || idx >= static_cast<long long>(xs.size())) continue;
            const double v = xs[static_cast<std::size_t>(idx)];
            if (std::isnan(v)) continue;
            const double w = weights[static_cast<std::size_t>(k + radius)] / total;
            sum += v * w;
            norm += w;
        }
        out[i] = norm == 0.0 ? std::nan("") : sum / norm;
    }
    return out;
}

[[nodiscard]] inline std::vector<double> median_filter(std::span<const double> xs,
                                                       std::size_t window) noexcept {
    std::vector<double> out(xs.size(), std::nan(""));
    if (xs.empty()) return out;
    const std::size_t w = std::max<std::size_t>(1, std::min(window, xs.size()));
    const std::size_t half = w / 2;
    std::vector<double> buffer;
    buffer.reserve(w);
    for (std::size_t i = 0; i < xs.size(); ++i) {
        buffer.clear();
        const std::size_t lo = i > half ? i - half : 0;
        const std::size_t hi = std::min(xs.size(), i + w - half);
        for (std::size_t j = lo; j < hi; ++j) if (!std::isnan(xs[j])) buffer.push_back(xs[j]);
        if (buffer.empty()) continue;
        std::nth_element(buffer.begin(), buffer.begin() + static_cast<std::ptrdiff_t>(buffer.size() / 2), buffer.end());
        out[i] = buffer[buffer.size() / 2];
    }
    return out;
}

}  // namespace termchart::math::stats

#endif  // TERMCHART_MATH_STATS_FILTER_HPP
