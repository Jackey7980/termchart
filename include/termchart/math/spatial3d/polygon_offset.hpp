// polygon_offset.hpp —— 深度偏移（header-only）
//
// 解决"线和面共面打架"（z-fighting）：把线往观察者方向推一点，或按斜率放大偏移量。
//
// 斜率缩放偏移的物理意义：同样 1 个单位法向偏移，在几乎侧对摄像机的面上，
// 沿深度方向的投影会被放大 1/|cos θ| 倍，固定偏移不够用。因此
//   offset = factor · max(|dz/dx|, |dz/dy|) + units · 深度量化步长
// factor 与 units 都由调用方给，本文件只做算术 —— 不猜"合适的值"。
#ifndef TERMCHART_MATH_SPATIAL3D_POLYGON_OFFSET_HPP
#define TERMCHART_MATH_SPATIAL3D_POLYGON_OFFSET_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "termchart/math/spatial3d/depth_grid.hpp"

namespace termchart::math::spatial3d {

struct PolygonOffset {
    double factor = 0.0;  // 斜率缩放系数
    double units = 0.0;   // 常量项（按深度单位）

    [[nodiscard]] bool is_zero() const noexcept { return factor == 0.0 && units == 0.0; }
};

// 用屏幕空间深度梯度直接算偏移量（一次采样，不做邻域扫描）。
[[nodiscard]] inline double slope_scaled_offset(const PolygonOffset& offset, double dz_dx, double dz_dy,
                                                double depth_scale = 1.0) {
    const double slope = std::fmax(std::fabs(dz_dx), std::fabs(dz_dy));
    return offset.factor * slope + offset.units * depth_scale;
}

// 从已光栅化的深度网格取该点梯度（中心差分，边界退化为单侧）。
// `sign` 取 +1 时偏移量沿"更远"方向，-1 时沿"更近"方向；远近约定由 DepthCompare 决定，
// 本函数只按 sign 乘，不猜测。
[[nodiscard]] inline double local_depth_slope(const DepthGrid& grid, int x, int y, int sign = 1) {
    if (!grid.contains(x, y)) return 0.0;
    const int xl = std::max(0, x - 1);
    const int xr = std::min(grid.width - 1, x + 1);
    const int yt = std::max(0, y - 1);
    const int yb = std::min(grid.height - 1, y + 1);

    double dzdx = 0.0;
    double dzdy = 0.0;
    if (xr > xl) {
        const double a = grid.at(xl, y);
        const double b = grid.at(xr, y);
        if (std::isfinite(a) && std::isfinite(b)) dzdx = (b - a) / static_cast<double>(xr - xl);
    }
    if (yb > yt) {
        const double a = grid.at(x, yt);
        const double b = grid.at(x, yb);
        if (std::isfinite(a) && std::isfinite(b)) dzdy = (b - a) / static_cast<double>(yb - yt);
    }
    const double s = static_cast<double>(sign);
    return s * std::fmax(std::fabs(dzdx), std::fabs(dzdy));
}

// 线框偏移：把整条线的每个采样点朝观察者推 offset。
// `depth` 数组与 `points` 一一对应，原地修改，返回实际用到的（含斜率项的）最大偏移。
inline double offset_polyline_depth(DepthGrid& grid, const std::vector<int>& xs,
                                    const std::vector<int>& ys, std::vector<double>& depth,
                                    const PolygonOffset& offset, int sign = 1) {
    if (xs.size() != depth.size() || ys.size() != depth.size()) return 0.0;
    double applied = 0.0;
    for (std::size_t i = 0; i < depth.size(); ++i) {
        const double slope = local_depth_slope(grid, xs[i], ys[i], sign);
        const double delta = slope_scaled_offset(offset, slope, 0.0, 1.0);
        depth[i] += delta;
        applied = std::fmax(applied, std::fabs(delta));
    }
    return applied;
}

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_POLYGON_OFFSET_HPP
