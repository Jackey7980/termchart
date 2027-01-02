// error_bar —— error_bar.hpp —— 三维误差棒：主轴 + 三向端帽
// error_bar.hpp —— 三维误差棒：主轴 + 三向端帽
#ifndef TERMCHART_CHART_SPATIAL3D_ERROR_BAR_HPP
#define TERMCHART_CHART_SPATIAL3D_ERROR_BAR_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct ErrorBar3 {
    Vec3 at{};
    Vec3 error{};
};

struct ErrorBarOpts : ViewOptions {
    double cap = 0.18;
};

class ErrorBar {
public:
    ChartOutput operator()(std::span<const ErrorBar3> bars, const ErrorBarOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (bars.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> pts;
        for (const ErrorBar3& b : bars) {
            pts.push_back(b.at - b.error);
            pts.push_back(b.at + b.error);
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        const Color c = Color::rgb(235, 225, 160);
        for (const ErrorBar3& b : bars) {
            for (int axis = 0; axis < 3; ++axis) {
                Vec3 a = b.at, d = b.at;
                if (axis == 0) { a.x -= b.error.x; d.x += b.error.x; }
                if (axis == 1) { a.y -= b.error.y; d.y += b.error.y; }
                if (axis == 2) { a.z -= b.error.z; d.z += b.error.z; }
                target.line(view.project(a, o), view.project(d, o), c);
                for (const Vec3& end : {a, d}) {
                    const double k = o.cap;
                    if (axis != 0) target.line(view.project(end + Vec3{-k, 0.0, 0.0}, o),
                                               view.project(end + Vec3{k, 0.0, 0.0}, o), c);
                    if (axis != 1) target.line(view.project(end + Vec3{0.0, -k, 0.0}, o),
                                               view.project(end + Vec3{0.0, k, 0.0}, o), c);
                    if (axis != 2) target.line(view.project(end + Vec3{0.0, 0.0, -k}, o),
                                               view.project(end + Vec3{0.0, 0.0, k}, o), c);
                }
            }
            target.point(view.project(b.at, o), c, 0.3);
        }
        return target.finish();
    }
};

inline ChartOutput error_bar3d(std::span<const ErrorBar3> bars, const ErrorBarOpts& o = {},
                               const IProjector* injected = nullptr) {
    return ErrorBar{}(bars, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
