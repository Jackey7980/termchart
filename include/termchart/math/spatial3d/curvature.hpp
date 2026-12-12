// curvature.hpp —— 离散曲率（header-only）
//
// 走 Meyer 的 Laplace–Beltrami 框架，不拟合局部二次曲面（那个对不规则采样更脆）：
//   * 平均曲率法向： H·n = (1 / 2A) Σ_j (cot α_ij + cot β_ij)(p_j − p_i)
//   * 高斯曲率：     K = (2π − Σ 角度) / A（角亏）
//   * 主曲率：       κ₁,₂ = H ± √(H² − K)
// 面积 A 用混合面积（锐角三角形取 Voronoi 面积，钝角三角形取 半/四分之一面积）——
// 直接拿三角形面积均分会在不规则网格上把曲率估歪 2–3 倍。
//
// 平均曲率符号跟顶点法线走：法线朝外时，凸处 H < 0（球面外侧为正曲率但 H 为负），
// 与 Meyer 原文一致。上游要"凸为正"就自己取负。
#ifndef TERMCHART_MATH_SPATIAL3D_CURVATURE_HPP
#define TERMCHART_MATH_SPATIAL3D_CURVATURE_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

struct CurvatureField {
    std::vector<double> mean;       // 平均曲率 H（带符号，沿法线方向）
    std::vector<double> gaussian;   // 高斯曲率 K
    std::vector<double> k_max;      // 主曲率大者
    std::vector<double> k_min;      // 主曲率小者
    std::vector<Vec3> normals;      // 本函数实际用到的法线（调用方给或内部估）
    std::vector<double> mix_area;   // 混合面积（补测/调试用）

    [[nodiscard]] bool empty() const noexcept { return mean.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return mean.size(); }
};

namespace detail {

// 顶点法线：面法线按面积加权累加（面积已隐含在叉积长度里）。
inline std::vector<Vec3> area_weighted_normals(const Mesh3& mesh) {
    std::vector<Vec3> normals(mesh.positions.size(), Vec3{});
    const std::size_t tri_count = mesh.indices.size() / 3;
    for (std::size_t t = 0; t < tri_count; ++t) {
        const std::uint32_t i0 = mesh.indices[t * 3 + 0];
        const std::uint32_t i1 = mesh.indices[t * 3 + 1];
        const std::uint32_t i2 = mesh.indices[t * 3 + 2];
        const Vec3 fn = cross(mesh.positions[i1] - mesh.positions[i0], mesh.positions[i2] - mesh.positions[i0]);
        normals[i0] += fn;
        normals[i1] += fn;
        normals[i2] += fn;
    }
    for (Vec3& n : normals) {
        const double len = n.length();
        n = (len > 1e-12) ? Vec3{n.x / len, n.y / len, n.z / len} : Vec3{0.0, 0.0, 1.0};
    }
    return normals;
}

// 三角形在顶点 a 处的余切（cot of the angle at a）。
inline double cot_angle(const Vec3& a, const Vec3& b, const Vec3& c) {
    const Vec3 e1 = b - a;
    const Vec3 e2 = c - a;
    const Vec3 cr = cross(e1, e2);
    const double sin_area2 = cr.length();
    if (!(sin_area2 > 1e-300)) return 0.0;
    return e1.dot(e2) / sin_area2;  // cot = cos/sin = (e1·e2)/|e1×e2|
}

}  // namespace detail

