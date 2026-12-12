// mesh_spectral.hpp —— 网格拉普拉斯特征模态（header-only）
//
// 求归一化图拉普拉斯 L_sym = I − D^{-1/2} W D^{-1/2} 的**最小几个非零特征值**对应的
// 特征向量。W 用余切权重（几何量，不是拓扑邻接），因此模态反映形状而不是连接关系。
//
// 为什么不直接对 L_sym 做幂迭代：幂迭代收敛到**最大**特征值，而我们要最小。于是改用
// A = I − L_sym 的幂迭代（A 与 L_sym 特征向量相同、特征值 1−λ 互为镜像），每求出一个
// 模态就对已求出的模态（含常数向量）做一次 Gram–Schmidt 正交化 —— 这是子空间迭代的
// 最简形式（power iteration with deflation），不需要 Lanczos/ARnoldi 的复杂度。
//
// 代价：收敛速度由相邻特征值的比值决定，模态越多越慢，且对近简并特征值会退化。
// 对"低频形变 / 图分割 / 聚类"这几个用途够用；要健壮的完整谱，请换 ARPACK 一类的实现。
#ifndef TERMCHART_MATH_SPATIAL3D_MESH_SPECTRAL_HPP
#define TERMCHART_MATH_SPATIAL3D_MESH_SPECTRAL_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/curvature.hpp"  // detail::cot_angle
#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

struct SpectralModes {
    // modes[k] 长度 = 顶点数，单位长度，符号已规范（最大绝对值分量为正）。
    // 不含常数向量；第 0 个是最小的非零特征值（Fiedler 向量）。
    std::vector<std::vector<double>> modes;
    std::vector<double> eigenvalues;  // L_sym 的特征值，升序，与 modes 对应
    int iterations = 0;
    bool converged = false;

    [[nodiscard]] bool empty() const noexcept { return modes.empty(); }
    [[nodiscard]] std::size_t mode_count() const noexcept { return modes.size(); }
};

namespace detail {

// 余切权重邻接（对称）：w_ij = (cot α + cot β) / 2，α、β 为共边两侧的对角。
inline std::vector<std::vector<std::pair<std::uint32_t, double>>> cotangent_weights(const Mesh3& mesh) {
    const std::size_t vertex_count = mesh.positions.size();
    std::vector<std::vector<std::pair<std::uint32_t, double>>> adj(vertex_count);
    const std::size_t tri_count = mesh.indices.size() / 3;
    for (std::size_t t = 0; t < tri_count; ++t) {
        const std::uint32_t v[3] = {mesh.indices[t * 3 + 0], mesh.indices[t * 3 + 1],
                                    mesh.indices[t * 3 + 2]};
        if (v[0] >= vertex_count || v[1] >= vertex_count || v[2] >= vertex_count) continue;
        const Vec3& p0 = mesh.positions[v[0]];
        const Vec3& p1 = mesh.positions[v[1]];
        const Vec3& p2 = mesh.positions[v[2]];
        const double cot[3] = {cot_angle(p0, p1, p2), cot_angle(p1, p0, p2),
                               cot_angle(p2, p0, p1)};
        // 边 (v0,v1) 的对角是 v2 → cot[2]，依此类推。
        const double w01 = 0.5 * cot[2];
        const double w12 = 0.5 * cot[0];
        const double w20 = 0.5 * cot[1];
        adj[v[0]].emplace_back(v[1], w01);
        adj[v[1]].emplace_back(v[0], w01);
        adj[v[1]].emplace_back(v[2], w12);
        adj[v[2]].emplace_back(v[1], w12);
        adj[v[2]].emplace_back(v[0], w20);
        adj[v[0]].emplace_back(v[2], w20);
    }
    return adj;
}

// 确定性初值：不依赖随机数，保证同一网格每次得到同一组模态。
inline std::vector<double> deterministic_seed(std::size_t n, int salt) {
    std::vector<double> x(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        const double t = static_cast<double>(i) + 1.0;
        x[i] = std::sin(t * (0.7 + 0.11 * static_cast<double>(salt))) +
               std::cos(t * (1.3 + 0.07 * static_cast<double>(salt)));
    }
    return x;
}

inline double dot_dense(const std::vector<double>& a, const std::vector<double>& b) {
    double s = 0.0;
    const std::size_t n = std::min(a.size(), b.size());
    for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
    return s;
}

inline void normalize_inplace(std::vector<double>& x) {
    const double norm = std::sqrt(dot_dense(x, x));
    if (norm > 1e-300) {
        const double inv = 1.0 / norm;
        for (double& v : x) v *= inv;
    }
}

}  // namespace detail

