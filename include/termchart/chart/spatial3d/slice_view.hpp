// slice_view —— slice_view.hpp —— 三向切片（axial/coronal/sagittal），只采样不重算几何
// slice_view.hpp —— 三向切片（axial/coronal/sagittal），只采样不重算几何
#ifndef TERMCHART_CHART_SPATIAL3D_SLICE_VIEW_HPP
#define TERMCHART_CHART_SPATIAL3D_SLICE_VIEW_HPP

#include <algorithm>
#include <span>

#include "termchart/chart/spatial3d/legend.hpp"
#include "termchart/chart/spatial3d/raster_target.hpp"
#include "termchart/chart/spatial3d/volume_view.hpp"

namespace termchart::chart::spatial3d {

enum class SliceAxis { X, Y, Z };

struct SliceViewOpts : ViewOptions {
    SliceAxis axis = SliceAxis::Z;
    double position = 0.5;  // 0..1 归一化
    std::size_t res = 20;
};

class SliceView {
public:
    ChartOutput operator()(const VolumeGrid3& grid, const SliceViewOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t n = grid.nx * grid.ny * grid.nz;
        if (grid.data.size() < n || n == 0) {
            add_note(out, "empty", "1");
            return out;
        }
        const auto at = [&](std::size_t i, std::size_t j, std::size_t k) {
            return grid.data[(k * grid.ny + j) * grid.nx + i];
        };
        const View3 view = make_view(std::vector<Vec3>{grid.lo, grid.hi}, o, injected);
        RasterTarget target(o.cols, o.rows);
        const std::size_t r = std::max<std::size_t>(2, o.res);
        for (std::size_t b = 0; b < r; ++b) {
            for (std::size_t a = 0; a < r; ++a) {
                double value = 0.0;
                Vec3 p{};
                if (o.axis == SliceAxis::Z) {
                    const std::size_t i = static_cast<std::size_t>(static_cast<double>(a) / static_cast<double>(r - 1) * static_cast<double>(grid.nx - 1));
                    const std::size_t j = static_cast<std::size_t>(static_cast<double>(b) / static_cast<double>(r - 1) * static_cast<double>(grid.ny - 1));
                    const std::size_t k = static_cast<std::size_t>(o.position * static_cast<double>(grid.nz - 1));
                    value = at(i, j, std::min(k, grid.nz - 1));
                    p = Vec3{grid.lo.x + (grid.hi.x - grid.lo.x) * static_cast<double>(a) / static_cast<double>(r - 1),
                             grid.lo.y + (grid.hi.y - grid.lo.y) * static_cast<double>(b) / static_cast<double>(r - 1),
                             grid.lo.z + (grid.hi.z - grid.lo.z) * o.position};
                } else if (o.axis == SliceAxis::Y) {
                    const std::size_t i = static_cast<std::size_t>(static_cast<double>(a) / static_cast<double>(r - 1) * static_cast<double>(grid.nx - 1));
                    const std::size_t k = static_cast<std::size_t>(static_cast<double>(b) / static_cast<double>(r - 1) * static_cast<double>(grid.nz - 1));
                    const std::size_t j = static_cast<std::size_t>(o.position * static_cast<double>(grid.ny - 1));
                    value = at(i, std::min(j, grid.ny - 1), k);
                    p = Vec3{grid.lo.x + (grid.hi.x - grid.lo.x) * static_cast<double>(a) / static_cast<double>(r - 1),
                             grid.lo.y + (grid.hi.y - grid.lo.y) * o.position,
                             grid.lo.z + (grid.hi.z - grid.lo.z) * static_cast<double>(b) / static_cast<double>(r - 1)};
                } else {
                    const std::size_t j = static_cast<std::size_t>(static_cast<double>(a) / static_cast<double>(r - 1) * static_cast<double>(grid.ny - 1));
                    const std::size_t k = static_cast<std::size_t>(static_cast<double>(b) / static_cast<double>(r - 1) * static_cast<double>(grid.nz - 1));
                    const std::size_t i = static_cast<std::size_t>(o.position * static_cast<double>(grid.nx - 1));
                    value = at(std::min(i, grid.nx - 1), j, k);
                    p = Vec3{grid.lo.x + (grid.hi.x - grid.lo.x) * o.position,
                             grid.lo.y + (grid.hi.y - grid.lo.y) * static_cast<double>(a) / static_cast<double>(r - 1),
                             grid.lo.z + (grid.hi.z - grid.lo.z) * static_cast<double>(b) / static_cast<double>(r - 1)};
                }
                if (std::isfinite(value)) target.point(view.project(p, o), colormap(value), 0.4);
            }
        }
        return target.finish();
    }
};

inline ChartOutput slice_view3d(const VolumeGrid3& grid, const SliceViewOpts& o = {},
                                const IProjector* injected = nullptr) {
    return SliceView{}(grid, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
