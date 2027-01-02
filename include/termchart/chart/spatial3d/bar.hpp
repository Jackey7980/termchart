// bar —— bar.hpp —— 三维柱：基座 + 四侧面 + 顶面，底面不写深度
// bar.hpp —— 三维柱：基座 + 四侧面 + 顶面，底面不写深度
#ifndef TERMCHART_CHART_SPATIAL3D_BAR_HPP
#define TERMCHART_CHART_SPATIAL3D_BAR_HPP

#include <algorithm>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct BarOpts : ViewOptions {
    double width = 0.35;
    double depth = 0.35;
    Color color = Color::rgb(110, 180, 230);
};

struct Bar3 {
    Vec3 at{};
    double height = 0.0;
};

class Bar {
public:
    ChartOutput operator()(std::span<const Bar3> bars, const BarOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (bars.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> pts;
        pts.reserve(bars.size() * 2);
        for (const Bar3& b : bars) {
            pts.push_back(b.at);
            pts.push_back(b.at + Vec3{0.0, 0.0, b.height});
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        const double hx = o.width * 0.5;
        const double hy = o.depth * 0.5;
        for (const Bar3& b : bars) {
            if (!valid(b.at) || !valid_coord(b.height)) continue;
            const Vec3 lo = b.at;
            const Vec3 hi = b.at + Vec3{0.0, 0.0, b.height};
            const Vec3 base[4] = {Vec3{lo.x - hx, lo.y - hy, lo.z}, Vec3{lo.x + hx, lo.y - hy, lo.z},
                                  Vec3{lo.x + hx, lo.y + hy, lo.z}, Vec3{lo.x - hx, lo.y + hy, lo.z}};
            const Vec3 top[4] = {Vec3{hi.x - hx, hi.y - hy, hi.z}, Vec3{hi.x + hx, hi.y - hy, hi.z},
                                 Vec3{hi.x + hx, hi.y + hy, hi.z}, Vec3{hi.x - hx, hi.y + hy, hi.z}};
            for (int s = 0; s < 4; ++s) {
                const int n = (s + 1) % 4;
                target.triangle(view.project(base[s], o), view.project(base[n], o),
                                view.project(top[n], o), o.color);
                target.triangle(view.project(base[s], o), view.project(top[n], o),
                                view.project(top[s], o), o.color);
            }
            target.triangle(view.project(top[0], o), view.project(top[1], o),
                            view.project(top[2], o), Color::rgb(180, 220, 250));
            target.triangle(view.project(top[0], o), view.project(top[2], o),
                            view.project(top[3], o), Color::rgb(180, 220, 250));
        }
        return target.finish();
    }
};

inline ChartOutput bar3d(std::span<const Bar3> bars, const BarOpts& o = {},
                         const IProjector* injected = nullptr) {
    return Bar{}(bars, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
