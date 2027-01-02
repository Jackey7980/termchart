// band —— band.hpp —— 置信带 / 误差带：上下界张成并缝合
// band.hpp —— 置信带 / 误差带：上下界张成并缝合
#ifndef TERMCHART_CHART_SPATIAL3D_BAND_HPP
#define TERMCHART_CHART_SPATIAL3D_BAND_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct BandOpts : ViewOptions {
    bool fill = true;
};

class Band {
public:
    ChartOutput operator()(std::span<const Vec3> lower, std::span<const Vec3> upper,
                           const BandOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (lower.size() < 2 || lower.size() != upper.size()) {
            add_note(out, "rejected", "band needs two equal boundaries of >=2 points");
            return out;
        }
        std::vector<Vec3> all(lower.begin(), lower.end());
        all.insert(all.end(), upper.begin(), upper.end());
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 1; i < lower.size(); ++i) {
            const auto a = view.project(lower[i - 1], o);
            const auto b = view.project(lower[i], o);
            const auto c = view.project(upper[i], o);
            const auto d = view.project(upper[i - 1], o);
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

inline ChartOutput band3d(std::span<const Vec3> lower, std::span<const Vec3> upper,
                          const BandOpts& o = {}, const IProjector* injected = nullptr) {
    return Band{}(lower, upper, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
