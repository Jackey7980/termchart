// feature.hpp —— 特征线提取（header-only）
//
// 三类特征，输出都是**边集**（顶点对），供上层加粗/着色：
//   * 锐边（sharp）：相邻两面法线夹角超过阈值。这是"硬边"的几何定义，
//     与渲染里的 smoothing group 同一个判据；
//   * 边界环（boundary）：只被一个面引用的边；
//   * 脊/谷（ridge/valley）：沿主曲率方向曲率的局部极值。判定用"顶点曲率大于所有邻点"
//     这个保守形式 —— 真正的脊线要求沿**最大主曲率方向**求导，但那个方向在离散网格上
//     只能按切平面投影估，噪声比信号大。保守判据在规则网格上同样能出脊，且不会伪造。
//
// 所有判据都只看两侧面/邻点，不迭代、不生长，因此结果可复现且与遍历顺序无关
// （输出按 (min,max) 顶点对排序）。
#ifndef TERMCHART_MATH_SPATIAL3D_FEATURE_HPP
#define TERMCHART_MATH_SPATIAL3D_FEATURE_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/curvature.hpp"
#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

using Edge = std::array<std::uint32_t, 2>;  // 恒为 (min, max)

struct FeatureEdges {
    std::vector<Edge> sharp;
    std::vector<Edge> boundary;
    std::vector<Edge> ridge;
    std::vector<Edge> valley;

    [[nodiscard]] bool empty() const noexcept {
        return sharp.empty() && boundary.empty() && ridge.empty() && valley.empty();
    }
};

namespace detail {

inline Edge make_edge(std::uint32_t a, std::uint32_t b) {
    return Edge{std::min(a, b), std::max(a, b)};
}

// 边 → 两侧面索引。第三个及以后的引用记为非流形（只保留前两个）。
inline std::map<Edge, std::pair<std::uint32_t, std::uint32_t>> build_edge_faces(
    const Mesh3& mesh, std::uint32_t kNoFace) {
    std::map<Edge, std::pair<std::uint32_t, std::uint32_t>> out;
    const std::size_t tri_count = mesh.indices.size() / 3;
    for (std::size_t t = 0; t < tri_count; ++t) {
        const std::uint32_t v[3] = {mesh.indices[t * 3 + 0], mesh.indices[t * 3 + 1],
                                    mesh.indices[t * 3 + 2]};
        for (int k = 0; k < 3; ++k) {
            const Edge e = make_edge(v[k], v[(k + 1) % 3]);
            const auto it = out.find(e);
            if (it == out.end()) {
                out.emplace(e, std::make_pair(static_cast<std::uint32_t>(t), kNoFace));
            } else if (it->second.second == kNoFace) {
                it->second.second = static_cast<std::uint32_t>(t);
            }
        }
    }
    return out;
}

}  // namespace detail

// sharp_angle_deg：面法线夹角阈值（度）。0 会把所有折角都算成锐边，180 则一条不出。
inline FeatureEdges detect_features(const Mesh3& mesh, double sharp_angle_deg = 45.0,
                                    const CurvatureField* curvature = nullptr) {
    FeatureEdges out;
    const std::size_t vertex_count = mesh.positions.size();
    const std::size_t tri_count = mesh.indices.size() / 3;
    if (vertex_count == 0 || tri_count == 0) return out;

    std::vector<Vec3> face_normals(tri_count, Vec3{});
    for (std::size_t t = 0; t < tri_count; ++t) {
        const Vec3& p0 = mesh.positions[mesh.indices[t * 3 + 0]];
        const Vec3& p1 = mesh.positions[mesh.indices[t * 3 + 1]];
        const Vec3& p2 = mesh.positions[mesh.indices[t * 3 + 2]];
        const Vec3 n = cross(p1 - p0, p2 - p0);
        const double len = n.length();
        face_normals[t] = (len > 1e-12) ? Vec3{n.x / len, n.y / len, n.z / len} : Vec3{0.0, 0.0, 1.0};
    }

    constexpr std::uint32_t kNoFace = 0xffffffffu;
    const auto edge_faces = detail::build_edge_faces(mesh, kNoFace);
    const double cos_threshold = std::cos(sharp_angle_deg * 3.14159265358979323846 / 180.0);

    for (const auto& [edge, faces] : edge_faces) {
        if (faces.second == kNoFace) {
            out.boundary.push_back(edge);
            continue;
        }
        // 二面角：法线夹角超过阈值 → 锐边。用 dot 判，省 acos。
        if (face_normals[faces.first].dot(face_normals[faces.second]) < cos_threshold) {
            out.sharp.push_back(edge);
        }
    }

    // 脊/谷：需要曲率；不给就跳过（不自动算，避免默认路径上 O(n) 的意外开销）。
    if (curvature != nullptr && curvature->size() == vertex_count) {
        std::vector<std::vector<std::uint32_t>> neighbors(vertex_count);
        for (const auto& [edge, faces] : edge_faces) {
            (void)faces;
            neighbors[edge[0]].push_back(edge[1]);
            neighbors[edge[1]].push_back(edge[0]);
        }
        // 脊：k_max 在邻域内严格最大且为正；谷：k_min 严格最小且为负。
        for (std::size_t v = 0; v < vertex_count; ++v) {
            const std::vector<std::uint32_t>& nb = neighbors[v];
            if (nb.empty()) continue;
            const double kmax = curvature->k_max[v];
            const double kmin = curvature->k_min[v];
            bool ridge_peak = kmax > 0.0;
            bool valley_bottom = kmin < 0.0;
            for (std::uint32_t u : nb) {
                if (!(kmax > curvature->k_max[u])) ridge_peak = false;
                if (!(kmin < curvature->k_min[u])) valley_bottom = false;
                if (!ridge_peak && !valley_bottom) break;
            }
            if (ridge_peak) {
                for (std::uint32_t u : nb) out.ridge.push_back(detail::make_edge(static_cast<std::uint32_t>(v), u));
            }
            if (valley_bottom) {
                for (std::uint32_t u : nb) out.valley.push_back(detail::make_edge(static_cast<std::uint32_t>(v), u));
            }
        }
        // 去重 + 排序，保证输出与遍历顺序无关。
        const auto dedup = [](std::vector<Edge>& edges) {
            std::sort(edges.begin(), edges.end());
            edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
        };
        dedup(out.ridge);
        dedup(out.valley);
    }
    return out;
}

// 把边集转成线段（世界坐标对），直接可交给线渲染或 hlr。
[[nodiscard]] inline std::vector<std::pair<Vec3, Vec3>> edges_to_segments(const Mesh3& mesh,
                                                                         const std::vector<Edge>& edges) {
    std::vector<std::pair<Vec3, Vec3>> out;
    out.reserve(edges.size());
    for (const Edge& e : edges) {
        if (e[0] >= mesh.positions.size() || e[1] >= mesh.positions.size()) continue;
        out.emplace_back(mesh.positions[e[0]], mesh.positions[e[1]]);
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_FEATURE_HPP