// mode_count：要算的非平凡模态数。max_iterations：每个模态的幂迭代上限。
inline SpectralModes laplacian_eigenmodes(const Mesh3& mesh, int mode_count = 4,
                                         int max_iterations = 300, double tolerance = 1e-9) {
    SpectralModes out;
    const std::size_t n = mesh.positions.size();
    if (n < 3 || mode_count <= 0) return out;

    out.converged = true;  // 下面任一模态未达 tolerance 就置 false

    const auto adj = detail::cotangent_weights(mesh);
    // 度 = 对角元（权重和）。余切权重在凹角处为负，度可能非正；退化顶点按 1 处理，
    // 否则 D^{-1/2} 会除零或翻号。
    std::vector<double> degree(n, 0.0);
    for (std::size_t v = 0; v < n; ++v) {
        double sum = 0.0;
        for (const auto& [u, w] : adj[v]) {
            (void)u;
            sum += w;
        }
        degree[v] = sum;
    }
    for (double& d : degree) {
        if (!(d > 1e-12)) d = 1.0;
    }

    // 算子 A = I − L_sym/2，其中 (L_sym x)_i = x_i − (1/√d_i) Σ w_ij/√d_j · x_j。
    // 归一化拉普拉斯的特征值 λ ∈ [0, 2]，故 A 的谱落在 [0, 1]：常数向量对应 A 的 1，
    // 其余模态对应 1 − λ/2。先做一次 deflation 去掉常数向量后，幂迭代就收敛到 λ 最小的
    // 非平凡模态。收敛速度因此由 λ_k 决定（1 − λ_k/2 越接近 1 越慢），这是这个方案
    // 最主要的性能特征。
    const auto apply = [&adj, &degree, n](const std::vector<double>& x, std::vector<double>& y) {
        for (std::size_t v = 0; v < n; ++v) {
            double acc = 0.0;
            for (const auto& [u, w] : adj[v]) acc += w * x[u] / std::sqrt(degree[u]);
            const double lx = x[v] - acc / std::sqrt(degree[v]);
            y[v] = x[v] - lx * 0.5;
        }
    };

    std::vector<std::vector<double>> basis;  // 已求出的模态（含常数向量）
    std::vector<double> constant(n, 1.0 / std::sqrt(static_cast<double>(n)));
    basis.push_back(constant);

    std::vector<double> y(n, 0.0);
    for (int m = 0; m < mode_count; ++m) {
        std::vector<double> x = detail::deterministic_seed(n, m);
        // 先正交化到已知子空间上（含常数向量），否则 x 会被常数向量吞掉。
        for (const std::vector<double>& b : basis) {
            const double proj = detail::dot_dense(x, b);
            for (std::size_t i = 0; i < n; ++i) x[i] -= proj * b[i];
        }
        detail::normalize_inplace(x);

        double rayleigh = 0.0;
        double residual = 1.0;
        int used = 0;
        for (int it = 0; it < max_iterations; ++it) {
            apply(x, y);
            for (const std::vector<double>& b : basis) {
                const double proj = detail::dot_dense(y, b);
                for (std::size_t i = 0; i < n; ++i) y[i] -= proj * b[i];
            }
            const double norm = std::sqrt(detail::dot_dense(y, y));
            if (!(norm > 1e-14)) break;  // 已无剩余分量（顶点数小于模态数）
            const double inv = 1.0 / norm;
            for (std::size_t i = 0; i < n; ++i) x[i] = y[i] * inv;

            apply(x, y);
            rayleigh = detail::dot_dense(x, y);
            residual = 0.0;
            for (std::size_t i = 0; i < n; ++i) {
                const double d = y[i] - rayleigh * x[i];
                residual += d * d;
            }
            residual = std::sqrt(residual);
            used = it + 1;
            if (residual < tolerance) break;
        }
        out.iterations += used;

        // 符号规范化：最大绝对值分量为正，避免相邻两次运行整体翻号。
        std::size_t arg = 0;
        double best = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            if (std::fabs(x[i]) > best) {
                best = std::fabs(x[i]);
                arg = i;
            }
        }
        if (best > 0.0 && x[arg] < 0.0) {
            for (double& v : x) v = -v;
        }

        out.modes.push_back(x);
        out.eigenvalues.push_back(std::clamp(2.0 * (1.0 - rayleigh), 0.0, 2.0));
        basis.push_back(std::move(x));
        if (!(residual < tolerance)) out.converged = false;  // 任一模态没收敛即整体未收敛
    }
    if (out.modes.empty()) out.converged = false;
    return out;
}

