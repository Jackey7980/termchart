// math/numeric/pca.hpp —— 主成分分析 / 平面拟合 / OBB 轴（header-only）
//
// 为什么放在 math 而不是图表层：AutoViz 散点矩阵降维、点云 OBB、法向估计都要它，
// 但它们的共同前置只有"样本表 + 协方差 + 对称特征分解"。把这份数学留在 L1，
// 图表层就只负责取主成分画图（结构文档 5.7：不许在 chart 里再写一份协方差）。
//
// 口径：
//   * 样本为行主序 n×dim（每行一个样本）；
//   * 协方差用 n-1 归一（无偏），n < 2 时返回 ok=false；
//   * 主方向按特征值降序，符号已规范化（每行首个非零分量为正），保证跨平台一致。
#ifndef TERMCHART_MATH_NUMERIC_PCA_HPP
#define TERMCHART_MATH_NUMERIC_PCA_HPP

#include "termchart/math/matrix/mat_eigen.hpp"
#include "termchart/math/vec/vec2.hpp"
#include "termchart/math/vec/vec3.hpp"

#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

namespace termchart::math::numeric {

struct PcaResult {
    std::vector<double> mean;                       // 长度 dim
    std::vector<double> eigenvalues;                // 长度 k，降序
    std::vector<double> components;                 // k×dim 行主序，每行一个主方向
    std::vector<double> explained_variance_ratio;   // 长度 k
    bool ok = false;
};

// components == 0 表示取全部 dim 个主方向。
[[nodiscard]] inline PcaResult pca(std::span<const double> samples, std::size_t n_samples,
                                   std::size_t dim, std::size_t components = 0) {
    PcaResult out;
    if (n_samples < 2 || dim == 0 || samples.size() < n_samples * dim) return out;
    const std::size_t k = components == 0 ? dim : (components < dim ? components : dim);

    out.mean.assign(dim, 0.0);
    for (std::size_t i = 0; i < n_samples; ++i) {
        for (std::size_t d = 0; d < dim; ++d) out.mean[d] += samples[i * dim + d];
    }
    for (std::size_t d = 0; d < dim; ++d) out.mean[d] /= static_cast<double>(n_samples);

    std::vector<double> cov(dim * dim, 0.0);
    std::vector<double> centered(dim);
    for (std::size_t i = 0; i < n_samples; ++i) {
        for (std::size_t d = 0; d < dim; ++d) centered[d] = samples[i * dim + d] - out.mean[d];
        for (std::size_t a = 0; a < dim; ++a) {
            for (std::size_t b = a; b < dim; ++b) cov[a * dim + b] += centered[a] * centered[b];
        }
    }
    const double scale = 1.0 / static_cast<double>(n_samples - 1);
    for (std::size_t a = 0; a < dim; ++a) {
        for (std::size_t b = a; b < dim; ++b) {
            const double v = cov[a * dim + b] * scale;
            cov[a * dim + b] = v;
            cov[b * dim + a] = v;
        }
    }

    std::vector<double> values(dim);
    std::vector<double> vectors(dim * dim);
    if (!matrix::symmetric_eigen(cov, dim, values, vectors)) return out;
    matrix::sort_eigen_descending(values, vectors, dim);

    double total = 0.0;
    for (std::size_t i = 0; i < dim; ++i) total += values[i] > 0.0 ? values[i] : 0.0;

    out.eigenvalues.resize(k);
    out.components.assign(k * dim, 0.0);
    out.explained_variance_ratio.resize(k);
    for (std::size_t c = 0; c < k; ++c) {
        out.eigenvalues[c] = values[c];
        out.explained_variance_ratio[c] = total > 0.0 ? (values[c] > 0.0 ? values[c] : 0.0) / total : 0.0;
        for (std::size_t d = 0; d < dim; ++d) out.components[c * dim + d] = vectors[d * dim + c];
    }
    out.ok = true;
    return out;
}

// 把样本投影到前 k 个主方向上（结果 n×k 行主序，调用方自备缓冲）。
[[nodiscard]] inline bool pca_project(std::span<const double> samples, std::size_t n_samples,
                                      std::size_t dim, const PcaResult& model, std::span<double> out) {
    const std::size_t k = model.eigenvalues.size();
    if (!model.ok || n_samples == 0 || k == 0 || out.size() < n_samples * k) return false;
    for (std::size_t i = 0; i < n_samples; ++i) {
        for (std::size_t c = 0; c < k; ++c) {
            double acc = 0.0;
            for (std::size_t d = 0; d < dim; ++d) {
                acc += (samples[i * dim + d] - model.mean[d]) * model.components[c * dim + d];
            }
            out[i * k + c] = acc;
        }
    }
    return true;
}

// ── 点云平面拟合（最小特征值方向即法向） ────────────────────────────────
struct PlaneModel {
    vec::Vec3 normal{};
    vec::Vec3 centroid{};
    double offset = 0.0;  // normal · centroid
    double rms = 0.0;     // 点到平面的均方根距离
    bool ok = false;
};

[[nodiscard]] inline PlaneModel fit_plane(std::span<const vec::Vec3> points) {
    PlaneModel out;
    const std::size_t n = points.size();
    if (n < 3) return out;

    vec::Vec3 mean{};
    for (const vec::Vec3& p : points) mean += p;
    mean *= 1.0 / static_cast<double>(n);

    double cov[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    for (const vec::Vec3& p : points) {
        const vec::Vec3 d = p - mean;
        for (std::size_t a = 0; a < 3; ++a) {
            for (std::size_t b = 0; b < 3; ++b) cov[a * 3 + b] += d[a] * d[b];
        }
    }
    for (double& v : cov) v /= static_cast<double>(n);

    double values[3] = {0, 0, 0};
    double vectors[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    if (!matrix::symmetric_eigen(std::span<const double>(cov, 9), 3, std::span<double>(values, 3),
                                 std::span<double>(vectors, 9))) {
        return out;
    }
    matrix::sort_eigen_descending(std::span<double>(values, 3), std::span<double>(vectors, 9), 3);
    out.normal = vec::Vec3{vectors[0 * 3 + 2], vectors[1 * 3 + 2], vectors[2 * 3 + 2]}.normalized();
    out.centroid = mean;
    out.offset = out.normal.dot(mean);

    double acc = 0.0;
    for (const vec::Vec3& p : points) {
        const double d = out.normal.dot(p) - out.offset;
        acc += d * d;
    }
    out.rms = std::sqrt(acc / static_cast<double>(n));
    out.ok = true;
    return out;
}

// ── 点云 OBB（有向包围盒） ──────────────────────────────────────────────
struct ObbModel {
    vec::Vec3 center{};
    vec::Vec3 axes[3]{};     // 单位正交轴（长轴在前）
    double extents[3]{};     // 半长
    bool ok = false;
};

[[nodiscard]] inline ObbModel fit_obb(std::span<const vec::Vec3> points) {
    ObbModel out;
    const std::size_t n = points.size();
    if (n < 3) return out;

    vec::Vec3 mean{};
    for (const vec::Vec3& p : points) mean += p;
    mean *= 1.0 / static_cast<double>(n);

    double cov[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    for (const vec::Vec3& p : points) {
        const vec::Vec3 d = p - mean;
        for (std::size_t a = 0; a < 3; ++a) {
            for (std::size_t b = 0; b < 3; ++b) cov[a * 3 + b] += d[a] * d[b];
        }
    }
    for (double& v : cov) v /= static_cast<double>(n);

    double values[3] = {0, 0, 0};
    double vectors[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    if (!matrix::symmetric_eigen(std::span<const double>(cov, 9), 3, std::span<double>(values, 3),
                                 std::span<double>(vectors, 9))) {
        return out;
    }
    matrix::sort_eigen_descending(std::span<double>(values, 3), std::span<double>(vectors, 9), 3);

    for (std::size_t a = 0; a < 3; ++a) {
        out.axes[a] = vec::Vec3{vectors[0 * 3 + a], vectors[1 * 3 + a], vectors[2 * 3 + a]}.normalized();
    }
    double lo[3] = {1e300, 1e300, 1e300};
    double hi[3] = {-1e300, -1e300, -1e300};
    for (const vec::Vec3& p : points) {
        const vec::Vec3 d = p - mean;
        for (std::size_t a = 0; a < 3; ++a) {
            const double t = d.dot(out.axes[a]);
            if (t < lo[a]) lo[a] = t;
            if (t > hi[a]) hi[a] = t;
        }
    }
    vec::Vec3 center = mean;
    for (std::size_t a = 0; a < 3; ++a) {
        out.extents[a] = 0.5 * (hi[a] - lo[a]);
        center += out.axes[a] * (0.5 * (hi[a] + lo[a]));
    }
    out.center = center;
    out.ok = true;
    return out;
}

}  // namespace termchart::math::numeric

#endif  // TERMCHART_MATH_NUMERIC_PCA_HPP
