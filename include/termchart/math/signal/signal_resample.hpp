// signal_resample.hpp —— 采样率变换（线性 / 三次 / 窗 sinc；有理多相），header-only

//
// 三条路径，别混用：
//   1. resample()：固定输出点数，把 [0, n−1] 线性映射到 [0, out_n−1]（**端点对齐**，
//      这样正弦/斜坡的端点不会因为半个样本的偏移看起来"跑了"）。
//   2. resample_rational()：L/M 有理倍率，等价于"插零 → 理想低通 → 抽取"，但零样本
//      不落地，直接按相位算权；每个输出按权重和归一化，保证 DC 精确为 1。
//   3. decimate()：先低通再抽取，避免降采样把高频折叠进来（直接抽点是错的，别学）。
//
// 边界口径统一为**夹持复制**（pos<0 取首样本，pos>n−1 取末样本），不外插、不置零。
//
// 失败形态：输入为空 / out_n == 0 → 返回空；up 或 down 为 0 → 返回空；
// 单样本输入 → 所有输出都等于该样本。
#ifndef TERMCHART_MATH_SIGNAL_SIGNAL_RESAMPLE_HPP
#define TERMCHART_MATH_SIGNAL_SIGNAL_RESAMPLE_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

namespace termchart::math::signal {

enum class ResampleMethod {
    nearest,
    linear,
    cubic,   ///< Catmull-Rom，4 点支撑
    sinc,    ///< Lanczos-3 窗 sinc，±4 点
};

namespace detail {

[[nodiscard]] inline double clamp_index(double pos, std::size_t n) noexcept {
    const double hi = static_cast<double>(n) - 1.0;
    return pos < 0.0 ? 0.0 : (pos > hi ? hi : pos);
}

[[nodiscard]] inline double sample_nearest(std::span<const double> x, double pos) noexcept {
    const double p = clamp_index(pos, x.size());
    const std::size_t i = static_cast<std::size_t>(std::lround(p));
    return x[i];
}

[[nodiscard]] inline double sample_linear(std::span<const double> x, double pos) noexcept {
    const double p = clamp_index(pos, x.size());
    const std::size_t i0 = static_cast<std::size_t>(p);
    if (i0 + 1 >= x.size()) return x.back();
    const double t = p - static_cast<double>(i0);
    return x[i0] * (1.0 - t) + x[i0 + 1] * t;
}

[[nodiscard]] inline double catmull_rom(double p0, double p1, double p2, double p3,
                                        double t) noexcept {
    const double t2 = t * t;
    const double t3 = t2 * t;
    return 0.5 * ((2.0 * p1) + (-p0 + p2) * t + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2 +
                  (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3);
}

[[nodiscard]] inline double sample_cubic(std::span<const double> x, double pos) noexcept {
    const double p = clamp_index(pos, x.size());
    const std::size_t i1 = static_cast<std::size_t>(p);
    const double t = p - static_cast<double>(i1);
    const std::size_t n = x.size();
    auto at = [&](std::ptrdiff_t offset) -> double {
        const std::ptrdiff_t idx = static_cast<std::ptrdiff_t>(i1) + offset;
        if (idx < 0) return x.front();
        if (idx >= static_cast<std::ptrdiff_t>(n)) return x.back();
        return x[static_cast<std::size_t>(idx)];
    };
    return catmull_rom(at(-1), at(0), at(1), at(2), t);
}

/// Lanczos-3：sinc(t)·sinc(t/3)，支撑 |t|<3，按权重和归一化。
[[nodiscard]] inline double sample_sinc(std::span<const double> x, double pos) noexcept {
    const double p = clamp_index(pos, x.size());
    const std::ptrdiff_t center = static_cast<std::ptrdiff_t>(std::floor(p));
    constexpr int kHalf = 3;
    double num = 0.0;
    double den = 0.0;
    for (int k = -kHalf + 1; k <= kHalf; ++k) {
        const std::ptrdiff_t index = center + k;
        if (index < 0 || index >= static_cast<std::ptrdiff_t>(x.size())) continue;
        const double t = p - static_cast<double>(index);
        if (t == 0.0) return x[static_cast<std::size_t>(index)];
        const double pt = 3.14159265358979323846 * t;
        const double w = (std::sin(pt) / pt) * (std::sin(pt / 3.0) / (pt / 3.0));
        num += w * x[static_cast<std::size_t>(index)];
        den += w;
    }
    if (den == 0.0) return sample_linear(x, p);
    return num / den;
}

}  // namespace detail

/// 在连续坐标 pos（样本下标，允许小数）处取值，越界夹持。
[[nodiscard]] inline double sample_at(std::span<const double> x, double pos,
                                      ResampleMethod method = ResampleMethod::linear) noexcept {
    if (x.empty()) return 0.0;
    switch (method) {
        case ResampleMethod::nearest:
            return detail::sample_nearest(x, pos);
        case ResampleMethod::linear:
            return detail::sample_linear(x, pos);
        case ResampleMethod::cubic:
            return detail::sample_cubic(x, pos);
        case ResampleMethod::sinc:
            return detail::sample_sinc(x, pos);
    }
    return detail::sample_linear(x, pos);
}

/// 重采样到 out_n 个点，位置按端点对齐映射：pos_i = i·(n−1)/(out_n−1)。
[[nodiscard]] inline std::vector<double> resample(std::span<const double> in, std::size_t out_n,
                                                  ResampleMethod method = ResampleMethod::linear) {
    if (in.empty() || out_n == 0) return {};
    std::vector<double> out(out_n, 0.0);
    if (in.size() == 1) {
        std::fill(out.begin(), out.end(), in.front());
        return out;
    }
    if (out_n == 1) {
        out[0] = in.front();
        return out;
    }
    const double step = static_cast<double>(in.size() - 1) / static_cast<double>(out_n - 1);
    for (std::size_t i = 0; i < out_n; ++i) {
        out[i] = sample_at(in, static_cast<double>(i) * step, method);
    }
    return out;
}

/// 按 L/M 有理倍率重采样（窗 sinc 多相，taps 为每侧低采样率样本数）。
/// 输出长度 = ceil(n·L/M)。cutoff = min(1/L, 1/M)/2（相对原始采样率），
/// 传 cutoff > 0 可覆盖（单位同样相对原始采样率，0.5 即奈奎斯特）。
[[nodiscard]] inline std::vector<double> resample_rational(std::span<const double> in,
                                                           std::size_t up, std::size_t down,
                                                           std::size_t taps = 16,
                                                           double cutoff = 0.0) {
    if (in.empty() || up == 0 || down == 0 || taps == 0) return {};
    const std::size_t n = in.size();
    const std::size_t out_n = (n * up + down - 1) / down;

    const double l = static_cast<double>(up);
    const double m = static_cast<double>(down);
    double fc = cutoff > 0.0 ? cutoff : 0.5 * std::min(1.0 / l, 1.0 / m);  // 周期/样本
    if (fc <= 0.0 || fc >= 0.5) fc = std::min(fc, 0.5 - 1e-12);
    const double omega = 2.0 * 3.14159265358979323846 * fc;  // 相对低采样率的角频率

    // 低通核定义在**原始采样率**上：h(τ) = 2fc·sinc(2fcτ)·w(τ)，τ 以低采样率样本计。
    const double half = static_cast<double>(taps);
    auto kernel_at = [&](double tau) noexcept -> double {
        if (std::abs(tau) >= half) return 0.0;
        const double x = omega * tau;  // = 2π fc τ
        const double sinc = (x == 0.0) ? 1.0 : std::sin(x) / x;
        const double w = 0.5 + 0.5 * std::cos(3.14159265358979323846 * tau / half);
        return sinc * w;
    };

    std::vector<double> out(out_n, 0.0);
    for (std::size_t j = 0; j < out_n; ++j) {
        // 输出样本 j 在低采样率坐标下的位置
        const double center = static_cast<double>(j) * m / l;
        const std::ptrdiff_t k0 = static_cast<std::ptrdiff_t>(std::ceil(center - half));
        const std::ptrdiff_t k1 = static_cast<std::ptrdiff_t>(std::floor(center + half));
        double num = 0.0;
        double den = 0.0;
        for (std::ptrdiff_t k = k0; k <= k1; ++k) {
            if (k < 0 || k >= static_cast<std::ptrdiff_t>(n)) continue;
            const double w = kernel_at(center - static_cast<double>(k));
            num += w * in[static_cast<std::size_t>(k)];
            den += w;
        }
        out[j] = (den != 0.0) ? num / den : sample_at(in, center, ResampleMethod::linear);
    }
    return out;
}

/// 整数倍降采样：先窗 sinc 低通（截止 1/(2·factor)），再按 factor 抽点。
[[nodiscard]] inline std::vector<double> decimate(std::span<const double> in, std::size_t factor,
                                                  std::size_t taps = 16) {
    if (factor <= 1) return std::vector<double>(in.begin(), in.end());
    return resample_rational(in, 1, factor, taps);
}

}  // namespace termchart::math::signal

#endif  // TERMCHART_MATH_SIGNAL_SIGNAL_RESAMPLE_HPP
