// compass —— compass.hpp —— 朝向罗盘：把视点变换后的三轴画成角标（2D 覆盖层）
// compass.hpp —— 朝向罗盘：把视点变换后的三轴画成角标（2D 覆盖层）
#ifndef TERMCHART_CHART_SPATIAL3D_COMPASS_HPP
#define TERMCHART_CHART_SPATIAL3D_COMPASS_HPP

#include <cmath>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct CompassOpts : ViewOptions {
    double x = 68.0;
    double y = 3.0;
    double length = 4.0;
};

class Compass {
public:
    ChartOutput operator()(const CompassOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        RasterTarget target(o.cols, o.rows);
        const Vec3 origin{0.0, 0.0, 0.0};
        const Vec3 ex{1.0, 0.0, 0.0}, ey{0.0, 1.0, 0.0}, ez{0.0, 0.0, 1.0};
        const Projector3D fallback{math::spatial3d::Camera{}};
        const IProjector& proj = injected != nullptr ? *injected : fallback;
        const auto px = proj.project(ex, o.cols, o.rows);
        const auto py = proj.project(ey, o.cols, o.rows);
        const auto pz = proj.project(ez, o.cols, o.rows);
        const auto po = proj.project(origin, o.cols, o.rows);
        const auto arrow = [&](const Projected& p, const char* label, Color c) {
            const double dx = (p.x - po.x) * o.length;
            const double dy = (p.y - po.y) * o.length;
            const double n = std::max(1e-9, std::hypot(dx, dy));
            const double ux = dx / n * o.length;
            const double uy = dy / n * o.length;
            target.overlay_line(o.x, o.y, o.x + ux, o.y + uy, c);
            target.overlay_text(o.x + ux, o.y + uy, label, c);
        };
        arrow(px, "X", Color::rgb(230, 80, 80));
        arrow(py, "Y", Color::rgb(90, 200, 110));
        arrow(pz, "Z", Color::rgb(90, 140, 230));
        out = target.finish();
        return out;
    }
};

inline ChartOutput compass3d(const CompassOpts& o = {}, const IProjector* injected = nullptr) {
    return Compass{}(o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
