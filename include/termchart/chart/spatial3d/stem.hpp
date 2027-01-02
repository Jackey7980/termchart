// stem —— stem.hpp —— 三维针状图：基座到顶点的针 + 顶端标记
// stem.hpp —— 三维针状图：基座到顶点的针 + 顶端标记
#ifndef TERMCHART_CHART_SPATIAL3D_STEM_HPP
#define TERMCHART_CHART_SPATIAL3D_STEM_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct StemOpts : ViewOptions {
    double marker = 0.35;
};

class Stem {
public:
    ChartOutput operator()(std::span<const Vec3> points, const StemOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (points.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View3 view = make_view(points, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (const Vec3& p : points) {
            if (!valid(p)) continue;
            const Vec3 base{p.x, p.y, view.lo.z};
            const auto a = view.project(base, o);
            const auto b = view.project(p, o);
            target.line(a, b, shade(b.depth));
            target.point(b, shade(b.depth), o.marker);
        }
        return target.finish();
    }
};

inline ChartOutput stem3d(std::span<const Vec3> points, const StemOpts& o = {},
                          const IProjector* injected = nullptr) {
    return Stem{}(points, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
