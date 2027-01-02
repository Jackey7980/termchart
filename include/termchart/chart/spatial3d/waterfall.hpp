// waterfall —— waterfall.hpp —— 瀑布图：等距错位的一列剖面，层序 = 数据序 = 绘制序
// waterfall.hpp —— 瀑布图：等距错位的一列剖面，层序 = 数据序 = 绘制序
#ifndef TERMCHART_CHART_SPATIAL3D_WATERFALL_HPP
#define TERMCHART_CHART_SPATIAL3D_WATERFALL_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct WaterfallOpts : ViewOptions {
    double offset_x = 0.6;
    double offset_y = 0.8;
};

class Waterfall {
public:
    ChartOutput operator()(std::span<const std::vector<Vec3>> slices, const WaterfallOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (slices.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> all;
        for (const auto& s : slices) {
            all.insert(all.end(), s.begin(), s.end());
        }
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 0; i < slices.size(); ++i) {
            const double dx = static_cast<double>(i) * o.offset_x;
            const double dy = static_cast<double>(i) * o.offset_y;
            std::vector<Vec3> moved;
            moved.reserve(slices[i].size());
            for (const Vec3& p : slices[i]) moved.push_back(p + Vec3{dx, dy, 0.0});
            emit_lines(target, view, o, moved, false, shade(static_cast<double>(i) /
                                                             static_cast<double>(slices.size())));
        }
        out = target.finish();
        add_note(out, "layer_order", "data");
        return out;
    }
};

inline ChartOutput waterfall3d(std::span<const std::vector<Vec3>> slices,
                               const WaterfallOpts& o = {}, const IProjector* injected = nullptr) {
    return Waterfall{}(slices, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
