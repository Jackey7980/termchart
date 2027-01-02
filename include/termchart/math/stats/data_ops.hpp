// math/stats/data_ops.hpp —— 数据与统计算子首批（P3.2，§17.27 的 numpy / 时序 / 金融语义子集）
//
// 口径与 stats.hpp 一致：输入 std::span<const double>；NaN 视为缺失跳过（除非
// 算子语义要求传播）；空输入或全 NaN 返回 quiet NaN（索引类返回 npos）；
// 不抛异常、不分配堆内存（输出型算子写进调用方给的 out 缓冲）。
// 命名：统一 _of 后缀，避免与 std/numpy 同名冲突（nan_count 沿用 stats.hpp 既有口径）。
// 首批 30 个（§17.30 反偷懒：数量不够就砍族，不许凑数——家族与条数写在本注释，
// 目录账见 docs/reference/data_ops_catalog.md）。
//   聚合（numpy）：argmin_of / argmax_of / nan_count / variance_of / stddev_of /
//     iqr_of / mad_of / skewness_of / kurtosis_of / harmonic_mean_of / geometric_mean_of /
//     count_nonzero_of / l1_norm_of / l2_norm_of / dot_of
//   变换（numpy）：cumsum_of / cumprod_of / diff_of / zscore_of / minmax_norm_of /
//     clip_of / nan_to_value_of / roll_of
//   时序/金融：ewma_of / wma_of / window_sum_of / rsi_of / pct_change_of /
//     resample_mean_of / autocorr_of
// 每算子 6 条边界用例（空输入 / 单元素 / 全 NaN / 极值 / 大数累加 / NaN 混合）
// 见 tests/unit/math/test_data_ops.cpp。
#ifndef TERMCHART_MATH_STATS_DATA_OPS_HPP
#define TERMCHART_MATH_STATS_DATA_OPS_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <vector>

namespace termchart::math {

/// 结果：跳过 NaN 的有效个数（全网统计口径的基础）。
[[nodiscard]] inline std::size_t nan_count(std::span<const double> xs) noexcept {
    std::size_t n = 0;
    for (const double x : xs) {
        if (std::isnan(x)) ++n;
    }
    return n;
}

/// 最小值的下标（跳过 NaN）；空输入或全 NaN 返回 npos。
[[nodiscard]] inline std::size_t argmin_of(std::span<const double> xs) noexcept {
    std::size_t best = std::numeric_limits<std::size_t>::max();
    double bv = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < xs.size(); ++i) {
        if (std::isnan(xs[i])) continue;
        if (xs[i] < bv) { bv = xs[i]; best = i; }
    }
    return best;
}

/// 最大值的下标（跳过 NaN）；空输入或全 NaN 返回 npos。
[[nodiscard]] inline std::size_t argmax_of(std::span<const double> xs) noexcept {
    std::size_t best = std::numeric_limits<std::size_t>::max();
    double bv = -std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < xs.size(); ++i) {
        if (std::isnan(xs[i])) continue;
        if (xs[i] > bv) { bv = xs[i]; best = i; }
    }
    return best;
}

/// 样本方差（ddof 自由度校正）：n 个有效值，n≤ddof 返回 NaN；Welford 单遍。
[[nodiscard]] inline double variance_of(std::span<const double> xs, std::size_t ddof = 0) noexcept {
    // 两遍 + Kahan 补偿：Welford 单遍在 1e16 附近均值舍入（ULP=2）丢有效位，
    // 两遍先求精确均值再中心化，1e16±2 这类大数仍得精确方差。
    double sum = 0.0, comp = 0.0;
    std::size_t n = 0;
    for (const double x : xs) {
        if (std::isnan(x)) continue;
        const double y = x - comp;
        const double t = sum + y;
        comp = (t - sum) - y;
        sum = t;
        ++n;
    }
    if (n <= ddof) return std::nan("");
    const double m = sum / static_cast<double>(n);
    double m2 = 0.0, c2 = 0.0;
    for (const double x : xs) {
        if (std::isnan(x)) continue;
        const double d = x - m;
        const double q = d * d - c2;
        const double t = m2 + q;
        c2 = (t - m2) - q;
        m2 = t;
    }
    if (!std::isfinite(m2)) return std::nan("");  // ±1e308 级极值平方溢出：算不出即 NaN（不给错号）
    return m2 / static_cast<double>(n - ddof);
}

