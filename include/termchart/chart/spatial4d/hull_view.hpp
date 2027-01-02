// hull_view —— hull_view.hpp —— 4D 凸包呈现：几何来自 math::spatial4d::hull4，本图种只投影
// hull_view.hpp —— 4D 凸包呈现：几何来自 math::spatial4d::hull4，本图种只投影
#ifndef TERMCHART_CHART_SPATIAL4D_HULL_VIEW_HPP
#define TERMCHART_CHART_SPATIAL4D_HULL_VIEW_HPP

#include <array>
#include <cstdint>
#include <span>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct HullViewOpts : View4Options {
    bool wireframe = true;
};

class HullView {
public:
    ChartOutput operator()(std::span<const Vec4> points,
                           std::span<const std::array<std::uint32_t, 3>> facets,
                           const HullViewOpts& o = {}) const {
        ChartOutput out;
        if (points.empty() || facets.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View4 view = make_view4(points, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (const auto& f : facets) {
            if (f[0] >= points.size() || f[1] >= points.size() || f[2] >= points.size()) continue;
            const auto a = view.project(points[f[0]], o);
            const auto b = view.project(points[f[1]], o);
            const auto c = view.project(points[f[2]], o);
            target.triangle(a, b, c, cell_shade((a.depth + b.depth + c.depth) / 3.0), o.wireframe);
        }
        out = target.finish();
        add_note(out, "geometry", "hull4");
        return out;
    }
};

inline ChartOutput hull_view4d(std::span<const Vec4> points,
                               std::span<const std::array<std::uint32_t, 3>> facets,
                               const HullViewOpts& o = {}) {
    return HullView{}(points, facets, o);
}

}  // namespace termchart::chart::spatial4d

#endif
