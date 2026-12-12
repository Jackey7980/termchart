// scatter.hpp —— 3D 散点图：把三维点云投影成 Scene（header-only）
//
// 不做终端专属渲染：产出的是与 2D 图表同构的 scene::Scene，交给已有的
// render_scene → Canvas → Renderer 管线，复用 braille/halfblock 光栅化。深度只用于
// 着色（近亮远暗），立体感由此而来，无需自造 z-buffer。
#ifndef TERMCHART_CHART_SPATIAL3D_SCATTER_HPP
#define TERMCHART_CHART_SPATIAL3D_SCATTER_HPP

#include <algorithm>
#include <vector>

#include "termchart/chart/spatial3d/common.hpp"
#include "termchart/chart/spatial3d/projector.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/core/style.hpp"
#include "termchart/math/spatial3d/camera.hpp"
#include "termchart/math/vec/vec3.hpp"
#include "termchart/scene/command.hpp"
#include "termchart/scene/scene.hpp"

namespace termchart::chart::spatial3d {

struct Scatter3dOpts {
    double cols = 72.0;          // 画布宽（格）
    double rows = 28.0;          // 画布高（格）
    double azimuth_deg = 35.0;   // 轨道方位角（projector=nullptr 时生效）
    double elevation_deg = 22.0; // 轨道仰角（projector=nullptr 时生效）
    double fovy_deg = 55.0;      // 垂直视场角（projector=nullptr 时生效）
    double point_size = 0.9;     // 每个点在画布上的边长（格）
    bool axes = true;            // 是否画 X/Y/Z 轴
};

inline void bounding(const std::vector<Vec3>& pts, Vec3& minv, Vec3& maxv, Vec3& center,
                     double& radius) noexcept {
    if (pts.empty()) {
        return;
    }
    minv = maxv = pts.front();
    for (const auto& p : pts) {
        minv.x = std::min(minv.x, p.x);
        minv.y = std::min(minv.y, p.y);
        minv.z = std::min(minv.z, p.z);
        maxv.x = std::max(maxv.x, p.x);
        maxv.y = std::max(maxv.y, p.y);
        maxv.z = std::max(maxv.z, p.z);
    }
    center = (minv + maxv) * 0.5;
    radius = (maxv - minv).length() * 0.5;
    if (!(radius > 0.0)) {
        radius = 1.0;
    }
}

// projector 为 nullptr 时按 opts 的 azimuth/elevation/fovy 现算 Projector3D
// （既有行为，逐字节不变）；非空则全权委托注入的投影器（opts 里的三个视角
// 参数被忽略——视图归投影器所有）。
inline scene::Scene scatter3d(const std::vector<Vec3>& pts, const Scatter3dOpts& o = {},
                              const IProjector* projector = nullptr) {
    scene::Scene s;
    if (pts.empty()) {
        return s;
    }

    Vec3 minv, maxv, center;
    double radius = 0.0;
    bounding(pts, minv, maxv, center, radius);

    const Projector3D default_projector{
        make_camera(o.cols, o.rows, o.azimuth_deg, o.elevation_deg, o.fovy_deg, center, radius)};
    const IProjector& proj = (projector != nullptr) ? *projector : default_projector;

    // 坐标轴：从包围盒最小角沿三轴方向各画一条，颜色固定 X红/Y绿/Z蓝。
    if (o.axes) {
        const Vec3 axes[3] = {Vec3{maxv.x, minv.y, minv.z}, Vec3{minv.x, maxv.y, minv.z},
                              Vec3{minv.x, minv.y, maxv.z}};
        const char* labels[3] = {"X", "Y", "Z"};
        const Color axis_color[3] = {Color::rgb(230, 80, 80), Color::rgb(90, 200, 110),
                                     Color::rgb(90, 140, 230)};
        for (int a = 0; a < 3; ++a) {
            const auto p0 = proj.project(minv, o.cols, o.rows);
            const auto p1 = proj.project(axes[a], o.cols, o.rows);
            if (!p0.visible || !p1.visible) {
                continue;
            }
            s.push(scene::StrokeOp{axis_color[a], 1.0});
            s.push(scene::MoveTo{Point{p0.x, p0.y}});
            s.push(scene::LineTo{Point{p1.x, p1.y}});
            s.push(scene::TextOp{Point{p1.x, p1.y}, std::string(labels[a]), Style{}});
        }
    }

    // 点：每个点一个填充小方块，颜色随深度变化。
    const double h = o.point_size / 2.0;
    for (const auto& p : pts) {
        const auto pr = proj.project(p, o.cols, o.rows);
        if (!pr.visible) {
            continue;
        }
        s.push(scene::FillOp{shade(pr.depth)});
        s.push(scene::RectOp{Rect{pr.x - h, pr.y - h, o.point_size, o.point_size}});
    }
    return s;
}

// 图种类：保留既有 scatter3d 自由函数，类包装供注册表与图种级测试使用。
class Scatter {
public:
    ChartOutput operator()(const std::vector<Vec3>& pts, const Scatter3dOpts& o = {},
                           const IProjector* projector = nullptr) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        for (const Vec3& p : pts) {
            if (!valid(p)) {
                add_note(out, "invalid", "1");
                return out;
            }
        }
        out.scene = scatter3d(pts, o, projector);
        return out;
    }
};

}  // namespace termchart::chart::spatial3d

#endif  // TERMCHART_CHART_SPATIAL3D_SCATTER_HPP