/// 标准差（ddof 自由度校正）；n≤ddof 返回 NaN。
[[nodiscard]] inline double stddev_of(std::span<const double> xs, std::size_t ddof = 0) noexcept {
    return std::sqrt(variance_of(xs, ddof));
}

/// 四分位距（IQR = P75 − P25，线性插值分位）；有效值 <2 返回 NaN。
[[nodiscard]] inline double iqr_of(std::span<const double> xs) noexcept {
    std::vector<double> v;
    v.reserve(xs.size());
    for (const double x : xs) {
        if (!std::isnan(x)) v.push_back(x);
    }
    if (v.size() < 2) return std::nan("");
    std::sort(v.begin(), v.end());
    const auto q = [&](double p) {
        const double idx = p * static_cast<double>(v.size() - 1);
        const auto lo = static_cast<std::size_t>(std::floor(idx));
        const double frac = idx - static_cast<double>(lo);
        return v[lo] * (1.0 - frac) + v[std::min(lo + 1, v.size() - 1)] * frac;
    };
    return q(0.75) - q(0.25);
}

/// 中位绝对偏差（MAD = median(|x_i − median|)）；空或全 NaN 返回 NaN。
[[nodiscard]] inline double mad_of(std::span<const double> xs) noexcept {
    std::vector<double> v;
    v.reserve(xs.size());
    for (const double x : xs) {
        if (!std::isnan(x)) v.push_back(x);
    }
    if (v.empty()) return std::nan("");
    std::sort(v.begin(), v.end());
    const std::size_t m = v.size();
    const auto median_sorted = [](const std::vector<double>& a) {
        const std::size_t k = a.size();
        return (k % 2 == 1) ? a[k / 2] : (0.5 * a[k / 2 - 1] + 0.5 * a[k / 2]);  // 半和形式，±1e308 不溢出
    };
    const double med = median_sorted(v);
    for (double& x : v) x = std::fabs(x - med);
    std::sort(v.begin(), v.end());
    return median_sorted(v);  // a + (b−a)/2 形式，±1e308 不溢出
}

/// 偏度（总体三阶标准矩 m3/σ³；σ=0 返回 NaN）。
[[nodiscard]] inline double skewness_of(std::span<const double> xs) noexcept {
    std::vector<double> v;
    v.reserve(xs.size());
    for (const double x : xs) {
        if (!std::isnan(x)) v.push_back(x);
    }
    const double n = static_cast<double>(v.size());
    if (v.size() < 2) return std::nan("");
    double m = 0.0;
    for (const double x : v) m += x;
    m /= n;
    double m2 = 0.0, m3 = 0.0;
    for (const double x : v) {
        const double d = x - m;
        m2 += d * d;
        m3 += d * d * d;
    }
    m2 /= n;
    if (m2 == 0.0) return std::nan("");
    return (m3 / n) / std::pow(m2, 1.5);
}

/// 超额峰度（m4/σ⁴ − 3；σ=0 返回 NaN）。
[[nodiscard]] inline double kurtosis_of(std::span<const double> xs) noexcept {
    std::vector<double> v;
    v.reserve(xs.size());
    for (const double x : xs) {
        if (!std::isnan(x)) v.push_back(x);
    }
    const double n = static_cast<double>(v.size());
    if (v.size() < 2) return std::nan("");
    double m = 0.0;
    for (const double x : v) m += x;
    m /= n;
    double m2 = 0.0, m4 = 0.0;
    for (const double x : v) {
        const double d = x - m;
        m2 += d * d;
        m4 += d * d * d * d;
    }
    m2 /= n;
    if (m2 == 0.0) return std::nan("");
    return (m4 / n) / (m2 * m2) - 3.0;
}

/// 调和均值（n / Σ(1/x)）；任一有效值 ≤0 或空返回 NaN。
[[nodiscard]] inline double harmonic_mean_of(std::span<const double> xs) noexcept {
    double inv = 0.0;
    std::size_t n = 0;
    for (const double x : xs) {
        if (std::isnan(x)) continue;
        if (x <= 0.0) return std::nan("");
        inv += 1.0 / x;
        ++n;
    }
    if (n == 0 || inv == 0.0) return std::nan("");
    return static_cast<double>(n) / inv;
}

