// mesh.hpp —— 三角网格的通用容器（header-only）
//
// 索引化网格：(positions, indices) 分离存储。所有网格生成器（marching cubes /
// convex hull / subdivision）都产出这个类型，所有消费者（渲染、拾取、法线计算）
// 都只认它——这是 3D 管线里唯一的数据契约，避免每个算法自带一套顶点结构。
#ifndef TERMCHART_MATH_SPATIAL3D_MESH_HPP
#define TERMCHART_MATH_SPATIAL3D_MESH_HPP

#include <cmath>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "termchart/math/spatial3d/sphere.hpp"
#include "termchart/math/spatial3d/triangle.hpp"

namespace termchart::math::spatial3d {

struct Mesh3 {
    std::vector<Vec3> positions;
    std::vector<std::uint32_t> indices;  // 每 3 个一组

    [[nodiscard]] std::size_t triangle_count() const noexcept { return indices.size() / 3; }
    [[nodiscard]] bool empty() const noexcept { return indices.empty(); }

    [[nodiscard]] Triangle3 triangle(std::size_t i) const noexcept {
        const std::size_t b = i * 3;
        return {positions[indices[b]], positions[indices[b + 1]], positions[indices[b + 2]]};
    }

    void add_triangle(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
        indices.push_back(a);
        indices.push_back(b);
        indices.push_back(c);
    }

    void clear() noexcept {
        positions.clear();
        indices.clear();
    }

    // 顶点法线（面积加权平均面法线）。细分/光照用；退化三角形贡献零向量。
    [[nodiscard]] std::vector<Vec3> vertex_normals() const {
        std::vector<Vec3> normals(positions.size(), Vec3{0.0, 0.0, 0.0});
        for (std::size_t t = 0; t < triangle_count(); ++t) {
            const Triangle3 tri = triangle(t);
            const Vec3 fn = tri.normal_unnormalized();  // 长度 = 2×面积 → 天然面积加权
            normals[indices[t * 3]] = normals[indices[t * 3]] + fn;
            normals[indices[t * 3 + 1]] = normals[indices[t * 3 + 1]] + fn;
            normals[indices[t * 3 + 2]] = normals[indices[t * 3 + 2]] + fn;
        }
        for (Vec3& n : normals) {
            const double len = n.length();
            if (len > 1e-15) n = n * (1.0 / len);
        }
        return normals;
    }

    // 顶点合并（容差内）：网格生成器按边去重后常仍需合并缝合处的重复点。
    void weld(double tolerance) {
        if (positions.empty() || !(tolerance > 0.0)) return;
        std::vector<Vec3> unique;
        std::vector<std::uint32_t> remap(positions.size(), 0);
        unique.reserve(positions.size());
        const double tol2 = tolerance * tolerance;
        for (std::size_t i = 0; i < positions.size(); ++i) {
            std::uint32_t found = 0xffffffffu;
            for (std::uint32_t j = 0; j < unique.size(); ++j) {
                const Vec3 d = unique[j] - positions[i];
                if (d.dot(d) <= tol2) {
                    found = j;
                    break;
                }
            }
            if (found == 0xffffffffu) {
                found = static_cast<std::uint32_t>(unique.size());
                unique.push_back(positions[i]);
            }
            remap[i] = found;
        }
        for (std::uint32_t& idx : indices) idx = remap[idx];
        positions = std::move(unique);
    }

    [[nodiscard]] Sphere3 bounding_sphere() const noexcept {
        return Sphere3::from_points(std::span<const Vec3>(positions.data(), positions.size()));
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_MESH_HPP
