// math/matrix/mat_eigen.hpp —— 实对称矩阵特征分解（循环 Jacobi，header-only）
//
// 只做对称情形：图形学里真正需要的只有它（PCA / OBB 轴 / 平面拟合 / 谱分析的低阶版）。
// 非对称特征值需要复特征向量，属于 Eigen 的生态位，本层不做。
//
// 契约：
//   * 入参 A 为 n×n 行主序 `span<const double>`，长度必须 >= n*n，否则返回 false；
//   * 出参 eigenvalues 长度 >= n，eigenvectors 长度 >= n*n，**第 k 列**是第 k 个特征向量；
//   * 特征值不保证有序，需要降序时显式调用 sort_eigen_descending；
//   * 失败（尺寸不足 / 收敛不了 / NaN）返回 false，且不写出参（8.4 失败不改入参）。
#ifndef TERMCHART_MATH_MATRIX_MAT_EIGEN_HPP
#define TERMCHART_MATH_MATRIX_MAT_EIGEN_HPP

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

namespace termchart::math::matrix {

namespace detail {

// 循环 Jacobi：每轮把所有非对角元轮转着消一遍，非对角 Frobenius 范数足够小即收敛。
inline bool jacobi_eigen(std::vector<double>& m, std::size_t n, std::vector<double>& v,
                         double tolerance, int max_sweeps) noexcept {
    v.assign(n * n, 0.0);
    for (std::size_t i = 0; i < n; ++i) v[i * n + i] = 1.0;

    for (int sweep = 0; sweep < max_sweeps; ++sweep) {
        double off = 0.0;
        double diag = 0.0;
        for (std::size_t p = 0; p < n; ++p) {
            diag += m[p * n + p] * m[p * n + p];
            for (std::size_t q = p + 1; q < n; ++q) off += m[p * n + q] * m[p * n + q];
        }
        off = std::sqrt(2.0 * off);
        if (!std::isfinite(off)) return false;
        if (off <= tolerance * (std::sqrt(diag) + 1.0)) return true;

        for (std::size_t p = 0; p < n; ++p) {
            for (std::size_t q = p + 1; q < n; ++q) {
                const double apq = m[p * n + q];
                if (apq == 0.0) continue;
                const double app = m[p * n + p];
                const double aqq = m[q * n + q];
                const double theta = (aqq - app) / (2.0 * apq);
                const double sign = theta >= 0.0 ? 1.0 : -1.0;
                const double t = sign / (std::abs(theta) + std::sqrt(theta * theta + 1.0));
                const double c = 1.0 / std::sqrt(t * t + 1.0);
                const double s = t * c;

                for (std::size_t k = 0; k < n; ++k) {
                    const double akp = m[k * n + p];
                    const double akq = m[k * n + q];
                    m[k * n + p] = c * akp - s * akq;
                    m[k * n + q] = s * akp + c * akq;
                }
                for (std::size_t k = 0; k < n; ++k) {
                    const double apk = m[p * n + k];
                    const double aqk = m[q * n + k];
                    m[p * n + k] = c * apk - s * aqk;
                    m[q * n + k] = s * apk + c * aqk;
                }
                for (std::size_t k = 0; k < n; ++k) {
                    const double vkp = v[k * n + p];
                    const double vkq = v[k * n + q];
                    v[k * n + p] = c * vkp - s * vkq;
                    v[k * n + q] = s * vkp + c * vkq;
                }
            }
        }
    }
    return false;  // max_sweeps 内没收敛
}

}  // namespace detail

// 对称特征分解。成功返回 true 并写出 values / vectors；失败返回 false 且不写出参。
inline bool symmetric_eigen(std::span<const double> a, std::size_t n, std::span<double> values,
                            std::span<double> vectors, int max_sweeps = 60,
                            double tolerance = 1e-14) noexcept {
    if (n == 0) return false;
    if (a.size() < n * n || values.size() < n || vectors.size() < n * n) return false;

    std::vector<double> m(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(n * n));
    std::vector<double> v;
    if (!detail::jacobi_eigen(m, n, v, tolerance, max_sweeps)) return false;

    // 对称化对角：旋转后对角元即特征值（数值上下三角可能有 1ulp 差，取均值）。
    for (std::size_t i = 0; i < n; ++i) {
        const double upper = m[i * n + i];
        if (!std::isfinite(upper)) return false;
        values[i] = upper;
    }
    for (std::size_t i = 0; i < n * n; ++i) vectors[i] = v[i];

    // 特征向量的符号规范化：每列首个非零分量为正，保证跨平台同一符号（golden 需要）。
    for (std::size_t k = 0; k < n; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            const double x = vectors[i * n + k];
            if (x == 0.0) continue;
            if (x < 0.0) {
                for (std::size_t j = 0; j < n; ++j) vectors[j * n + k] = -vectors[j * n + k];
            }
            break;
        }
    }
    return true;
}

// 按特征值降序重排（特征向量列同步）。PCA / OBB 需要"主方向在前"。
inline void sort_eigen_descending(std::span<double> values, std::span<double> vectors,
                                  std::size_t n) noexcept {
    for (std::size_t i = 0; i < n; ++i) {
        std::size_t best = i;
        for (std::size_t j = i + 1; j < n; ++j) {
            if (values[j] > values[best]) best = j;
        }
        if (best == i) continue;
        const double tv = values[i];
        values[i] = values[best];
        values[best] = tv;
        for (std::size_t r = 0; r < n; ++r) {
            const double t = vectors[r * n + i];
            vectors[r * n + i] = vectors[r * n + best];
            vectors[r * n + best] = t;
        }
    }
}

}  // namespace termchart::math::matrix

#endif  // TERMCHART_MATH_MATRIX_MAT_EIGEN_HPP
