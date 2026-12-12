// signal_convolve.hpp —— 卷积 / 相关（1D 直接 + FFT，2D 直接 + 可分离），header-only

//
// 口径（先钉死，免得和 scipy 对齐时来回返工）：
//   full:    y[i] = Σ_j x[j] · h[i−j]，长度 n + m − 1，两端零填充；
//   same:    full 的居中切片，长度 == x.size()，偏移 (m−1)/2；
//   valid:   y[i] = Σ_j x[i+j] · h[m−1−j]，长度 n − m + 1（m > n 时为空）。
// 相关 = 与**反转后的核**卷积，单独提供函数只为名字可读，不引入第二套语义。
//
// 直接法 vs FFT 的取舍（5.7）：m ≤ 64 走直接法（O(n·m) 但常数极小、无填充开销）；
// 否则走 FFT（O(N log N)，N 是 next_pow2(n+m−1)）。convolve_fft 不自动降级，
// 需要"自动选"用 convolve()。
//
// 失败形态：输入为空 → 返回空 vector / false；2D 尺寸不匹配 → false 且不写 out。
#ifndef TERMCHART_MATH_SIGNAL_SIGNAL_CONVOLVE_HPP
#define TERMCHART_MATH_SIGNAL_SIGNAL_CONVOLVE_HPP

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "termchart/math/signal/fft.hpp"

