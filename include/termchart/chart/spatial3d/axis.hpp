// axis.hpp —— 三轴、刻度、地面网格与包围盒框（投影后送 RasterTarget）
//
// 轴刻度只做投影送 Scene，不碰 layout（结构文档 7）；刻度间距由调用方给定，
// 保证线性轴相邻差恒定。所有几何都带深度，参与 zbuffer。
#ifndef TERMCHART_CHART_SPATIAL3D_AXIS_HPP
#define TERMCHART_CHART_SPATIAL3D_AXIS_HPP

#include <algorithm>
#include <cmath>
#include <string>

#include "termchart/chart/spatial3d/raster_target.hpp"
#include "termchart/math/vec/vec3.hpp"

namespace termchart::chart::spatial3d {

struct AxisOptions {
    bool axes = true;
    bool grid = true;
    bool box = false;
    int ticks = 4;
    Color color_x = Color::rgb(230, 80, 80);
    Color color_y = Color::rgb(90, 200, 110);
    Color color_z = Color::rgb(90, 140, 230);
};

// 从包围盒最小角沿三轴画轴与刻度；grid 另画地面两族网格线。
inline void draw_axes(RasterTarget& target, const IProjector& proj, const Vec3& lo, const Vec3& hi,
                      const AxisOptions& o) {
    if (!o.axes && !o.grid && !o.box) return;
    const Vec3 ends[3] = {Vec3{hi.x, lo.y, lo.z}, Vec3{lo.x, hi.y, lo.z}, Vec3{lo.x, lo.y, hi.z}};
    const Color colors[3] = {o.color_x, o.color_y, o.color_z};
    const char* labels[3] = {"X", "Y", "Z"};
    if (o.axes) {
        for (int a = 0; a < 3; ++a) {
            const auto p0 = proj.project(lo, target.cols(), target.rows());
            const auto p1 = proj.project(ends[a], target.cols(), target.rows());
            target.line(p0, p1, colors[a]);
            target.text(p1, labels[a], colors[a]);
            for (int t = 1; t <= std::max(0, o.ticks); ++t) {
                const double k = static_cast<double>(t) / static_cast<double>(o.ticks + 1);
                const Vec3 q = lo + (ends[a] - lo) * k;
                const auto pq = proj.project(q, target.cols(), target.rows());
                target.text(pq, std::to_string(t), colors[a]);
            }
        }
    }
    if (o.grid) {
        const Color grid = Color::rgb(70, 76, 88);
        for (int t = 0; t <= std::max(0, o.ticks); ++t) {
            const double k = static_cast<double>(t) / static_cast<double>(std::max(1, o.ticks));
            target.line(proj.project(Vec3{lo.x + (hi.x - lo.x) * k, lo.y, lo.z}, target.cols(), target.rows()),
                        proj.project(Vec3{lo.x + (hi.x - lo.x) * k, hi.y, lo.z}, target.cols(), target.rows()), grid);
            target.line(proj.project(Vec3{lo.x, lo.y + (hi.y - lo.y) * k, lo.z}, target.cols(), target.rows()),
                        proj.project(Vec3{hi.x, lo.y + (hi.y - lo.y) * k, lo.z}, target.cols(), target.rows()), grid);
        }
    }
    if (o.box) {
        const Color edge = Color::rgb(120, 130, 150);
        const Vec3 corners[8] = {lo, Vec3{hi.x, lo.y, lo.z}, Vec3{lo.x, hi.y, lo.z},
                                 Vec3{hi.x, hi.y, lo.z}, Vec3{lo.x, lo.y, hi.z},
                                 Vec3{hi.x, lo.y, hi.z}, Vec3{lo.x, hi.y, hi.z}, hi};
        const int edges[12][2] = {{0,1},{0,2},{0,4},{1,3},{1,5},{2,3},{2,6},{3,7},{4,5},{4,6},{5,7},{6,7}};
        for (const auto& e : edges) {
            target.line(proj.project(corners[e[0]], target.cols(), target.rows()),
                        proj.project(corners[e[1]], target.cols(), target.rows()), edge);
        }
    }
}

}  // namespace termchart::chart::spatial3d

#endif
