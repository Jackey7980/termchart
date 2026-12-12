// shadow_map.hpp —— 光空间深度图 + PCF 可见性查询（header-only）
//
// 输出仍然是标量场（深度网格）与标量可见性（0..1），不产像素。
//
// 深度用投影后的 NDC z：它在透视投影下非线性，但**单调**，做"比大小"足够；
// 若上层需要线性深度（比如按距离衰减的软阴影），请在 light_view_proj 里改，
// 本文件不替你二次线性化。
//
// 已知取舍：完全落在近平面之后的三角形被整块丢弃（不做裁剪），因为图表场景里
// 投影体由调用方精确设置，近平面切割是调用方的责任。
#ifndef TERMCHART_MATH_SPATIAL3D_SHADOW_MAP_HPP
#define TERMCHART_MATH_SPATIAL3D_SHADOW_MAP_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "termchart/math/spatial3d/depth_grid.hpp"
#include "termchart/math/spatial3d/mat4.hpp"
#include "termchart/math/spatial3d/sample_triangle.hpp"

namespace termchart::math::spatial3d {

struct ShadowMap {
    DepthGrid depth;                  // 光空间深度（越小越近）
    Mat4 light_view_proj;             // 世界 → 光裁剪空间
    double bias = 1e-3;               // 自阴影偏移，按 NDC z 单位

    // 世界坐标 → (格坐标, NDC z)。返回 false 表示在光源背后或裁剪体外。
    [[nodiscard]] bool project(const Vec3& world, Vec2& screen, double& z) const {
        // Vec4 是 Unit<4,double>，只有 operator[]/data[]，没有 x/y/z/w 命名成员。
        const Vec4 clip = light_view_proj.transform_vec4(world);
        if (!(clip[3] > 1e-12)) return false;
        const double inv_w = 1.0 / clip[3];
        const double ndc_x = clip[0] * inv_w;
        const double ndc_y = clip[1] * inv_w;
        z = clip[2] * inv_w;
        screen.x = (ndc_x * 0.5 + 0.5) * static_cast<double>(depth.width) - 0.5;
        screen.y = (0.5 - ndc_y * 0.5) * static_cast<double>(depth.height) - 0.5;
        return true;
    }

    // 单点可见性：0 = 完全在阴影里，1 = 完全受光。
    [[nodiscard]] double visibility(const Vec3& world) const {
        Vec2 screen;
        double z = 0.0;
        if (!project(world, screen, z)) return 1.0;  // 光源背后不产生阴影
        const int x = static_cast<int>(std::lround(screen.x));
        const int y = static_cast<int>(std::lround(screen.y));
        if (!depth.contains(x, y)) return 1.0;
        return (z - bias <= depth.at(x, y)) ? 1.0 : 0.0;
    }

    // PCF：radius 格内 (2r+1)² 次比较取平均。radius = 0 退化为单次比较。
    [[nodiscard]] double pcf_visibility(const Vec3& world, int radius = 1) const {
        Vec2 screen;
        double z = 0.0;
        if (!project(world, screen, z)) return 1.0;
        const int cx = static_cast<int>(std::lround(screen.x));
        const int cy = static_cast<int>(std::lround(screen.y));
        int lit = 0;
        int total = 0;
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                const int x = cx + dx;
                const int y = cy + dy;
                ++total;
                if (!depth.contains(x, y)) {
                    ++lit;  // 图外按受光处理，避免边缘出现一圈硬阴影
                    continue;
                }
                if (z - bias <= depth.at(x, y)) ++lit;
            }
        }
        return total > 0 ? static_cast<double>(lit) / static_cast<double>(total) : 1.0;
    }
};

// 从三角形网格生成光空间深度图。
// indices 为空时按 positions 每三个一组当独立三角形（多边形汤）。
inline ShadowMap build_shadow_map(const std::vector<Vec3>& positions,
                                  const std::vector<std::uint32_t>& indices,
                                  const Mat4& light_view_proj, int width, int height,
                                  double bias = 1e-3) {
    ShadowMap map;
    map.light_view_proj = light_view_proj;
    map.bias = bias;
    map.depth.resize(width, height, std::numeric_limits<double>::infinity());
    if (width <= 0 || height <= 0) return map;

    const std::size_t tri_count =
        indices.empty() ? positions.size() / 3 : indices.size() / 3;
    std::vector<Vec3> screen_pos;
    std::vector<double> screen_z;
    for (std::size_t t = 0; t < tri_count; ++t) {
        screen_pos.clear();
        screen_z.clear();
        bool valid = true;
        for (int k = 0; k < 3; ++k) {
            const std::size_t vi = indices.empty() ? t * 3 + static_cast<std::size_t>(k) : indices[t * 3 + static_cast<std::size_t>(k)];
            if (vi >= positions.size()) {
                valid = false;
                break;
            }
            Vec2 s;
            double z = 0.0;
            if (!map.project(positions[vi], s, z)) {
                valid = false;
                break;
            }
            screen_pos.push_back(Vec3{s.x, s.y, 0.0});
            screen_z.push_back(z);
        }
        if (!valid || screen_pos.size() != 3) continue;

        const TriangleSampling sampling =
            sample_triangle(Vec2{screen_pos[0].x, screen_pos[0].y}, Vec2{screen_pos[1].x, screen_pos[1].y},
                            Vec2{screen_pos[2].x, screen_pos[2].y}, width, height, true);
        if (sampling.pixels.empty()) continue;
        for (std::uint32_t id : sampling.pixels) {
            const std::size_t base = static_cast<std::size_t>(id) * 3;
            const double z = sampling.bary[base + 0] * screen_z[0] +
                             sampling.bary[base + 1] * screen_z[1] +
                             sampling.bary[base + 2] * screen_z[2];
            const int x = static_cast<int>(id % static_cast<std::uint32_t>(width));
            const int y = static_cast<int>(id / static_cast<std::uint32_t>(width));
            map.depth.write(x, y, z, DepthCompare::less_equal);
        }
    }
    return map;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_SHADOW_MAP_HPP
