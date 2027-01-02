// implicit —— implicit.hpp —— 隐式曲面 F(x,y,z)=0 直接求面（局部 SDF 网格，不建全局体）
// implicit.hpp —— 隐式曲面 F(x,y,z)=0 直接求面（局部 SDF 网格，不建全局体）
#ifndef TERMCHART_CHART_SPATIAL3D_IMPLICIT_HPP
#define TERMCHART_CHART_SPATIAL3D_IMPLICIT_HPP

#include <algorithm>
#include <cmath>
#include <functional>
#include <span>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct ImplicitOpts : ViewOptions {
    std::size_t res = 14;
    double extent = 2.0;
};

class Implicit {
public:
    ChartOutput operator()(const std::function<double(const Vec3&)>& sdf, const ImplicitOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t n = std::max<std::size_t>(2, o.res);
        std::vector<Vec3> samples;
        samples.reserve(n * n * n);
        for (std::size_t k = 0; k < n; ++k) {
            for (std::size_t j = 0; j < n; ++j) {
                for (std::size_t i = 0; i < n; ++i) {
                    samples.push_back(Vec3{
                        -o.extent + 2.0 * o.extent * static_cast<double>(i) / static_cast<double>(n - 1),
                        -o.extent + 2.0 * o.extent * static_cast<double>(j) / static_cast<double>(n - 1),
                        -o.extent + 2.0 * o.extent * static_cast<double>(k) / static_cast<double>(n - 1)});
                }
            }
        }
        const View3 view = make_view(samples, o, injected);
        RasterTarget target(o.cols, o.rows);
        const double h = 2.0 * o.extent / static_cast<double>(n - 1);
        for (const Vec3& p : samples) {
            const double f = sdf(p);
            if (!std::isfinite(f) || std::fabs(f) > h * 0.7) continue;
            target.point(view.project(p, o), shade(view.project(p, o).depth), 0.28);
        }
        out = target.finish();
        add_note(out, "method", "sdf-near-zero");
        return out;
    }
};

inline ChartOutput implicit3d(const std::function<double(const Vec3&)>& sdf,
                              const ImplicitOpts& o = {}, const IProjector* injected = nullptr) {
    return Implicit{}(sdf, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