// 用前 use_modes 个模态坐标做确定性 k-means（初值取分位点，不用随机）。
// 返回每个顶点的簇号 [0, clusters)。
inline std::vector<int> spectral_cluster(const SpectralModes& modes, int clusters, int use_modes = 2,
                                        int iterations = 30) {
    if (modes.empty() || clusters <= 0) return {};
    const std::size_t n = modes.modes[0].size();
    const int dims = std::max(1, std::min(use_modes, static_cast<int>(modes.mode_count())));

    std::vector<double> coord(n * static_cast<std::size_t>(dims), 0.0);
    for (int k = 0; k < dims; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            coord[i * static_cast<std::size_t>(dims) + static_cast<std::size_t>(k)] =
                modes.modes[static_cast<std::size_t>(k)][i];
        }
    }

    // 初值：按第一维排序后等分取簇中心。
    std::vector<std::size_t> order(n);
    for (std::size_t i = 0; i < n; ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&coord, dims](std::size_t a, std::size_t b) {
        return coord[a * static_cast<std::size_t>(dims)] < coord[b * static_cast<std::size_t>(dims)];
    });

    std::vector<double> centers(static_cast<std::size_t>(clusters) * static_cast<std::size_t>(dims), 0.0);
    for (int c = 0; c < clusters; ++c) {
        const std::size_t pick = std::min(n - 1, static_cast<std::size_t>(
                                                      (static_cast<double>(c) + 0.5) * static_cast<double>(n) /
                                                      static_cast<double>(clusters)));
        for (int k = 0; k < dims; ++k) {
            centers[static_cast<std::size_t>(c) * static_cast<std::size_t>(dims) +
                    static_cast<std::size_t>(k)] = coord[order[pick] * static_cast<std::size_t>(dims) +
                                                        static_cast<std::size_t>(k)];
        }
    }

    std::vector<int> label(n, 0);
    for (int iter = 0; iter < iterations; ++iter) {
        bool changed = false;
        for (std::size_t i = 0; i < n; ++i) {
            int best_c = 0;
            double best_d = 1e300;
            for (int c = 0; c < clusters; ++c) {
                double d = 0.0;
                for (int k = 0; k < dims; ++k) {
                    const double delta =
                        coord[i * static_cast<std::size_t>(dims) + static_cast<std::size_t>(k)] -
                        centers[static_cast<std::size_t>(c) * static_cast<std::size_t>(dims) +
                                static_cast<std::size_t>(k)];
                    d += delta * delta;
                }
                if (d < best_d) {
                    best_d = d;
                    best_c = c;
                }
            }
            if (label[i] != best_c) {
                label[i] = best_c;
                changed = true;
            }
        }
        if (!changed) break;

        std::vector<double> sums(centers.size(), 0.0);
        std::vector<int> counts(static_cast<std::size_t>(clusters), 0);
        for (std::size_t i = 0; i < n; ++i) {
            ++counts[static_cast<std::size_t>(label[i])];
            for (int k = 0; k < dims; ++k) {
                sums[static_cast<std::size_t>(label[i]) * static_cast<std::size_t>(dims) +
                     static_cast<std::size_t>(k)] +=
                    coord[i * static_cast<std::size_t>(dims) + static_cast<std::size_t>(k)];
            }
        }
        for (int c = 0; c < clusters; ++c) {
            if (counts[static_cast<std::size_t>(c)] == 0) continue;  // 空簇保持原中心
            for (int k = 0; k < dims; ++k) {
                centers[static_cast<std::size_t>(c) * static_cast<std::size_t>(dims) +
                        static_cast<std::size_t>(k)] /=
                    static_cast<double>(counts[static_cast<std::size_t>(c)]);
            }
        }
    }
    return label;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_MESH_SPECTRAL_HPP