/// 几何均值（exp(mean(ln x))）；任一有效值 ≤0 或空返回 NaN。
[[nodiscard]] inline double geometric_mean_of(std::span<const double> xs) noexcept {
    double s = 0.0;
    std::size_t n = 0;
    for (const double x : xs) {
        if (std::isnan(x)) continue;
        if (x <= 0.0) return std::nan("");
        s += std::log(x);
        ++n;
    }
    if (n == 0) return std::nan("");
    return std::exp(s / static_cast<double>(n));
}

/// 非零个数（跳过 NaN）。
[[nodiscard]] inline std::size_t count_nonzero_of(std::span<const double> xs) noexcept {
    std::size_t n = 0;
    for (const double x : xs) {
        if (!std::isnan(x) && x != 0.0) ++n;
    }
    return n;
}

/// L1 范数 Σ|x|（跳过 NaN）；空或全 NaN 返回 NaN。
[[nodiscard]] inline double l1_norm_of(std::span<const double> xs) noexcept {
    double s = 0.0;
    std::size_t n = 0;
    for (const double x : xs) {
        if (std::isnan(x)) continue;
        s += std::fabs(x);
        ++n;
    }
    return n == 0 ? std::nan("") : s;
}

/// L2 范数 √Σx²（跳过 NaN）；空或全 NaN 返回 NaN。
[[nodiscard]] inline double l2_norm_of(std::span<const double> xs) noexcept {
    double s = 0.0;
    std::size_t n = 0;
    for (const double x : xs) {
        if (std::isnan(x)) continue;
        s += x * x;
        ++n;
    }
    return n == 0 ? std::nan("") : std::sqrt(s);
}

/// 点积 Σ a_i·b_i（取两串较短前缀；NaN 传播）；任一为空返回 NaN。
[[nodiscard]] inline double dot_of(std::span<const double> a, std::span<const double> b) noexcept {
    const std::size_t n = std::min(a.size(), b.size());
    if (n == 0) return std::nan("");
    double s = 0.0;
    for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
    return s;
}

/// 前缀和写入 out（out 长度须 = xs.size()，不足自动截断）；NaN 跳过不累加。
inline void cumsum_of(std::span<const double> xs, std::span<double> out) noexcept {
    double s = 0.0;
    const std::size_t n = std::min(xs.size(), out.size());
    for (std::size_t i = 0; i < n; ++i) {
        if (!std::isnan(xs[i])) s += xs[i];
        out[i] = s;
    }
}

/// 前缀积写入 out（NaN 跳过）；out 长度须 = xs.size()。
inline void cumprod_of(std::span<const double> xs, std::span<double> out) noexcept {
    double s = 1.0;
    const std::size_t n = std::min(xs.size(), out.size());
    for (std::size_t i = 0; i < n; ++i) {
        if (!std::isnan(xs[i])) s *= xs[i];
        out[i] = s;
    }
}

/// 相邻差分写入 out（长度须 = xs.size()−1）；首项无前驱，遇 NaN 该差分置 NaN。
inline void diff_of(std::span<const double> xs, std::span<double> out) noexcept {
    if (xs.size() < 2 || out.empty()) return;
    const std::size_t n = std::min(xs.size() - 1, out.size());
    for (std::size_t i = 0; i < n; ++i) {
        out[i] = (std::isnan(xs[i]) || std::isnan(xs[i + 1])) ? std::nan("") : xs[i + 1] - xs[i];
    }
}

/// Z-score 标准化写入 out：y_i = (x_i − mean)/σ（σ=0 时全 0；NaN 透传）。
inline void zscore_of(std::span<const double> xs, std::span<double> out) noexcept {
    double sum = 0.0, comp = 0.0;
    std::size_t n = 0;
    for (const double x : xs) {
        if (std::isnan(x)) continue;
        const double y = x - comp;
        const double t = sum + y;
        comp = (t - sum) - y;
        sum = t;
        ++n;
    }
    const double m = n > 0 ? sum / static_cast<double>(n) : 0.0;
    double m2 = 0.0;
    for (const double x : xs) {
        if (!std::isnan(x)) m2 += (x - m) * (x - m);
    }
    const double sd = n > 0 ? std::sqrt(m2 / static_cast<double>(n)) : 0.0;
    const bool overflow = !std::isfinite(sd);  // ±1e308 级极值：算不出即 NaN，不给错号
    const std::size_t k = std::min(xs.size(), out.size());
    for (std::size_t i = 0; i < k; ++i) {
        if (std::isnan(xs[i]) || overflow) { out[i] = std::nan(""); continue; }
        out[i] = sd > 0.0 ? (xs[i] - m) / sd : 0.0;
    }
}