namespace termchart::math::signal {

enum class ConvolveMode {
    full,
    same,
    valid,
};

namespace detail {

/// full 卷积的原始结果（长度 n + m − 1）。
[[nodiscard]] inline std::vector<double> convolve_full_direct(std::span<const double> x,
                                                              std::span<const double> h) {
    const std::size_t n = x.size();
    const std::size_t m = h.size();
    if (n == 0 || m == 0) return {};
    std::vector<double> out(n + m - 1, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        const double xi = x[i];
        if (xi == 0.0) continue;  // 稀疏信号（补零后的序列）直接跳过
        for (std::size_t k = 0; k < m; ++k) out[i + k] += xi * h[k];
    }
    return out;
}

/// 把 full 结果按模式切出来。
[[nodiscard]] inline std::vector<double> slice_mode(std::vector<double> full, std::size_t n,
                                                    std::size_t m, ConvolveMode mode) {
    switch (mode) {
        case ConvolveMode::full:
            return full;
        case ConvolveMode::same: {
            const std::size_t offset = (m - 1) / 2;
            return std::vector<double>(full.begin() + static_cast<std::ptrdiff_t>(offset),
                                       full.begin() + static_cast<std::ptrdiff_t>(offset + n));
        }
        case ConvolveMode::valid: {
            if (m > n) return {};
            const std::size_t len = n - m + 1;
            return std::vector<double>(full.begin() + static_cast<std::ptrdiff_t>(m - 1),
                                       full.begin() + static_cast<std::ptrdiff_t>(m - 1 + len));
        }
    }
    return {};
}

}  // namespace detail

/// 直接法卷积。
[[nodiscard]] inline std::vector<double> convolve_direct(std::span<const double> x,
                                                         std::span<const double> h,
                                                         ConvolveMode mode = ConvolveMode::full) {
    if (x.empty() || h.empty()) return {};
    return detail::slice_mode(detail::convolve_full_direct(x, h), x.size(), h.size(), mode);
}

/// 相关：y[i] = Σ_j x[i+j] · h[j]（核不反转）。等价于与 h 的反转做卷积。
[[nodiscard]] inline std::vector<double> correlate_direct(std::span<const double> x,
                                                          std::span<const double> h,
                                                          ConvolveMode mode = ConvolveMode::full) {
    if (h.empty()) return {};
    std::vector<double> reversed(h.rbegin(), h.rend());
    return convolve_direct(x, reversed, mode);
}

/// FFT 卷积：零填充到 next_pow2(n + m − 1)，频域相乘后逆变换。
[[nodiscard]] inline std::vector<double> convolve_fft(std::span<const double> x,
                                                      std::span<const double> h,
                                                      ConvolveMode mode = ConvolveMode::full) {
    const std::size_t n = x.size();
    const std::size_t m = h.size();
    if (n == 0 || m == 0) return {};
    const std::size_t size = math::next_pow2(n + m - 1);

    std::vector<double> ar(size, 0.0), ai(size, 0.0), br(size, 0.0), bi(size, 0.0);
    for (std::size_t i = 0; i < n; ++i) ar[i] = x[i];
    for (std::size_t i = 0; i < m; ++i) br[i] = h[i];
    if (!math::fft(ar, ai, false) || !math::fft(br, bi, false)) return {};

    // 频域相乘（逐点复数乘法）
    for (std::size_t i = 0; i < size; ++i) {
        const double real = ar[i] * br[i] - ai[i] * bi[i];
        const double imag = ar[i] * bi[i] + ai[i] * br[i];
        ar[i] = real;
        ai[i] = imag;
    }
    if (!math::fft(ar, ai, true)) return {};

    std::vector<double> full(ar.begin(), ar.begin() + static_cast<std::ptrdiff_t>(n + m - 1));
    return detail::slice_mode(std::move(full), n, m, mode);
}

/// 按核长度自动选直接法 / FFT（切入点在 m == 64）。
[[nodiscard]] inline std::vector<double> convolve(std::span<const double> x,
                                                  std::span<const double> h,
                                                  ConvolveMode mode = ConvolveMode::full) {
    constexpr std::size_t kDirectLimit = 64;
    if (h.size() <= kDirectLimit) return convolve_direct(x, h, mode);
    return convolve_fft(x, h, mode);
}

// ---------------------------------------------------------------- 2D

/// 2D 卷积，核锚在中心 ((kr−1)/2, (kc−1)/2) 的坐标取整，边界零填充，输出与输入同尺寸。
/// 行主序 image/out 都是 rows×cols。
[[nodiscard]] inline bool convolve2d(std::span<const double> image, std::size_t rows,
                                     std::size_t cols, std::span<const double> kernel,
                                     std::size_t kernel_rows, std::size_t kernel_cols,
                                     std::span<double> out) {
    if (rows == 0 || cols == 0 || kernel_rows == 0 || kernel_cols == 0) return false;
    if (image.size() != rows * cols || kernel.size() != kernel_rows * kernel_cols) return false;
    if (out.size() != rows * cols) return false;

    const std::ptrdiff_t anchor_r = static_cast<std::ptrdiff_t>((kernel_rows - 1) / 2);
    const std::ptrdiff_t anchor_c = static_cast<std::ptrdiff_t>((kernel_cols - 1) / 2);
    for (std::size_t r = 0; r < rows; ++r) {
        for (std::size_t c = 0; c < cols; ++c) {
            double sum = 0.0;
            for (std::size_t kr = 0; kr < kernel_rows; ++kr) {
                const std::ptrdiff_t sr =
                    static_cast<std::ptrdiff_t>(r) + static_cast<std::ptrdiff_t>(kr) - anchor_r;
                if (sr < 0 || sr >= static_cast<std::ptrdiff_t>(rows)) continue;
                const double* row = image.data() + static_cast<std::size_t>(sr) * cols;
                const double* krow = kernel.data() + kr * kernel_cols;
                for (std::size_t kc = 0; kc < kernel_cols; ++kc) {
                    const std::ptrdiff_t sc = static_cast<std::ptrdiff_t>(c) +
                                              static_cast<std::ptrdiff_t>(kc) - anchor_c;
                    if (sc < 0 || sc >= static_cast<std::ptrdiff_t>(cols)) continue;
                    sum += row[static_cast<std::size_t>(sc)] * krow[kc];
                }
            }
            out[r * cols + c] = sum;
        }
    }
    return true;
}

/// 可分离卷积：先按行（kernel_y，沿行方向）再按列（kernel_x）分两遍。
/// 代价 O(rows·cols·(kr+kc)) 而不是 O(rows·cols·kr·kc)，高斯模糊必走这条。
[[nodiscard]] inline bool convolve_separable(std::span<const double> image, std::size_t rows,
                                             std::size_t cols, std::span<const double> kernel_x,
                                             std::span<const double> kernel_y,
                                             std::span<double> out) {
    if (rows == 0 || cols == 0 || kernel_x.empty() || kernel_y.empty()) return false;
    if (image.size() != rows * cols || out.size() != rows * cols) return false;

    // 先列方向（kernel_x 作用在列下标上），中间结果仍回写 out
    std::vector<double> temp(rows * cols, 0.0);
    const std::ptrdiff_t ax = static_cast<std::ptrdiff_t>((kernel_x.size() - 1) / 2);
    for (std::size_t r = 0; r < rows; ++r) {
        for (std::size_t c = 0; c < cols; ++c) {
            double sum = 0.0;
            for (std::size_t k = 0; k < kernel_x.size(); ++k) {
                const std::ptrdiff_t sc = static_cast<std::ptrdiff_t>(c) +
                                          static_cast<std::ptrdiff_t>(k) - ax;
                if (sc < 0 || sc >= static_cast<std::ptrdiff_t>(cols)) continue;
                sum += image[r * cols + static_cast<std::size_t>(sc)] * kernel_x[k];
            }
            temp[r * cols + c] = sum;
        }
    }

    const std::ptrdiff_t ay = static_cast<std::ptrdiff_t>((kernel_y.size() - 1) / 2);
    for (std::size_t r = 0; r < rows; ++r) {
        for (std::size_t c = 0; c < cols; ++c) {
            double sum = 0.0;
            for (std::size_t k = 0; k < kernel_y.size(); ++k) {
                const std::ptrdiff_t sr = static_cast<std::ptrdiff_t>(r) +
                                          static_cast<std::ptrdiff_t>(k) - ay;
                if (sr < 0 || sr >= static_cast<std::ptrdiff_t>(rows)) continue;
                sum += temp[static_cast<std::size_t>(sr) * cols + c] * kernel_y[k];
            }
            out[r * cols + c] = sum;
        }
    }
    return true;
}

/// 归一化一维高斯核（半径 radius，样本点 −radius..radius，长度 2·radius+1）。
/// 标准化到和为 1，供 convolve_separable 直接使用；sigma <= 0 返回空。
[[nodiscard]] inline std::vector<double> gaussian_kernel(double sigma, std::size_t radius) {
    if (!(sigma > 0.0)) return {};
    const std::size_t size = 2 * radius + 1;
    std::vector<double> kernel(size, 0.0);
    double total = 0.0;
    for (std::size_t i = 0; i < size; ++i) {
        const double x = static_cast<double>(static_cast<std::ptrdiff_t>(i) -
                                             static_cast<std::ptrdiff_t>(radius));
        const double value = std::exp(-(x * x) / (2.0 * sigma * sigma));
        kernel[i] = value;
        total += value;
    }
    if (total > 0.0) {
        for (double& value : kernel) value /= total;
    }
    return kernel;
}

}  // namespace termchart::math::signal

#endif  // TERMCHART_MATH_SIGNAL_SIGNAL_CONVOLVE_HPP
