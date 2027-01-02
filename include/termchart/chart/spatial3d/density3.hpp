// density3 —— density3.hpp —— 3D 核密度体：KDE → 体数据 → 半透明体素点阵（不做光线步进）
// density3.hpp —— 3D 核密度体：KDE → 体数据 → 半透明体素点阵（不做光线步进）
#ifndef TERMCHART_CHART_SPATIAL3D_DENSITY3_HPP
#define TERMCHART_CHART_SPATIAL3D_DENSITY3_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/legend.hpp"
#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Density3Opts : ViewOptions {
    std::size_t res = 12;
    double bandwidth = 0.5;
    double threshold = 0.02;
    std::size_t max_voxels = 100000;
};

class Density3 {
public:
    ChartOutput operator()(std::span<const Vec3> pts, const Density3Opts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        const std::size_t r = std::max<std::size_t>(2, o.res);
        if (r * r * r > o.max_voxels) {
            add_note(out, "decimated", "resolution exceeds voxel budget");
            return out;
        }
        const double h = std::max(1e-6, o.bandwidth);
        double peak = 0.0;
        std::vector<double> density(r * r * r, 0.0);
        for (std::size_t k = 0; k < r; ++k) {
            const double z = view.lo.z + (view.hi.z - view.lo.z) * static_cast<double>(k) / static_cast<double>(r - 1);
            for (std::size_t j = 0; j < r; ++j) {
                const double y = view.lo.y + (view.hi.y - view.lo.y) * static_cast<double>(j) / static_cast<double>(r - 1);
                for (std::size_t i = 0; i < r; ++i) {
                    const double x = view.lo.x + (view.hi.x - view.lo.x) * static_cast<double>(i) / static_cast<double>(r - 1);
                    double sum = 0.0;
                    for (const Vec3& p : pts) {
                        const Vec3 d = Vec3{x, y, z} - p;
                        const double t = d.dot(d) / (2.0 * h * h);
                        sum += std::exp(-t);
                    }
                    const double v = sum / (static_cast<double>(pts.size()) * std::pow(h * std::sqrt(6.283185307179586), 3.0));
                    density[(k * r + j) * r + i] = v;
                    peak = std::max(peak, v);
                }
            }
        }
        if (!(peak > 0.0)) return target.finish();
        for (std::size_t k = 0; k < r; ++k) {
            for (std::size_t j = 0; j < r; ++j) {
                for (std::size_t i = 0; i < r; ++i) {
                    const double v = density[(k * r + j) * r + i] / peak;
                    if (v < o.threshold) continue;
                    const Vec3 p{view.lo.x + (view.hi.x - view.lo.x) * static_cast<double>(i) / static_cast<double>(r - 1),
                                 view.lo.y + (view.hi.y - view.lo.y) * static_cast<double>(j) / static_cast<double>(r - 1),
                                 view.lo.z + (view.hi.z - view.lo.z) * static_cast<double>(k) / static_cast<double>(r - 1)};
                    target.point(view.project(p, o), colormap(v), 0.25);
                }
            }
        }
        return target.finish();
    }
};

inline ChartOutput density3d(std::span<const Vec3> pts, const Density3Opts& o = {},
                             const IProjector* injected = nullptr) {
    return Density3{}(pts, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
