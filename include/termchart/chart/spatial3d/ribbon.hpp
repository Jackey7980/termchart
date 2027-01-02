// ribbon —— ribbon.hpp —— 流带 / 时间带：两条边界张成，逐段缝合
// ribbon.hpp —— 流带 / 时间带：两条边界张成，逐段缝合
#ifndef TERMCHART_CHART_SPATIAL3D_RIBBON_HPP
#define TERMCHART_CHART_SPATIAL3D_RIBBON_HPP

#include <span>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct RibbonOpts : ViewOptions {
    bool fill = true;
};

class Ribbon {
public:
    ChartOutput operator()(std::span<const Vec3> upper, std::span<const Vec3> lower,
                           const RibbonOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (upper.size() < 2 || upper.size() != lower.size()) {
            add_note(out, "rejected", "ribbon needs two equal boundaries of >=2 points");
            return out;
        }
        std::vector<Vec3> all(upper.begin(), upper.end());
        all.insert(all.end(), lower.begin(), lower.end());
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 1; i < upper.size(); ++i) {
            const auto a = view.project(upper[i - 1], o);
            const auto b = view.project(upper[i], o);
            const auto c = view.project(lower[i], o);
            const auto d = view.project(lower[i - 1], o);
            const Color col = shade((a.depth + b.depth + c.depth + d.depth) * 0.25);
            if (o.fill) {
                target.triangle(a, b, c, col);
                target.triangle(a, c, d, col);
            } else {
                target.line(a, b, col);
                target.line(c, d, col);
            }
        }
        return target.finish();
    }
};

inline ChartOutput ribbon3d(std::span<const Vec3> upper, std::span<const Vec3> lower,
                            const RibbonOpts& o = {}, const IProjector* injected = nullptr) {
    return Ribbon{}(upper, lower, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
