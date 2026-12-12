// tangent_space.hpp —— 切线空间（TBN）构建（header-only）
//
// 法线贴图要靠 TBN 把纹理空间的方向掰到世界空间。这里只做数学，不读贴图：
// 给 positions + uvs + indices + normals，返回每顶点的正交 TBN。
//
// 用 Lengyel 的逐三角形累加：每个三角形解出 ∂P/∂u 与 ∂P/∂v，按面积权重不显式加权
// （累加密度的天然权重就是面积），再做 Gram–Schmidt 让 tangent 与 normal 正交，
// bitangent 的手性（±）交给 handedness 累加值的符号决定 —— 镜像 UV 的网格也能对。
#ifndef TERMCHART_MATH_SPATIAL3D_TANGENT_SPACE_HPP
#define TERMCHART_MATH_SPATIAL3D_TANGENT_SPACE_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/mesh.hpp"
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::spatial3d {

using Vec2 = vec::Vec2;

struct TangentFrame {
    Vec3 tangent{1.0, 0.0, 0.0};
    Vec3 bitangent{0.0, 1.0, 0.0};
    Vec3 normal{0.0, 0.0, 1.0};
    double handedness = 1.0;  // +1 右手、-1 左手（镜像 UV 时为 -1）
};

// 切线空间法线 → 世界空间（结果已归一化）。
[[nodiscard]] inline Vec3 tbn_to_world(const TangentFrame& frame, const Vec3& tangent_normal) {
    const Vec3 out{frame.tangent.x * tangent_normal.x + frame.bitangent.x * tangent_normal.y +
                       frame.normal.x * tangent_normal.z,
                   frame.tangent.y * tangent_normal.x + frame.bitangent.y * tangent_normal.y +
                       frame.normal.y * tangent_normal.z,
                   frame.tangent.z * tangent_normal.x + frame.bitangent.z * tangent_normal.y +
                       frame.normal.z * tangent_normal.z};
    const double len = out.length();
    return (len > 1e-12) ? Vec3{out.x / len, out.y / len, out.z / len} : frame.normal;
}

// 世界空间方向 → 切线空间（用于把光照方向搬到贴图空间，或做各向异性）。
[[nodiscard]] inline Vec3 world_to_tbn(const TangentFrame& frame, const Vec3& world_dir) {
    return {world_dir.dot(frame.tangent), world_dir.dot(frame.bitangent), world_dir.dot(frame.normal)};
}

// uvs.size() 必须等于 positions.size()；normals 可空（空则按面法线累加）。
// 退化处（UV 面积为 0）回落到"任取一个与法线正交的方向"，不返回零向量。
inline std::vector<TangentFrame> generate_tangent_frames(const std::vector<Vec3>& positions,
                                                         const std::vector<Vec2>& uvs,
                                                         const std::vector<std::uint32_t>& indices,
                                                         const std::vector<Vec3>& normals = {}) {
    const std::size_t vertex_count = positions.size();
    std::vector<TangentFrame> frames(vertex_count);
    if (vertex_count == 0) return frames;
    const std::size_t tri_count = indices.size() / 3;

    std::vector<Vec3> tangent_sum(vertex_count, Vec3{});
    std::vector<Vec3> bitangent_sum(vertex_count, Vec3{});
    std::vector<double> handedness_sum(vertex_count, 0.0);

    for (std::size_t t = 0; t < tri_count; ++t) {
        const std::uint32_t i0 = indices[t * 3 + 0];
        const std::uint32_t i1 = indices[t * 3 + 1];
        const std::uint32_t i2 = indices[t * 3 + 2];
        if (i0 >= vertex_count || i1 >= vertex_count || i2 >= vertex_count) continue;
        if (uvs.size() == vertex_count) {
            const Vec3 e1 = positions[i1] - positions[i0];
            const Vec3 e2 = positions[i2] - positions[i0];
            const double du1 = uvs[i1].x - uvs[i0].x;
            const double dv1 = uvs[i1].y - uvs[i0].y;
            const double du2 = uvs[i2].x - uvs[i0].x;
            const double dv2 = uvs[i2].y - uvs[i0].y;
            const double det = du1 * dv2 - du2 * dv1;
            if (std::fabs(det) > 1e-20) {
                const double inv = 1.0 / det;
                const Vec3 tan{(e1.x * dv2 - e2.x * dv1) * inv, (e1.y * dv2 - e2.y * dv1) * inv,
                               (e1.z * dv2 - e2.z * dv1) * inv};
                const Vec3 bit{(e2.x * du1 - e1.x * du2) * inv, (e2.y * du1 - e1.y * du2) * inv,
                               (e2.z * du1 - e1.z * du2) * inv};
                for (std::uint32_t idx : {i0, i1, i2}) {
                    tangent_sum[idx] += tan;
                    bitangent_sum[idx] += bit;
                }
            }
        }
        // 手性：bitangent 相对 (normal × tangent) 的朝向。
        const Vec3 fn = cross(positions[i1] - positions[i0], positions[i2] - positions[i0]);
        for (std::uint32_t idx : {i0, i1, i2}) {
            const Vec3 n = (normals.size() == vertex_count) ? normals[idx]
                                                            : (fn.length() > 1e-12 ? fn : Vec3{0.0, 0.0, 1.0});
            const Vec3 cross_nt = cross(n, tangent_sum[idx]);
            handedness_sum[idx] += (cross_nt.dot(bitangent_sum[idx]) < 0.0) ? -1.0 : 1.0;
        }
    }

    for (std::size_t v = 0; v < vertex_count; ++v) {
        Vec3 n = (normals.size() == vertex_count) ? normals[v] : Vec3{};
        const double n_len = n.length();
        n = (n_len > 1e-12) ? Vec3{n.x / n_len, n.y / n_len, n.z / n_len} : Vec3{0.0, 0.0, 1.0};

        Vec3 t = tangent_sum[v];
        // Gram–Schmidt：t 减去它在 n 上的分量。
        t = Vec3{t.x - n.x * t.dot(n), t.y - n.y * t.dot(n), t.z - n.z * t.dot(n)};
        double t_len = t.length();
        if (!(t_len > 1e-12)) {
            // UV 退化：任取与 n 正交的方向（取 n 分量最小的坐标轴叉积）。
            const Vec3 axis = (std::fabs(n.x) < 0.9) ? Vec3{1.0, 0.0, 0.0} : Vec3{0.0, 1.0, 0.0};
            t = cross(n, axis);
            t_len = t.length();
            if (!(t_len > 1e-12)) t = Vec3{1.0, 0.0, 0.0};
            else t = Vec3{t.x / t_len, t.y / t_len, t.z / t_len};
        } else {
            t = Vec3{t.x / t_len, t.y / t_len, t.z / t_len};
        }

        frames[v].normal = n;
        frames[v].tangent = t;
        frames[v].handedness = (handedness_sum[v] < 0.0) ? -1.0 : 1.0;
        frames[v].bitangent = cross(n, t);
        if (frames[v].handedness < 0.0) {
            frames[v].bitangent = Vec3{-frames[v].bitangent.x, -frames[v].bitangent.y,
                                       -frames[v].bitangent.z};
        }
    }
    return frames;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_TANGENT_SPACE_HPP
