// math/matrix/matrix_solve.hpp —— LU / Cholesky / QR / 薄 SVD（header-only）
//
// 与 math/matrix/linalg.hpp 的分工：linalg 是编译进库的**一次性求解**最小集
// （multiply / inverse / solve / determinant）；本头补的是拟合与最小二乘需要的
// **可复用分解**（分解一次、右端项多次）与 SVD。两者不重复实现同一算法：
// 需要一次性解就调 linalg::solve，需要多次解才在这里分解。
//
// 约定（与 linalg 一致）：
//   * 行主序 span，n×n；尺寸不足返回 false 且不改出参；
//   * 奇异 / 非正定 / 不收敛 → false（fail-loud，不做静默正则化）；
//   * 薄 SVD 要求 m >= n（最小二乘的常见形状），否则返回 false。
#ifndef TERMCHART_MATH_MATRIX_MATRIX_SOLVE_HPP
#define TERMCHART_MATH_MATRIX_MATRIX_SOLVE_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace termchart::math::matrix {

// ── LU（部分选主元） ──────────────────────────────────────────────────────
struct LuFactors {
    std::vector<double> lu;        // 原地存放 L（单位下三角）与 U（上三角）
    std::vector<std::size_t> perm;  // 行置换：第 i 行来自原始 perm[i] 行
    std::size_t n = 0;
    int sign = 1;                  // 置换符号，行列式用
    bool ok = false;
};

[[nodiscard]] inline LuFactors lu_decompose(std::span<const double> a, std::size_t n) {
    LuFactors f;
    if (n == 0 || a.size() < n * n) return f;
    f.n = n;
    f.lu.assign(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(n * n));
    f.perm.resize(n);
    for (std::size_t i = 0; i < n; ++i) f.perm[i] = i;

    for (std::size_t k = 0; k < n; ++k) {
        std::size_t pivot = k;
        double best = std::abs(f.lu[k * n + k]);
        for (std::size_t i = k + 1; i < n; ++i) {
            const double v = std::abs(f.lu[i * n + k]);
            if (v > best) {
                best = v;
                pivot = i;
            }
        }
        if (!(best > 1e-300)) return f;  // 奇异
        if (pivot != k) {
            for (std::size_t j = 0; j < n; ++j) std::swap(f.lu[k * n + j], f.lu[pivot * n + j]);
            std::swap(f.perm[k], f.perm[pivot]);
            f.sign = -f.sign;
        }
        const double akk = f.lu[k * n + k];
        for (std::size_t i = k + 1; i < n; ++i) {
            const double factor = f.lu[i * n + k] / akk;
            f.lu[i * n + k] = factor;
            if (factor == 0.0) continue;
            for (std::size_t j = k + 1; j < n; ++j) f.lu[i * n + j] -= factor * f.lu[k * n + j];
        }
    }
    f.ok = true;
    return f;
}

[[nodiscard]] inline bool lu_solve(const LuFactors& f, std::span<const double> b, std::span<double> x) {
    if (!f.ok || b.size() < f.n || x.size() < f.n) return false;
    const std::size_t n = f.n;
    std::vector<double> y(n);
    for (std::size_t i = 0; i < n; ++i) {
        double acc = b[f.perm[i]];
        for (std::size_t j = 0; j < i; ++j) acc -= f.lu[i * n + j] * y[j];
        y[i] = acc;
    }
    for (std::size_t ii = n; ii-- > 0;) {
        double acc = y[ii];
        for (std::size_t j = ii + 1; j < n; ++j) acc -= f.lu[ii * n + j] * x[j];
        const double diag = f.lu[ii * n + ii];
        if (!(std::abs(diag) > 1e-300)) return false;
        x[ii] = acc / diag;
    }
    return true;
}

[[nodiscard]] inline double lu_determinant(const LuFactors& f) noexcept {
    if (!f.ok) return 0.0;
    double det = static_cast<double>(f.sign);
    for (std::size_t i = 0; i < f.n; ++i) det *= f.lu[i * f.n + i];
    return det;
}

// ── Cholesky（SPD） ─────────────────────────────────────────────────────
[[nodiscard]] inline bool cholesky(std::span<const double> a, std::size_t n, std::span<double> l) {
    if (n == 0 || a.size() < n * n || l.size() < n * n) return false;
    for (std::size_t i = 0; i < n * n; ++i) l[i] = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j <= i; ++j) {
            double acc = a[i * n + j];
            for (std::size_t k = 0; k < j; ++k) acc -= l[i * n + k] * l[j * n + k];
            if (i == j) {
                if (!(acc > 0.0) || !std::isfinite(acc)) return false;  // 非正定
                l[i * n + j] = std::sqrt(acc);
            } else {
                l[i * n + j] = acc / l[j * n + j];
            }
        }
    }
    return true;
}

