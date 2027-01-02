// stats_histogram —— math/stats_histogram.hpp —— 分箱/直方图/密度估计（header-only）
// math/stats_histogram.hpp —— 分箱/直方图/密度估计（header-only）
#ifndef TERMCHART_MATH_STATS_HISTOGRAM_HPP
#define TERMCHART_MATH_STATS_HISTOGRAM_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <vector>

namespace termchart::math::stats {

struct Histogram {
    double lo = 0.0;
    double hi = 1.0;
    std::vector<std::size_t> counts;

    [[nodiscard]] std::size_t total() const noexcept {
        std::size_t sum = 0;
        for (const auto count : counts) sum += count;
        return sum;
    }
    [[nodiscard]] std::vector<double> density() const noexcept {
        std::vector<double> out;
        out.reserve(counts.size());
        const double n = static_cast<double>(total());
        const double width = (hi - lo) / static_cast<double>(counts.size());
        for (const auto count : counts) {
            out.push_back(n == 0.0 || width <= 0.0 ? 0.0
                         : static_cast<double>(count) / (n * width));
        }
        return out;
    }
};

// 等宽分箱；非有限值与 [lo,hi] 外的值忽略。bins=0 或 hi<=lo 返回空直方图。
// 区间按右闭处理：x == hi 归入末箱，保证 [lo,hi] 内每个样本都被计入（频数守恒）。
[[nodiscard]] inline Histogram histogram(std::span<const double> xs, std::size_t bins,
                                         double lo, double hi) noexcept {
    Histogram result;
    result.lo = lo;
    result.hi = hi;
    if (bins == 0 || !(hi > lo)) return result;
    result.counts.assign(bins, 0);
    const double span = hi - lo;
    for (const double x : xs) {
        if (!std::isfinite(x) || x < lo || x > hi) continue;
        const std::size_t index = static_cast<std::size_t>((x - lo) / span * static_cast<double>(bins));
        result.counts[std::min(index, bins - 1)]++;
    }
    return result;
}

// Sturges 规则：k = ceil(log2(n)) + 1（n <= 1 时为 1）。只依赖样本数、不依赖分布
// 形态，同一输入永远得到同一分箱——自动分箱的确定性默认。
[[nodiscard]] inline std::size_t sturges_bins(std::size_t n) noexcept {
    if (n <= 1) return 1;
    return static_cast<std::size_t>(std::ceil(std::log2(static_cast<double>(n)))) + 1;
}

// 自动分箱：Sturges 公式，范围取 [min,max]（相等时右端 +1）。
[[nodiscard]] inline Histogram histogram_auto(std::span<const double> xs) noexcept {
    double lo = std::numeric_limits<double>::infinity();
    double hi = -std::numeric_limits<double>::infinity();
    for (const double x : xs) {
        if (!std::isfinite(x)) continue;
        lo = std::min(lo, x);
        hi = std::max(hi, x);
    }
    if (!std::isfinite(lo)) return {};
    if (hi == lo) hi = lo + 1.0;
    return histogram(xs, sturges_bins(xs.size()), lo, hi);
}

}  // namespace termchart::math::stats

#endif  // TERMCHART_MATH_STATS_HISTOGRAM_HPP
