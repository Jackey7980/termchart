// billboard —— billboard.hpp —— 面向视点的精灵：屏幕对齐的小方块，点/标签/图标恒朝向相机
// billboard.hpp —— 面向视点的精灵：屏幕对齐的小方块，点/标签/图标恒朝向相机
#ifndef TERMCHART_CHART_SPATIAL3D_BILLBOARD_HPP
#define TERMCHART_CHART_SPATIAL3D_BILLBOARD_HPP

#include <cmath>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

inline Projected proj2(double x, double y, double depth) noexcept {
    Projected p;
    p.x = x;
    p.y = y;
    p.depth = depth;
    p.visible = true;
    return p;
}

// 屏幕对齐矩形：不随世界旋转，因此永远正对视点；参与深度测试。
inline void billboard(RasterTarget& target, const Projected& at, double width_cells,
                      double height_cells, Color color) {
    if (!at.visible || !(width_cells > 0.0) || !(height_cells > 0.0)) return;
    const double x0 = at.x - width_cells * 0.5;
    const double y0 = at.y - height_cells * 0.5;
    target.line(proj2(x0, y0, at.depth), proj2(x0 + width_cells, y0, at.depth), color);
    target.line(proj2(x0 + width_cells, y0, at.depth),
                proj2(x0 + width_cells, y0 + height_cells, at.depth), color);
    target.line(proj2(x0 + width_cells, y0 + height_cells, at.depth),
                proj2(x0, y0 + height_cells, at.depth), color);
    target.line(proj2(x0, y0 + height_cells, at.depth), proj2(x0, y0, at.depth), color);
}

}  // namespace termchart::chart::spatial3d

#endif
