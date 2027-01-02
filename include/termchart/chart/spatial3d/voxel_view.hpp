// voxel_view —— voxel_view.hpp —— 体素：半块/密度字符两路；体素对齐按半格偏移
// voxel_view.hpp —— 体素：半块/密度字符两路；体素对齐按半格偏移
#ifndef TERMCHART_CHART_SPATIAL3D_VOXEL_VIEW_HPP
#define TERMCHART_CHART_SPATIAL3D_VOXEL_VIEW_HPP

#include <algorithm>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/legend.hpp"
#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

enum class VoxelStyle { HalfBlock, Density };

struct VoxelViewOpts : ViewOptions {
    std::size_t nx = 12;
    std::size_t ny = 12;
    std::size_t nz = 12;
    double threshold = 0.1;
    VoxelStyle style = VoxelStyle::HalfBlock;
    std::size_t max_voxels = 100000;
};

class VoxelView {
public:
    ChartOutput operator()(std::span<const double> density, const VoxelViewOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t n = o.nx * o.ny * o.nz;
        if (density.empty() || density.size() < n) {
            add_note(out, "empty", "1");
            return out;
        }
        if (n > o.max_voxels) {
            add_note(out, "decimated", std::to_string(n - o.max_voxels));
            return out;
        }
        Vec3 lo{0.0, 0.0, 0.0};
        Vec3 hi{static_cast<double>(o.nx), static_cast<double>(o.ny), static_cast<double>(o.nz)};
        View3 view;
        view.lo = lo; view.hi = hi; view.center = (lo + hi) * 0.5;
        view.radius = std::max(1.0, (hi - lo).length() * 0.5);
        view.fallback = Projector3D{make_camera(o.cols, o.rows, o.azimuth_deg, o.elevation_deg,
                                                o.fovy_deg, view.center, view.radius)};
        view.proj = injected != nullptr ? injected : &view.fallback;
        RasterTarget target(o.cols, o.rows);
        for (std::size_t k = 0; k < o.nz; ++k) {
            for (std::size_t j = 0; j < o.ny; ++j) {
                for (std::size_t i = 0; i < o.nx; ++i) {
                    const double v = density[(k * o.ny + j) * o.nx + i];
                    if (!std::isfinite(v) || v < o.threshold) continue;
                    // 半格偏移：采样点不落在格心。
                    const Vec3 p{static_cast<double>(i) + 0.5, static_cast<double>(j) + 0.5,
                                 static_cast<double>(k) + 0.5};
                    const auto pr = view.project(p, o);
                    if (o.style == VoxelStyle::HalfBlock) {
                        target.point(pr, colormap(v), 0.5);
                    } else {
                        static const char* chars = " .:-=+*#%@";
                        const std::size_t idx = static_cast<std::size_t>(shade_level(v));
                        target.text(pr, std::string(1, chars[std::min<std::size_t>(9, idx)]), colormap(v));
                    }
                }
            }
        }
        out = target.finish();
        add_note(out, "alignment", "half-cell");
        return out;
    }
};

}  // namespace termchart::chart::spatial3d

#endif
