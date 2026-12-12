// hidden_line.hpp —— 隐藏线消除：线段按深度缓冲逐点测试（header-only）
//
// 输入是"已经投影到网格坐标 + 带深度"的线段，输出是可见子段（同一坐标系）。
// 这是隐藏线消除里最朴素也最稳的一档：把线段按 DDA 步进，逐点查深度缓冲，
// 连续可见的采样点合并成一段。缺点是被遮挡处的端点精度受步长限制 —— 但终端只有
// 几十行几百列，一个格就是最小可分辨单位，逐点测试已经超出显示精度。
//
// 与 chart 的 `hlr`（隐藏线）同级算法，但那一份在 chart 层处理 Document/Scene 语义；
// 这里只处理"网格 + 深度"，不认识任何上层类型。
#ifndef TERMCHART_MATH_SPATIAL3D_HIDDEN_LINE_HPP
#define TERMCHART_MATH_SPATIAL3D_HIDDEN_LINE_HPP

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/math/spatial3d/depth_grid.hpp"
#include "termchart/math/spatial3d/triangle.hpp"  // 提供 spatial3d 内的 Vec3 别名
#include "termchart/math/vec/vec2.hpp"

namespace termchart::math::spatial3d {

using Vec2 = vec::Vec2;

struct ScreenSegment {
    Vec2 a;
    Vec2 b;
};

// 一条带深度的屏幕线段：(x, y, depth)，深度约定与 DepthGrid 一致（越小越近）。
using DepthSegment = std::array<Vec3, 2>;

namespace detail {

// 单点可见：深度比缓冲里的小（含 bias 容差）即可见。
inline bool point_visible(const DepthGrid& grid, int x, int y, double depth, double bias) {
    if (!grid.contains(x, y)) return false;  // 出界按不可见，避免可见段被拉出画布
    const double stored = grid.at(x, y);
    if (!std::isfinite(stored)) return true;  // 空处直接可见
    return depth - bias <= stored;
}

}  // namespace detail

// 单段：返回可见子段列表（端点按参数 t 还原，因此在原线段上，不是格中心）。
inline std::vector<ScreenSegment> visible_subsegments(const DepthGrid& grid, const Vec2& a, const Vec2& b,
                                                     double depth_a, double depth_b,
                                                     double bias = 1e-3) {
    std::vector<ScreenSegment> out;
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const int steps = static_cast<int>(std::ceil(std::fmax(std::fabs(dx), std::fabs(dy))));
    if (steps <= 0) {
        const int x = static_cast<int>(std::lround(a.x));
        const int y = static_cast<int>(std::lround(a.y));
        if (detail::point_visible(grid, x, y, depth_a, bias)) out.push_back({a, b});
        return out;
    }

    const double inv_steps = 1.0 / static_cast<double>(steps);
    // 采样点 i 的参数 t_i = i / steps；遇到可见点就记下这段的起点 t。
    double run_start_t = -1.0;
    for (int i = 0; i <= steps; ++i) {
        const double t = static_cast<double>(i) * inv_steps;
        const double px = a.x + dx * t;
        const double py = a.y + dy * t;
        const double depth = depth_a + (depth_b - depth_a) * t;
        const int x = static_cast<int>(std::lround(px));
        const int y = static_cast<int>(std::lround(py));
        const bool visible = detail::point_visible(grid, x, y, depth, bias);
        if (visible && run_start_t < 0.0) {
            run_start_t = t;
        } else if (!visible && run_start_t >= 0.0) {
            // 回退一格作为终点，别把被遮挡的那点包进可见段。
            const double t_end = t - inv_steps;
            if (t_end > run_start_t) {
                out.push_back({Vec2{a.x + dx * run_start_t, a.y + dy * run_start_t},
                               Vec2{a.x + dx * t_end, a.y + dy * t_end}});
            }
            run_start_t = -1.0;
        }
    }
    if (run_start_t >= 0.0) {
        out.push_back({Vec2{a.x + dx * run_start_t, a.y + dy * run_start_t}, b});
    }
    return out;
}

// 批量：逐段做可见性裁剪，拼成一张"可见段总表"。
inline std::vector<ScreenSegment> hidden_line_visible(const DepthGrid& grid,
                                                     const std::vector<DepthSegment>& segments,
                                                     double bias = 1e-3) {
    std::vector<ScreenSegment> out;
    for (const DepthSegment& seg : segments) {
        const Vec2 a{seg[0].x, seg[0].y};
        const Vec2 b{seg[1].x, seg[1].y};
        const std::vector<ScreenSegment> vis = visible_subsegments(grid, a, b, seg[0].z, seg[1].z, bias);
        out.insert(out.end(), vis.begin(), vis.end());
    }
    return out;
}

// 便利：顶点世界坐标 → 网格坐标 + 深度（正交投影，由调用方给缩放与平移）。
// 这里不引入相机：摄像机的投影在 spatial3d/camera.hpp，本文件只做深度测试。
inline std::vector<DepthSegment> project_segments_ortho(const std::vector<std::pair<Vec3, Vec3>>& segments,
                                                        double scale_x, double scale_y, int offset_x,
                                                        int offset_y, const Vec3& view_dir) {
    std::vector<DepthSegment> out;
    out.reserve(segments.size());
    // 深度取沿视线方向的投影，保证与 DepthGrid 的"越小越近"一致。
    const double inv_len = (view_dir.length() > 1e-12) ? 1.0 / view_dir.length() : 0.0;
    const Vec3 axis{view_dir.x * inv_len, view_dir.y * inv_len, view_dir.z * inv_len};
    for (const auto& [pa, pb] : segments) {
        const Vec3 sa{static_cast<double>(offset_x) + pa.x * scale_x,
                      static_cast<double>(offset_y) + pa.y * scale_y, pa.dot(axis)};
        const Vec3 sb{static_cast<double>(offset_x) + pb.x * scale_x,
                      static_cast<double>(offset_y) + pb.y * scale_y, pb.dot(axis)};
        out.push_back(DepthSegment{sa, sb});
    }
    return out;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_HIDDEN_LINE_HPP