// 解 A x = b（A 为对称正定，内部现做一次 Cholesky）。
// 传矩阵而不是传 L，避免调用方拿 A 当 L 传却仍"成功"返回的静默错解。
[[nodiscard]] inline bool cholesky_solve(std::span<const double> a, std::size_t n,
                                        std::span<const double> b, std::span<double> x) {
    if (n == 0 || a.size() < n * n || b.size() < n || x.size() < n) return false;
    std::vector<double> l(n * n);
    if (!cholesky(a, n, l)) return false;
    std::vector<double> y(n);
    for (std::size_t i = 0; i < n; ++i) {
        double acc = b[i];
        for (std::size_t j = 0; j < i; ++j) acc -= l[i * n + j] * y[j];
        const double d = l[i * n + i];
        if (d == 0.0) return false;
        y[i] = acc / d;
    }
    for (std::size_t ii = n; ii-- > 0;) {
        double acc = y[ii];
        for (std::size_t j = ii + 1; j < n; ++j) acc -= l[j * n + ii] * x[j];
        const double d = l[ii * n + ii];
        if (d == 0.0) return false;
        x[ii] = acc / d;
    }
    return true;
}

// ── Householder QR（m×n，m >= n） ───────────────────────────────────────
// 输出薄 Q（m×n）与 R（n×n）。A = Q R。
[[nodiscard]] inline bool qr_householder(std::span<const double> a, std::size_t m, std::size_t n,
                                        std::span<double> q, std::span<double> r) {
    if (m == 0 || n == 0 || m < n || a.size() < m * n || q.size() < m * n || r.size() < n * n) {
        return false;
    }
    std::vector<double> w(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(m * n));
    double amax = 0.0;
    for (std::size_t i = 0; i < m * n; ++i) amax = std::max(amax, std::abs(a[i]));
    if (!(amax > 0.0) || !std::isfinite(amax)) return false;
    const double rank_tol = 1e-13 * amax;

    // 记录每个反射子（v, 2/vᵀv），反射子只作用在行 k..m-1 上。
    std::vector<std::vector<double>> reflectors;
    std::vector<double> betas;
    reflectors.reserve(n);
    betas.reserve(n);

    for (std::size_t k = 0; k < n; ++k) {
        double norm = 0.0;
        for (std::size_t i = k; i < m; ++i) norm += w[i * n + k] * w[i * n + k];
        norm = std::sqrt(norm);
        if (!(norm > rank_tol)) return false;  // 秩亏
        const double alpha = w[k * n + k] >= 0.0 ? -norm : norm;
        std::vector<double> v(m, 0.0);
        for (std::size_t i = k; i < m; ++i) v[i] = w[i * n + k];
        v[k] -= alpha;
        double vnorm = 0.0;
        for (std::size_t i = k; i < m; ++i) vnorm += v[i] * v[i];
        if (!(vnorm > 0.0)) return false;
        const double beta = 2.0 / vnorm;
        for (std::size_t j = k; j < n; ++j) {
            double dot = 0.0;
            for (std::size_t i = k; i < m; ++i) dot += v[i] * w[i * n + j];
            const double c = beta * dot;
            for (std::size_t i = k; i < m; ++i) w[i * n + j] -= c * v[i];
        }
        reflectors.push_back(std::move(v));
        betas.push_back(beta);
    }

    // Q = H₀ H₁ … Hₙ₋₁ I：反射子是*左乘*到 A 上得到 R 的，所以累积 Q 时要倒序作用。
    for (std::size_t i = 0; i < m * n; ++i) q[i] = 0.0;
    for (std::size_t i = 0; i < n; ++i) q[i * n + i] = 1.0;
    for (std::size_t kk = n; kk-- > 0;) {
        const std::vector<double>& v = reflectors[kk];
        const double beta = betas[kk];
        for (std::size_t j = 0; j < n; ++j) {
            double dot = 0.0;
            for (std::size_t i = kk; i < m; ++i) dot += v[i] * q[i * n + j];
            const double c = beta * dot;
            for (std::size_t i = kk; i < m; ++i) q[i * n + j] -= c * v[i];
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) r[i * n + j] = i <= j ? w[i * n + j] : 0.0;
    }
    return true;
}