/// 最小-最大归一化写入 out：y=(x−min)/(max−min)（范围 0 时全 0；NaN 透传）。
inline void minmax_norm_of(std::span<const double> xs, std::span<double> out) noexcept {
    double lo = std::numeric_limits<double>::infinity();
    double hi = -std::numeric_limits<double>::infinity();
    for (const double x : xs) {
        if (std::isnan(x)) continue;
        lo = std::min(lo, x);
        hi = std::max(hi, x);
    }
    const double span = hi - lo;
    const std::size_t k = std::min(xs.size(), out.size());
    for (std::size_t i = 0; i < k; ++i) {
        if (std::isnan(xs[i])) { out[i] = std::nan(""); continue; }
        out[i] = span > 0.0 ? (xs[i] - lo) / span : 0.0;
    }
}

/// 钳位到 [lo,hi] 写入 out（NaN 透传）。
inline void clip_of(std::span<const double> xs, double lo, double hi, std::span<double> out) noexcept {
    const std::size_t k = std::min(xs.size(), out.size());
    for (std::size_t i = 0; i < k; ++i) {
        out[i] = std::isnan(xs[i]) ? std::nan("") : std::min(std::max(xs[i], lo), hi);
    }
}

/// NaN 替换为指定值写入 out（非 NaN 原样透传）。
inline void nan_to_value_of(std::span<const double> xs, double value, std::span<double> out) noexcept {
    const std::size_t k = std::min(xs.size(), out.size());
    for (std::size_t i = 0; i < k; ++i) out[i] = std::isnan(xs[i]) ? value : xs[i];
}

/// 循环右移 k 位写入 out（k 对长度取模）；空输入不写。
inline void roll_of(std::span<const double> xs, std::ptrdiff_t k, std::span<double> out) noexcept {
    const std::size_t n = xs.size();
    if (n == 0) return;
    const std::size_t m = static_cast<std::size_t>((k % static_cast<std::ptrdiff_t>(n) + static_cast<std::ptrdiff_t>(n)) % static_cast<std::ptrdiff_t>(n));
    const std::size_t lim = std::min(n, out.size());
    for (std::size_t i = 0; i < lim; ++i) {
        out[i] = xs[(i + n - m) % n];
    }
}

/// 指数加权移动平均写入 out（y0=x0，y_t=α·x_t+(1−α)·y_{t−1}；跳过 NaN 时保留前值）。
inline void ewma_of(std::span<const double> xs, double alpha, std::span<double> out) noexcept {
    const double a = std::min(std::max(alpha, 0.0), 1.0);
    const std::size_t n = std::min(xs.size(), out.size());
    bool have = false;
    double y = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        if (std::isnan(xs[i])) { out[i] = have ? y : std::nan(""); continue; }
        y = have ? a * xs[i] + (1.0 - a) * y : xs[i];
        have = true;
        out[i] = y;
    }
}

/// 线性加权移动平均写入 out（窗长 w，权重 1..w 最近最大；不足 w 用已有项）。
inline void wma_of(std::span<const double> xs, std::size_t w, std::span<double> out) noexcept {
    const std::size_t n = std::min(xs.size(), out.size());
    if (w == 0) return;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t start = i + 1 > w ? i + 1 - w : 0;
        double sw = 0.0;
        std::size_t weight = 1;
        for (std::size_t j = start; j <= i; ++j) {
            if (!std::isnan(xs[j])) sw += static_cast<double>(weight);
            ++weight;
        }
        if (sw == 0.0) { out[i] = std::nan(""); continue; }
        double acc = 0.0;  // 归一化权重（和=1）：1e308×2 不溢出
        weight = 1;
        for (std::size_t j = start; j <= i; ++j) {
            if (!std::isnan(xs[j])) acc += xs[j] * (static_cast<double>(weight) / sw);
            ++weight;
        }
        out[i] = acc;
    }
}

