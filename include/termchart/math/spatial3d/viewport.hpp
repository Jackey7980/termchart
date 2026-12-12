// viewport.hpp —— NDC/像素坐标互转（header-only）
//
// 终端画布的 y 轴向下，NDC 的 y 轴向上，这一处符号翻转是最常见的 3D 上下颠倒
// 来源；只在 `ndc_to_screen` 里翻一次，其它地方一律按 NDC 处理。
#ifndef TERMCHART_MATH_SPATIAL3D_VIEWPORT_HPP
#define TERMCHART_MATH_SPATIAL3D_VIEWPORT_HPP

#include <cmath>

#include "termchart/math/vec/vec3.hpp"

namespace termchart::math::spatial3d {

using Vec3 = vec::Vec3;

struct Viewport {
    double x = 0.0;       // 左上角
    double y = 0.0;
    double width = 1.0;
    double height = 1.0;
    double min_depth = 0.0;  // 深度映射区间（默认 NDC 的 [0,1]）
    double max_depth = 1.0;

    [[nodiscard]] double aspect() const noexcept {
        return height > 0.0 ? width / height : 1.0;
    }

    // 像素中心约定：像素 (col,row) 覆盖 [col,col+1)×[row,row+1)，中心在 +0.5。
    [[nodiscard]] Vec3 ndc_to_screen(double ndc_x, double ndc_y, double ndc_z) const noexcept {
        const double sx = x + (ndc_x * 0.5 + 0.5) * width;
        const double sy = y + (1.0 - (ndc_y * 0.5 + 0.5)) * height;  // y 翻转
        const double sz = min_depth + ndc_z * (max_depth - min_depth);
        return {sx, sy, sz};
    }

    [[nodiscard]] Vec3 screen_to_ndc(double sx, double sy, double sz = 0.0) const noexcept {
        const double nx = width > 0.0 ? (sx - x) / width * 2.0 - 1.0 : 0.0;
        const double ny = height > 0.0 ? 1.0 - (sy - y) / height * 2.0 : 0.0;
        const double span = max_depth - min_depth;
        const double nz = std::fabs(span) > 1e-12 ? (sz - min_depth) / span : 0.0;
        return {nx, ny, nz};
    }

    // 屏幕包围盒（半开区间），用于裁剪 Scene 图元与命中测试。
    [[nodiscard]] bool contains(double sx, double sy) const noexcept {
        return sx >= x && sx < x + width && sy >= y && sy < y + height;
    }
};

}  // namespace termchart::math::spatial3d

#endif  // TERMCHART_MATH_SPATIAL3D_VIEWPORT_HPP