// 最小二乘：min ||A x - b||₂，A 为 m×n（m >= n）。
[[nodiscard]] inline bool least_squares(std::span<const double> a, std::size_t m, std::size_t n,
                                        std::span<const double> b, std::span<double> x) {
    if (m < n || b.size() < m || x.size() < n) return false;
    std::vector<double> q(m * n);
    std::vector<double> r(n * n);
    if (!qr_householder(a, m, n, q, r)) return false;
    for (std::size_t i = 0; i < n; ++i) {
        double acc = 0.0;
        for (std::size_t k = 0; k < m; ++k) acc += q[k * n + i] * b[k];
        x[i] = acc;
    }
    // 回代 R x = Qᵀ b
    for (std::size_t ii = n; ii-- > 0;) {
        double acc = x[ii];
        for (std::size_t j = ii + 1; j < n; ++j) acc -= r[ii * n + j] * x[j];
        const double d = r[ii * n + ii];
        if (!(std::abs(d) > 1e-300)) return false;
        x[ii] = acc / d;
    }
    return true;
}

// ── 薄 SVD（单边 Jacobi） ────────────────────────────────────────────────
// A = U diag(s) Vᵀ；U 为 m×n，s 长度 n，V 为 n×n。要求 m >= n。
// 奇异值降序；U 的每列首个非零分量为正（golden 需要确定符号）。
[[nodiscard]] inline bool thin_svd(std::span<const double> a, std::size_t m, std::size_t n,
                                   std::span<double> u, std::span<double> s, std::span<double> v,
                                   int max_sweeps = 60) {
    if (m == 0 || n == 0 || m < n || a.size() < m * n || u.size() < m * n || s.size() < n ||
        v.size() < n * n) {
        return false;
    }
    std::vector<double> w(a.begin(), a.begin() + static_cast<std::ptrdiff_t>(m * n));
    std::vector<double> vv(n * n, 0.0);
    for (std::size_t i = 0; i < n; ++i) vv[i * n + i] = 1.0;
    constexpr double eps = std::numeric_limits<double>::epsilon();

    for (int sweep = 0; sweep < max_sweeps; ++sweep) {
        bool rotated = false;
        for (std::size_t p = 0; p < n; ++p) {
            for (std::size_t q = p + 1; q < n; ++q) {
                double alpha = 0.0;
                double beta = 0.0;
                double gamma = 0.0;
                for (std::size_t i = 0; i < m; ++i) {
                    const double wp = w[i * n + p];
                    const double wq = w[i * n + q];
                    alpha += wp * wp;
                    beta += wq * wq;
                    gamma += wp * wq;
                }
                if (std::abs(gamma) <= eps * std::sqrt(alpha * beta) || gamma == 0.0) continue;
                rotated = true;
                const double zeta = (beta - alpha) / (2.0 * gamma);
                const double sign = zeta >= 0.0 ? 1.0 : -1.0;
                const double t = sign / (std::abs(zeta) + std::sqrt(1.0 + zeta * zeta));
                const double c = 1.0 / std::sqrt(1.0 + t * t);
                const double sn = c * t;
                for (std::size_t i = 0; i < m; ++i) {
                    const double wp = w[i * n + p];
                    const double wq = w[i * n + q];
                    w[i * n + p] = c * wp - sn * wq;
                    w[i * n + q] = sn * wp + c * wq;
                }
                for (std::size_t i = 0; i < n; ++i) {
                    const double vp = vv[i * n + p];
                    const double vq = vv[i * n + q];
                    vv[i * n + p] = c * vp - sn * vq;
                    vv[i * n + q] = sn * vp + c * vq;
                }
            }
        }
        if (!rotated) break;
        if (sweep == max_sweeps - 1) return false;
    }

    // 列范数即奇异值；列归一化即 U。
    std::vector<double> sv(n);
    std::vector<std::size_t> order(n);
    for (std::size_t j = 0; j < n; ++j) {
        double acc = 0.0;
        for (std::size_t i = 0; i < m; ++i) acc += w[i * n + j] * w[i * n + j];
        sv[j] = std::sqrt(acc);
        order[j] = j;
    }
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            if (sv[order[j]] > sv[order[i]]) std::swap(order[i], order[j]);
        }
    }
    for (std::size_t j = 0; j < n; ++j) {
        const std::size_t src = order[j];
        s[j] = sv[src];
        for (std::size_t i = 0; i < m; ++i) {
            u[i * n + j] = sv[src] > 0.0 ? w[i * n + src] / sv[src] : 0.0;
        }
        for (std::size_t i = 0; i < n; ++i) v[i * n + j] = vv[i * n + src];
        // 符号规范：U 列首个非零分量为正，V 列同步取反。
        for (std::size_t i = 0; i < m; ++i) {
            const double x = u[i * n + j];
            if (x == 0.0) continue;
            if (x < 0.0) {
                for (std::size_t r = 0; r < m; ++r) u[r * n + j] = -u[r * n + j];
                for (std::size_t r = 0; r < n; ++r) v[r * n + j] = -v[r * n + j];
            }
            break;
        }
    }
    return true;
}

}  // namespace termchart::math::matrix

#endif  // TERMCHART_MATH_MATRIX_MATRIX_SOLVE_HPP
