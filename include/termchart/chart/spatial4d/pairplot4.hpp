// pairplot4 —— pairplot4.hpp —— 4D 成对散点矩阵：6 对投影的小多图
// pairplot4.hpp —— 4D 成对散点矩阵：6 对投影的小多图
#ifndef TERMCHART_CHART_SPATIAL4D_PAIRPLOT4_HPP
#define TERMCHART_CHART_SPATIAL4D_PAIRPLOT4_HPP

#include <span>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct PairPlot4Opts : View4Options {
    double panel = 10.0;
};

class PairPlot4 {
public:
    ChartOutput operator()(std::span<const Vec4> pts, const PairPlot4Opts& o = {}) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        spatial3d::RasterTarget target(o.cols, o.rows);
        const std::size_t pairs[6][2] = {{0,1},{0,2},{0,3},{1,2},{1,3},{2,3}};
        for (int p = 0; p < 6; ++p) {
            double vmin = 1e100, vmax = -1e100;
            for (const Vec4& q : pts) {
                vmin = std::min(vmin, q[pairs[p][0]]);
                vmax = std::max(vmax, q[pairs[p][0]]);
                vmin = std::min(vmin, q[pairs[p][1]]);
                vmax = std::max(vmax, q[pairs[p][1]]);
            }
            if (!(vmax > vmin)) { vmin = -1.0; vmax = 1.0; }
            const double ox = static_cast<double>(p % 3) * o.panel;
            const double oy = static_cast<double>(p / 3) * o.panel;
            target.overlay_text(ox, oy, "d" + std::to_string(pairs[p][0]) + "-d" +
                                            std::to_string(pairs[p][1]), Color::rgb(180, 190, 205));
            for (const Vec4& q : pts) {
                const double x = (q[pairs[p][0]] - vmin) / (vmax - vmin) * (o.panel - 1.0);
                const double y = (q[pairs[p][1]] - vmin) / (vmax - vmin) * (o.panel - 1.0);
                target.overlay_rect(ox + x, oy + y, 0.6, 0.4, spatial3d::shade(q[3]));
            }
        }
        out = target.finish();
        add_note(out, "panels", "6");
        return out;
    }
};

inline ChartOutput pairplot4d(std::span<const Vec4> pts, const PairPlot4Opts& o = {}) {
    return PairPlot4{}(pts, o);
}

}  // namespace termchart::chart::spatial4d

#endif
