// math/interp_2d.hpp —— 双线性/双三次插值（header-only）
//
// 网格按行主序：grid[y * cols + x]；越界钳位，不外推。
#ifndef TERMCHART_MATH_INTERP_2D_HPP
#define TERMCHART_MATH_INTERP_2D_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>

namespace termchart::math::interpolate2d {

[[nodiscard]] inline double bilinear(std::span<const double> grid, std::size_t rows,
                                     std::size_t cols, double u, double v) noexcept {
    if (grid.size() < rows * cols || rows == 0 || cols == 0) return std::nan("");
    if (!std::isfinite(u) || !std::isfinite(v)) return std::nan("");
    const double gx = std::max(0.0, std::min(static_cast<double>(cols - 1), u));
    const double gy = std::max(0.0, std::min(static_cast<double>(rows - 1), v));
    const std::size_t x0 = static_cast<std::size_t>(gx), y0 = static_cast<std::size_t>(gy);
    const std::size_t x1 = std::min(cols - 1, x0 + 1), y1 = std::min(rows - 1, y0 + 1);
    const double tx = gx - static_cast<double>(x0), ty = gy - static_cast<double>(y0);
    const double a = grid[y0 * cols + x0], b = grid[y0 * cols + x1];
    const double c = grid[y1 * cols + x0], d = grid[y1 * cols + x1];
    return (a * (1.0 - tx) + b * tx) * (1.0 - ty) + (c * (1.0 - tx) + d * tx) * ty;
}

[[nodiscard]] inline double cubic1d(double p0, double p1, double p2, double p3,
                                    double t) noexcept {
    return 0.5 * ((2.0 * p1) + (-p0 + p2) * t +
                  (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t * t +
                  (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t * t * t);
}

// 双三次（Catmull-Rom 张量积）；边界用最近点外推。
[[nodiscard]] inline double bicubic(std::span<const double> grid, std::size_t rows,
                                    std::size_t cols, double u, double v) noexcept {
    if (grid.size() < rows * cols || rows == 0 || cols == 0) return std::nan("");
    const double gx = std::max(0.0, std::min(static_cast<double>(cols - 1), u));
    const double gy = std::max(0.0, std::min(static_cast<double>(rows - 1), v));
    const std::size_t cx = static_cast<std::size_t>(gx), cy = static_cast<std::size_t>(gy);
    const double tx = gx - static_cast<double>(cx), ty = gy - static_cast<double>(cy);
    auto at = [&](int dx, int dy) noexcept {
        const int ix = std::min(static_cast<int>(cols) - 1, static_cast<int>(cx) + dx);
        const int iy = std::min(static_cast<int>(rows) - 1, static_cast<int>(cy) + dy);
        const std::size_t x = static_cast<std::size_t>(std::max(0, ix));
        const std::size_t y = static_cast<std::size_t>(std::max(0, iy));
        return grid[y * cols + x];
    };
    double column[4];
    for (int j = -1; j <= 2; ++j) {
        column[j + 1] = cubic1d(at(-1, j), at(0, j), at(1, j), at(2, j), tx);
    }
    return cubic1d(column[0], column[1], column[2], column[3], ty);
}

}  // namespace termchart::math::interpolate2d

#endif  // TERMCHART_MATH_INTERP_2D_HPP
