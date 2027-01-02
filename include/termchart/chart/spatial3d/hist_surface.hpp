// hist_surface —— hist_surface.hpp —— 双变量密度曲面：2D 分箱 → 高度即频数，底面投等高阴影
// hist_surface.hpp —— 双变量密度曲面：2D 分箱 → 高度即频数，底面投等高阴影
#ifndef TERMCHART_CHART_SPATIAL3D_HIST_SURFACE_HPP
#define TERMCHART_CHART_SPATIAL3D_HIST_SURFACE_HPP

#include <algorithm>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Point2 {
    double x = 0.0;
    double y = 0.0;
};

struct HistSurfaceOpts : ViewOptions {
    std::size_t bins_x = 12;
    std::size_t bins_y = 12;
    bool base_shadow = false;
};

class HistSurface {
public:
    ChartOutput operator()(std::span<const Point2> pts, const HistSurfaceOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const std::size_t bx = std::max<std::size_t>(2, o.bins_x);
        const std::size_t by = std::max<std::size_t>(2, o.bins_y);
        double xmin = 1e100, xmax = -1e100, ymin = 1e100, ymax = -1e100;
        for (const Point2& p : pts) {
            if (!valid_coord(p.x) || !valid_coord(p.y)) continue;
            xmin = std::min(xmin, p.x); xmax = std::max(xmax, p.x);
            ymin = std::min(ymin, p.y); ymax = std::max(ymax, p.y);
        }
        if (!(xmax > xmin)) { xmax = xmin + 1.0; }
        if (!(ymax > ymin)) { ymax = ymin + 1.0; }
        std::vector<std::size_t> counts(bx * by, 0);
        for (const Point2& p : pts) {
            if (!valid_coord(p.x) || !valid_coord(p.y)) continue;
            const std::size_t i = std::min(bx - 1, static_cast<std::size_t>((p.x - xmin) / (xmax - xmin) * static_cast<double>(bx)));
            const std::size_t j = std::min(by - 1, static_cast<std::size_t>((p.y - ymin) / (ymax - ymin) * static_cast<double>(by)));
            ++counts[j * bx + i];
        }
        std::size_t peak = 1;
        for (std::size_t n : counts) peak = std::max(peak, n);
        std::vector<Vec3> verts((bx + 1) * (by + 1));
        for (std::size_t j = 0; j <= by; ++j) {
            for (std::size_t i = 0; i <= bx; ++i) {
                const std::size_t ci = std::min(bx - 1, i == 0 ? 0 : i - 1);
                const std::size_t cj = std::min(by - 1, j == 0 ? 0 : j - 1);
                verts[j * (bx + 1) + i] = Vec3{
                    xmin + (xmax - xmin) * static_cast<double>(i) / static_cast<double>(bx),
                    ymin + (ymax - ymin) * static_cast<double>(j) / static_cast<double>(by),
                    static_cast<double>(counts[cj * bx + ci]) / static_cast<double>(peak)};
            }
        }
        const View3 view = make_view(verts, o, injected);
        RasterTarget target(o.cols, o.rows);
        emit_grid(target, view, o, bx + 1, by + 1,
                  [&](std::size_t i, std::size_t j) { return verts[j * (bx + 1) + i]; });
        if (o.base_shadow) {
            for (std::size_t j = 0; j < by; ++j) {
                for (std::size_t i = 0; i < bx; ++i) {
                    if (counts[j * bx + i] == 0) continue;
                    const Vec3 p{xmin + (xmax - xmin) * (static_cast<double>(i) + 0.5) / static_cast<double>(bx),
                                 ymin + (ymax - ymin) * (static_cast<double>(j) + 0.5) / static_cast<double>(by), 0.0};
                    target.point(view.project(p, o), Color::rgb(70, 74, 84), 0.2);
                }
            }
        }
        out = target.finish();
        add_note(out, "bins", std::to_string(bx) + "x" + std::to_string(by));
        return out;
    }
};

inline ChartOutput hist_surface3d(std::span<const Point2> pts, const HistSurfaceOpts& o = {},
                                  const IProjector* injected = nullptr) {
    return HistSurface{}(pts, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
