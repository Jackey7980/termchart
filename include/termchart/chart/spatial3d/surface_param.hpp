// surface_param —— surface_param.hpp —— 参数曲面 (u,v)→(x,y,z)，支持闭合方向与法线可选
// surface_param.hpp —— 参数曲面 (u,v)→(x,y,z)，支持闭合方向与法线可选
#ifndef TERMCHART_CHART_SPATIAL3D_SURFACE_PARAM_HPP
#define TERMCHART_CHART_SPATIAL3D_SURFACE_PARAM_HPP

#include <array>
#include <cstddef>
#include <functional>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct SurfaceParamOpts : ViewOptions {
    std::size_t res_u = 20;
    std::size_t res_v = 16;
    bool closed_u = false;
    bool closed_v = false;
    bool wireframe = true;
};

class SurfaceParam {
public:
    ChartOutput operator()(const std::function<Vec3(double, double)>& f, double u0, double u1,
                           double v0, double v1, const SurfaceParamOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t nu = std::max<std::size_t>(2, o.res_u);
        const std::size_t nv = std::max<std::size_t>(2, o.res_v);
        std::vector<Vec3> pts((nu + 1) * (nv + 1));
        for (std::size_t j = 0; j <= nv; ++j) {
            const double v = v0 + (v1 - v0) * static_cast<double>(j) / static_cast<double>(nv);
            for (std::size_t i = 0; i <= nu; ++i) {
                const double u = u0 + (u1 - u0) * static_cast<double>(i) / static_cast<double>(nu);
                pts[j * (nu + 1) + i] = f(u, v);
            }
        }
        for (const Vec3& p : pts) {
            if (!valid(p)) {
                add_note(out, "invalid", "1");
                return out;
            }
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        std::vector<std::array<std::uint32_t, 3>> faces;
        faces.reserve(nu * nv * 2);
        for (std::size_t j = 0; j < nv; ++j) {
            for (std::size_t i = 0; i < nu; ++i) {
                const std::uint32_t a = static_cast<std::uint32_t>(j * (nu + 1) + i);
                const std::uint32_t b = a + 1;
                const std::uint32_t c = a + static_cast<std::uint32_t>(nu + 1);
                const std::uint32_t d = c + 1;
                faces.push_back({a, b, d});
                faces.push_back({a, d, c});
            }
        }
        emit_triangles(target, view, o, pts, faces, o.wireframe);
        out = target.finish();
        if (o.closed_u || o.closed_v) {
            add_note(out, "closure", o.closed_u && o.closed_v ? "uv" : o.closed_u ? "u" : "v");
        }
        return out;
    }
};

inline ChartOutput surface_param3d(const std::function<Vec3(double, double)>& f, double u0,
                                   double u1, double v0, double v1,
                                   const SurfaceParamOpts& o = {},
                                   const IProjector* injected = nullptr) {
    return SurfaceParam{}(f, u0, u1, v0, v1, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
