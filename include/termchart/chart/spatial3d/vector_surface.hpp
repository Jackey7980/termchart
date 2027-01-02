// vector_surface —— vector_surface.hpp —— 曲面上的切向矢量：把 3D 场投影到曲面切平面后画箭头
// vector_surface.hpp —— 曲面上的切向矢量：把 3D 场投影到曲面切平面后画箭头
#ifndef TERMCHART_CHART_SPATIAL3D_VECTOR_SURFACE_HPP
#define TERMCHART_CHART_SPATIAL3D_VECTOR_SURFACE_HPP

#include <algorithm>
#include <functional>
#include <vector>

#include "termchart/chart/spatial3d/quiver.hpp"

namespace termchart::chart::spatial3d {

struct VectorSurfaceOpts : ViewOptions {
    std::size_t nx = 10;
    std::size_t ny = 10;
    double scale = 0.3;
    double x0 = -1.0, x1 = 1.0, y0 = -1.0, y1 = 1.0;
};

class VectorSurface {
public:
    ChartOutput operator()(const std::function<Vec3(double, double)>& surface,
                           const std::function<Vec3(const Vec3&)>& field,
                           const VectorSurfaceOpts& o = {},
                           const IProjector* injected = nullptr) const {
        const std::size_t nx = std::max<std::size_t>(2, o.nx);
        const std::size_t ny = std::max<std::size_t>(2, o.ny);
        std::vector<Vector3> arrows;
        arrows.reserve(nx * ny);
        const double h = 1e-3;
        for (std::size_t j = 0; j < ny; ++j) {
            for (std::size_t i = 0; i < nx; ++i) {
                const double x = o.x0 + (o.x1 - o.x0) * static_cast<double>(i) / static_cast<double>(nx - 1);
                const double y = o.y0 + (o.y1 - o.y0) * static_cast<double>(j) / static_cast<double>(ny - 1);
                const Vec3 p = surface(x, y);
                const Vec3 du = surface(x + h, y) - surface(x - h, y);
                const Vec3 dv = surface(x, y + h) - surface(x, y - h);
                Vec3 n = math::vec::cross(du, dv);
                if (n.length() < 1e-12) continue;
                n = n / n.length();
                const Vec3 v = field(p);
                const Vec3 tangent = v - n * v.dot(n);
                arrows.push_back(Vector3{p, tangent * o.scale});
            }
        }
        QuiverOpts qo;
        qo.cols = o.cols; qo.rows = o.rows;
        qo.azimuth_deg = o.azimuth_deg; qo.elevation_deg = o.elevation_deg; qo.fovy_deg = o.fovy_deg;
        qo.scale = 1.0;
        ChartOutput out = Quiver{}(arrows, qo, injected);
        add_note(out, "projection", "surface-tangent");
        return out;
    }
};

inline ChartOutput vector_surface3d(const std::function<Vec3(double, double)>& surface,
                                    const std::function<Vec3(const Vec3&)>& field,
                                    const VectorSurfaceOpts& o = {},
                                    const IProjector* injected = nullptr) {
    return VectorSurface{}(surface, field, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
