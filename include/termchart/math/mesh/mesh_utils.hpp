// mesh_utils —— math/mesh_utils.hpp —— 网格法线/切线/包围盒/边折叠辅助（header-only）
// math/mesh_utils.hpp —— 网格法线/切线/包围盒/边折叠辅助（header-only）
#ifndef TERMCHART_MATH_MESH_UTILS_HPP
#define TERMCHART_MATH_MESH_UTILS_HPP

#include <cstddef>
#include <vector>

#include "termchart/math/geom/aabb.hpp"
#include "termchart/math/mesh/mesh_prim.hpp"

namespace termchart::math::mesh {

// 面法线求和归一化；退化顶点保持零向量。
[[nodiscard]] inline std::vector<Point3> compute_normals(const Mesh& mesh) noexcept {
    std::vector<Point3> normals(mesh.vertices.size());
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const Point3& a = mesh.vertices[mesh.indices[i]];
        const Point3& b = mesh.vertices[mesh.indices[i + 1]];
        const Point3& c = mesh.vertices[mesh.indices[i + 2]];
        const Point3 face = vec::cross(b - a, c - a);
        normals[mesh.indices[i]] += face;
        normals[mesh.indices[i + 1]] += face;
        normals[mesh.indices[i + 2]] += face;
    }
    for (auto& normal : normals) {
        if (normal.length() > 0.0) normal = normal.normalized();
    }
    return normals;
}

// 用 (0,1,0) 作参考方向计算切线；与法线平行时退化零向量。
[[nodiscard]] inline std::vector<Point3> compute_tangents(const Mesh& mesh) noexcept {
    const auto normals = compute_normals(mesh);
    std::vector<Point3> tangents(mesh.vertices.size());
    const Point3 ref{0.0, 1.0, 0.0};
    for (std::size_t i = 0; i < normals.size(); ++i) {
        auto tangent = vec::cross(ref, normals[i]);
        if (tangent.length() > 0.0) tangent = tangent.normalized();
        tangents[i] = tangent;
    }
    return tangents;
}

[[nodiscard]] inline geom::Aabb2 bounds_xy(const Mesh& mesh) noexcept {
    geom::Aabb2 box;
    for (const auto& vertex : mesh.vertices) box.expand({vertex.x, vertex.y});
    return box;
}

// 去掉面积为零的三角形（退化三角形在光栅化阶段只会产生噪声）。
[[nodiscard]] inline Mesh remove_degenerate(const Mesh& mesh) noexcept {
    Mesh out = mesh;
    out.indices.clear();
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
        const Point3& a = mesh.vertices[mesh.indices[i]];
        const Point3& b = mesh.vertices[mesh.indices[i + 1]];
        const Point3& c = mesh.vertices[mesh.indices[i + 2]];
        if (vec::cross(b - a, c - a).length() > 1e-12) {
            out.indices.insert(out.indices.end(),
                               {mesh.indices[i], mesh.indices[i + 1], mesh.indices[i + 2]});
        }
    }
    return out;
}

}  // namespace termchart::math::mesh

#endif  // TERMCHART_MATH_MESH_UTILS_HPP