// normals 可为空（内部按面积加权估）；非空时必须与顶点数一致。
inline CurvatureField mesh_curvature(const Mesh3& mesh, const std::vector<Vec3>& normals = {}) {
    CurvatureField out;
    const std::size_t vertex_count = mesh.positions.size();
    if (vertex_count == 0) return out;

    out.normals = (normals.size() == vertex_count) ? normals : detail::area_weighted_normals(mesh);
    out.mean.assign(vertex_count, 0.0);
    out.gaussian.assign(vertex_count, 0.0);
    out.k_max.assign(vertex_count, 0.0);
    out.k_min.assign(vertex_count, 0.0);
    out.mix_area.assign(vertex_count, 0.0);

    // 曲率法向累加器（Δp）与角亏累加器。
    std::vector<Vec3> laplace(vertex_count, Vec3{});
    std::vector<double> angle_sum(vertex_count, 0.0);

    const std::size_t tri_count = mesh.indices.size() / 3;
    for (std::size_t t = 0; t < tri_count; ++t) {
        const std::uint32_t v[3] = {mesh.indices[t * 3 + 0], mesh.indices[t * 3 + 1],
                                    mesh.indices[t * 3 + 2]};
        if (v[0] >= vertex_count || v[1] >= vertex_count || v[2] >= vertex_count) continue;
        const Vec3& p0 = mesh.positions[v[0]];
        const Vec3& p1 = mesh.positions[v[1]];
        const Vec3& p2 = mesh.positions[v[2]];

        const Vec3 e01 = p1 - p0;
        const Vec3 e02 = p2 - p0;
        const Vec3 e12 = p2 - p1;
        const double area2 = cross(e01, e02).length();
        const double area = area2 * 0.5;
        if (!(area > 1e-300)) continue;

        // 三个内角与余切。
        const double cot0 = e01.dot(e02) / area2;
        const double cot1 = (-e01).dot(e12) / area2;
        const double cot2 = (p0 - p2).dot(p1 - p2) / area2;

        const double a01 = e01.length();
        const double a02 = e02.length();
        const double a12 = e12.length();

        // 余弦值判断是否为钝角三角形。
        const double cos0 = e01.dot(e02) / std::fmax(1e-300, a01 * a02);
        const double cos1 = (-e01).dot(e12) / std::fmax(1e-300, a01 * a12);
        const double cos2 = (p0 - p2).dot(p1 - p2) / std::fmax(1e-300, a02 * a12);

        if (cos0 < 0.0 || cos1 < 0.0 || cos2 < 0.0) {
            // 钝角三角形：钝角顶点取 area/2，其余取 area/4。
            for (int k = 0; k < 3; ++k) {
                const double cosk = (k == 0) ? cos0 : (k == 1 ? cos1 : cos2);
                out.mix_area[v[k]] += (cosk < 0.0) ? area * 0.5 : area * 0.25;
            }
        } else {
            // 锐角：Voronoi 面积。
            out.mix_area[v[0]] += (a01 * a01 * cot2 + a02 * a02 * cot1) / 8.0;
            out.mix_area[v[1]] += (a01 * a01 * cot2 + a12 * a12 * cot0) / 8.0;
            out.mix_area[v[2]] += (a02 * a02 * cot1 + a12 * a12 * cot0) / 8.0;
        }

        // 角亏用的内角。
        angle_sum[v[0]] += std::acos(std::clamp(cos0, -1.0, 1.0));
        angle_sum[v[1]] += std::acos(std::clamp(cos1, -1.0, 1.0));
        angle_sum[v[2]] += std::acos(std::clamp(cos2, -1.0, 1.0));

        // 曲率法向：边 (i,j) 的权重取该边对角的余切（单个三角形内只有一个对角顶点）。
        // 顶点 0：边 (0,1) 的对角是顶点 2 → cot2；边 (0,2) 的对角是顶点 1 → cot1。
        laplace[v[0]] += (p1 - p0) * cot2 + (p2 - p0) * cot1;
        laplace[v[1]] += (p0 - p1) * cot2 + (p2 - p1) * cot0;
        laplace[v[2]] += (p0 - p2) * cot1 + (p1 - p2) * cot0;
    }

    constexpr double kTwoPi = 6.283185307179586476925286766559;
    for (std::size_t v = 0; v < vertex_count; ++v) {
        const double area = out.mix_area[v];
        if (!(area > 1e-300)) {
            out.mean[v] = 0.0;
            out.gaussian[v] = 0.0;
            out.k_max[v] = 0.0;
            out.k_min[v] = 0.0;
            continue;
        }
        // Δp = laplace/(2A) 满足 Δp = 2H·n，所以 H = (Δp·n)/2——
        // 少的这一半很要命：漏掉就是 2 倍曲率，球面会算出 −2 而不是 −1。
        const Vec3 laplace_beltrami = laplace[v] / (2.0 * area);
        const double h = 0.5 * laplace_beltrami.dot(out.normals[v]);
        out.mean[v] = h;
        out.gaussian[v] = (kTwoPi - angle_sum[v]) / area;
        const double disc = std::fmax(0.0, h * h - out.gaussian[v]);
        const double root = std::sqrt(disc);
        out.k_max[v] = h + root;
        out.k_min[v] = h - root;
    }
    return out;
}

// 曲率场 → 供着色用的标量（0..1 归一）。type 选曲率种类，clip 为分位裁剪（1% 与 99%）。
enum class CurvatureKind { mean, gaussian, k_max, k_min };

[[nodiscard]] inline std::vector<double> normalize_curvature(const CurvatureField& field,
                                                             CurvatureKind kind = CurvatureKind::mean,
                                                             double clip = 0.02) {
    const std::vector<double>* src = nullptr;
    switch (kind) {
        case CurvatureKind::mean: src = &field.mean; break;
        case CurvatureKind::gaussian: src = &field.gaussian; break;
        case CurvatureKind::k_max: src = &field.k_max; break;
        case CurvatureKind::k_min: src = &field.k_min; break;
    }
    std::vector<double> out;
    if (src == nullptr || src->empty()) return out;
    std::vector<double> sorted = *src;
    std::sort(sorted.begin(), sorted.end());
    const double lo_q = std::clamp(clip, 0.0, 0.5);
    const std::size_t lo_i = static_cast<std::size_t>(lo_q * static_cast<double>(sorted.size() - 1));
    const std::size_t hi_i = sorted.size() - 1 - lo_i;
    const double lo = sorted[lo_i];
    const double hi = sorted[hi_i];
    const double span = (hi - lo > 1e-300) ? (hi - lo) : 1.0;
    out.resize(src->size());
    for (std::size_t i = 0; i < src->size(); ++i) {
        out[i] = std::clamp(((*src)[i] - lo) / span, 0.0, 1.0);
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_CURVATURE_HPP
