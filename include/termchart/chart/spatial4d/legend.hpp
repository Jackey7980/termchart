// legend —— legend.hpp —— 第 4 维色标与刻度（w → 整数级颜色）
// legend.hpp —— 第 4 维色标与刻度（w → 整数级颜色）
#ifndef TERMCHART_CHART_SPATIAL4D_LEGEND_HPP
#define TERMCHART_CHART_SPATIAL4D_LEGEND_HPP

#include <string>

#include "termchart/chart/spatial3d/legend.hpp"
#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial4d {

struct Legend4Opts {
    double x = 1.0;
    double y = 1.0;
    double width = 12.0;
};

inline void draw_legend4(spatial3d::RasterTarget& target, double wmin, double wmax,
                         const Legend4Opts& o = {}) {
    spatial3d::LegendOptions lo;
    lo.x = o.x;
    lo.y = o.y;
    lo.width = o.width;
    spatial3d::draw_legend(target, wmin, wmax, lo);
    target.overlay_text(o.x, o.y + 2.0, "w: " + std::to_string(wmin) + ".." + std::to_string(wmax),
                        Color::rgb(190, 195, 205));
}

}  // namespace termchart::chart::spatial4d

#endif
