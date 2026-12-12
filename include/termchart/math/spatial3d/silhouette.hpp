// silhouette.hpp —— 轮廓线（header-only）
//
// 轮廓边 = 两侧面朝向观察者的符号不同的边。两种口径：
//   * faceted：用面法线判朝向。硬边网格（多面体）的正确做法，轮廓是折线；
//   * smooth：用顶点法线判朝向，边两端符号不同即为轮廓。平滑网格上能得到连续的
//     一圈轮廓，代价是轮廓位置受法线插值影响（与渲染器的 silhouette 一致）。
//
// view_dir 约定：**从观察者指向场景**。dots > 0 即背面（朝远处）。透视版本用
// (eye − p) 逐点替换常量方向，因此需要把每个候选的参考点取在面重心上。
#ifndef TERMCHART_MATH_SPATIAL3D_SILHOUETTE_HPP
#define TERMCHART_MATH_SPATIAL3D_SILHOUETTE_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/feature.hpp"
#include "termchart/math/spatial3d/mesh.hpp"

namespace termchart::math::spatial3d {

namespace detail {

inline std::vector<Vec3> face_normals_unit(const Mesh3& mesh) {
    const std::size_t tri_count = mesh.indices.size() / 3;
    std::vector<Vec3> out(tri_count, Vec3{0.0, 0.0, 1.0});
    for (std::size_t t = 0; t < tri_count; ++t) {
        const Vec3& p0 = mesh.positions[mesh.indices[t * 3 + 0]];
        const Vec3& p1 = mesh.positions[mesh.indices[t * 3 + 1]];
        const Vec3& p2 = mesh.positions[mesh.indices[t * 3 + 2]];
        const Vec3 n = cross(p1 - p0, p2 - p0);
        const double len = n.length();
        out[t] = (len > 1e-12) ? Vec3{n.x / len, n.y / len, n.z / len} : Vec3{0.0, 0.0, 1.0};
    }
    return out;
}

// 从"两侧面朝向不同"的边集里挑轮廓。
inline std::vector<Edge> silhouette_from_facing(
    const std::map<Edge, std::pair<std::uint32_t, std::uint32_t>>& edge_faces,
    const std::vector<std::uint8_t>& front) {
    std::vector<Edge> out;
    constexpr std::uint32_t kNoFace = 0xffffffffu;
    for (const auto& [edge, faces] : edge_faces) {
        if (faces.second == kNoFace) continue;  // 边界边不是轮廓（由 feature 给）
        if (front[faces.first] != front[faces.second]) out.push_back(edge);
    }
    return out;
}

}  // namespace detail

// 面法线口径（正交视角）。
inline std::vector<Edge> silhouette_edges(const Mesh3& mesh, const Vec3& view_dir) {
    const std::size_t tri_count = mesh.indices.size() / 3;
    if (tri_count == 0) return {};
    const std::vector<Vec3> normals = detail::face_normals_unit(mesh);
    std::vector<std::uint8_t> front(tri_count, 0);
    for (std::size_t t = 0; t < tri_count; ++t) {
        // view_dir 从观察者指向场景：dot < 0 表示面朝观察者。
        front[t] = normals[t].dot(view_dir) < 0.0 ? 1 : 0;
    }
    const auto edge_faces = detail::build_edge_faces(mesh, 0xffffffffu);
    return detail::silhouette_from_facing(edge_faces, front);
}

// 面法线口径（透视视角）：逐面用"面重心 → 眼睛"的方向判朝向。
inline std::vector<Edge> silhouette_edges_perspective(const Mesh3& mesh, const Vec3& eye) {
    const std::size_t tri_count = mesh.indices.size() / 3;
    if (tri_count == 0) return {};
    const std::vector<Vec3> normals = detail::face_normals_unit(mesh);
    std::vector<std::uint8_t> front(tri_count, 0);
    for (std::size_t t = 0; t < tri_count; ++t) {
        const Vec3& p0 = mesh.positions[mesh.indices[t * 3 + 0]];
        const Vec3& p1 = mesh.positions[mesh.indices[t * 3 + 1]];
        const Vec3& p2 = mesh.positions[mesh.indices[t * 3 + 2]];
        const Vec3 centroid{(p0.x + p1.x + p2.x) / 3.0, (p0.y + p1.y + p2.y) / 3.0,
                            (p0.z + p1.z + p2.z) / 3.0};
        const Vec3 to_eye = eye - centroid;
        front[t] = normals[t].dot(to_eye) > 0.0 ? 1 : 0;
    }
    const auto edge_faces = detail::build_edge_faces(mesh, 0xffffffffu);
    return detail::silhouette_from_facing(edge_faces, front);
}

// 顶点法线口径（平滑网格）：边两端朝向不同即轮廓。
// normals 为空时用面积加权法线（与 curvature 同一套），非空须与顶点数一致。
inline std::vector<Edge> silhouette_edges_smooth(const Mesh3& mesh, const Vec3& view_dir,
                                                const std::vector<Vec3>& normals = {}) {
    const std::size_t vertex_count = mesh.positions.size();
    if (vertex_count == 0) return {};
    std::vector<Vec3> n_use = normals;
    if (n_use.size() != vertex_count) n_use = detail::area_weighted_normals(mesh);

    std::vector<std::uint8_t> front(vertex_count, 0);
    for (std::size_t v = 0; v < vertex_count; ++v) {
        front[v] = n_use[v].dot(view_dir) < 0.0 ? 1 : 0;
    }
    const auto edge_faces = detail::build_edge_faces(mesh, 0xffffffffu);
    std::vector<Edge> out;
    constexpr std::uint32_t kNoFace = 0xffffffffu;
    for (const auto& [edge, faces] : edge_faces) {
        if (faces.second == kNoFace) continue;
        if (front[edge[0]] != front[edge[1]]) out.push_back(edge);
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SILHOUETTE_HPP