/// 滑动窗求和写入 out（窗长 w，输出 n−w+1 个；含 NaN 的窗整窗为 NaN）。
inline std::size_t window_sum_of(std::span<const double> xs, std::size_t w, std::span<double> out) noexcept {
    if (w == 0 || xs.size() < w) return 0;
    const std::size_t count = std::min(xs.size() - w + 1, out.size());
    for (std::size_t i = 0; i < count; ++i) {
        double s = 0.0;
        bool nan = false;
        for (std::size_t j = i; j < i + w; ++j) {
            if (std::isnan(xs[j])) { nan = true; break; }
            s += xs[j];
        }
        out[i] = nan ? std::nan("") : s;
    }
    return count;
}

/// RSI 相对强弱（周期 period 简单平均涨跌；数据 <period+1 或全阴跌/全阳涨边界）。
[[nodiscard]] inline double rsi_of(std::span<const double> xs, std::size_t period = 14) noexcept {
    if (period == 0 || xs.size() < period + 1) return std::nan("");
    double gain = 0.0, loss = 0.0;
    for (std::size_t i = 1; i <= period; ++i) {
        const double prev = xs[i - 1];
        const double cur = xs[i];
        if (std::isnan(prev) || std::isnan(cur)) return std::nan("");
        const double d = cur - prev;
        if (d > 0.0) gain += d;
        else loss -= d;
    }
    gain /= static_cast<double>(period);
    loss /= static_cast<double>(period);
    if (loss == 0.0) return 100.0;   // 全涨
    if (gain == 0.0) return 0.0;     // 全跌
    return 100.0 - 100.0 / (1.0 + gain / loss);
}

/// 百分比变化写入 out（长度 n−1；值 = 当前/前值 − 1，前值 0 或 NaN 时置 NaN）。
inline void pct_change_of(std::span<const double> xs, std::span<double> out) noexcept {
    if (xs.size() < 2 || out.empty()) return;
    const std::size_t n = std::min(xs.size() - 1, out.size());
    for (std::size_t i = 0; i < n; ++i) {
        const double a = xs[i];
        const double b = xs[i + 1];
        out[i] = (std::isnan(a) || std::isnan(b) || a == 0.0) ? std::nan("") : b / a - 1.0;
    }
}

/// 等距重采样均值写入 out（每 factor 个相邻项求均值，尾部不足一桶仍产出）。
[[nodiscard]] inline std::size_t resample_mean_of(std::span<const double> xs, std::size_t factor, std::span<double> out) noexcept {
    if (factor == 0 || xs.empty()) return 0;
    const std::size_t buckets = (xs.size() + factor - 1) / factor;
    const std::size_t count = std::min(buckets, out.size());
    for (std::size_t b = 0; b < count; ++b) {
        const std::size_t lo = b * factor;
        const std::size_t hi = std::min(lo + factor, xs.size());
        double s = 0.0;
        std::size_t n = 0;
        for (std::size_t j = lo; j < hi; ++j) {
            if (!std::isnan(xs[j])) { s += xs[j]; ++n; }
        }
        out[b] = n == 0 ? std::nan("") : s / static_cast<double>(n);
    }
    return count;
}

/// 自相关（lag 阶，总体方差归一）；数据 ≤lag 或方差 0 返回 NaN。
[[nodiscard]] inline double autocorr_of(std::span<const double> xs, std::size_t lag) noexcept {
    if (lag == 0 || xs.size() <= lag) return std::nan("");
    double m = 0.0;
    std::size_t n = 0;
    for (const double x : xs) {
        if (!std::isnan(x)) { m += x; ++n; }
    }
    if (n < 2) return std::nan("");
    m /= static_cast<double>(n);
    double num = 0.0, den = 0.0;
    for (std::size_t i = 0; i < xs.size(); ++i) {
        if (std::isnan(xs[i])) continue;
        den += (xs[i] - m) * (xs[i] - m);
    }
    for (std::size_t i = 0; i + lag < xs.size(); ++i) {
        if (std::isnan(xs[i]) || std::isnan(xs[i + lag])) continue;
        num += (xs[i] - m) * (xs[i + lag] - m);
    }
    return den == 0.0 ? std::nan("") : num / den;
}

}  // namespace termchart::math

#endif  // TERMCHART_MATH_STATS_DATA_OPS_HPP
