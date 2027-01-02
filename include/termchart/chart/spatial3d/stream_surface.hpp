// stream_surface —— stream_surface.hpp —— 曲面测地流线：切向积分，每步投影回曲面
// stream_surface.hpp —— 曲面测地流线：切向积分，每步投影回曲面
#ifndef TERMCHART_CHART_SPATIAL3D_STREAM_SURFACE_HPP
#define TERMCHART_CHART_SPATIAL3D_STREAM_SURFACE_HPP

#include <algorithm>
#include <functional>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct StreamSurfaceOpts : ViewOptions {
    std::size_t seeds = 8;
    std::size_t steps = 48;
    double h = 0.05;
    double x0 = -1.0, x1 = 1.0, y0 = -1.0, y1 = 1.0;
};

class StreamSurface {
public:
    ChartOutput operator()(const std::function<Vec3(double, double)>& surface,
                           const std::function<Vec3(const Vec3&)>& field,
                           const StreamSurfaceOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t steps = std::min<std::size_t>(2000, o.steps);
        std::vector<std::vector<Vec3>> lines;
        std::vector<Vec3> all;
        for (std::size_t s = 0; s < o.seeds; ++s) {
            double u = o.x0 + (o.x1 - o.x0) * static_cast<double>(s % 8) / 7.0;
            double v = o.y0 + (o.y1 - o.y0) * static_cast<double>(s / 8) / 7.0;
            std::vector<Vec3> line{surface(u, v)};
            for (std::size_t step = 0; step < steps; ++step) {
                const Vec3 p = line.back();
                const Vec3 f = field(p);
                if (f.length() < 1e-9) break;
                const double eps = 1e-3;
                const Vec3 du = surface(u + eps, v) - surface(u - eps, v);
                const Vec3 dv = surface(u, v + eps) - surface(u, v - eps);
                Vec3 n = math::vec::cross(du, dv);
                if (n.length() < 1e-12) break;
                n = n / n.length();
                const Vec3 t = f - n * f.dot(n);
                if (t.length() < 1e-9) break;
                // 一阶回投影：参数域按两个切向分量推进，再取曲面点。
                u = util::clamp<double>(u + t.dot(du) / std::max(1e-12, du.dot(du)) * o.h, o.x0, o.x1);
                v = util::clamp<double>(v + t.dot(dv) / std::max(1e-12, dv.dot(dv)) * o.h, o.y0, o.y1);
                line.push_back(surface(u, v));
            }
            all.insert(all.end(), line.begin(), line.end());
            lines.push_back(std::move(line));
        }
        if (all.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (const auto& line : lines) {
            emit_lines(target, view, o, line, false, Color::rgb(140, 210, 190));
        }
        out = target.finish();
        add_note(out, "integration", "surface-geodesic");
        return out;
    }
};

inline ChartOutput stream_surface3d(const std::function<Vec3(double, double)>& surface,
                                    const std::function<Vec3(const Vec3&)>& field,
                                    const StreamSurfaceOpts& o = {},
                                    const IProjector* injected = nullptr) {
    return StreamSurface{}(surface, field, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
