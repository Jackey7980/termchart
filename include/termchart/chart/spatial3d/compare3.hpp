// compare3 —— compare3.hpp —— 多曲面错位对比（小倍数 + 共享坐标）
// compare3.hpp —— 多曲面错位对比（小倍数 + 共享坐标）
#ifndef TERMCHART_CHART_SPATIAL3D_COMPARE3_HPP
#define TERMCHART_CHART_SPATIAL3D_COMPARE3_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct CompareOpts : ViewOptions {
    double offset = 2.0;
};

class Compare3 {
public:
    ChartOutput operator()(std::span<const std::vector<Vec3>> surfaces, const CompareOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (surfaces.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> all;
        for (const auto& s : surfaces) all.insert(all.end(), s.begin(), s.end());
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 0; i < surfaces.size(); ++i) {
            const double dx = static_cast<double>(i) * o.offset;
            std::vector<Vec3> moved;
            moved.reserve(surfaces[i].size());
            for (const Vec3& p : surfaces[i]) moved.push_back(p + Vec3{dx, 0.0, 0.0});
            emit_lines(target, view, o, moved, false,
                       shade(static_cast<double>(i) / static_cast<double>(surfaces.size())));
        }
        out = target.finish();
        add_note(out, "comparison", "shared-coordinates");
        return out;
    }
};

inline ChartOutput compare3d(std::span<const std::vector<Vec3>> surfaces, const CompareOpts& o = {},
                             const IProjector* injected = nullptr) {
    return Compare3{}(surfaces, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
