// lattice —— lattice.hpp —— 4D 点阵 / 超立方网格（w 层错位堆叠）
// lattice.hpp —— 4D 点阵 / 超立方网格（w 层错位堆叠）
#ifndef TERMCHART_CHART_SPATIAL4D_LATTICE_HPP
#define TERMCHART_CHART_SPATIAL4D_LATTICE_HPP

#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct LatticeOpts : View4Options {
    std::size_t per_side = 4;
    std::size_t layers = 4;
    double spacing = 0.6;
};

class Lattice {
public:
    ChartOutput operator()(const LatticeOpts& o = {}) const {
        ChartOutput out;
        std::vector<Vec4> pts;
        const std::size_t n = std::max<std::size_t>(2, o.per_side);
        for (std::size_t l = 0; l < o.layers; ++l) {
            const double w = static_cast<double>(l) * o.spacing;
            const double off = (l % 2 == 0) ? 0.0 : o.spacing * 0.5;
            for (std::size_t k = 0; k < n; ++k) {
                for (std::size_t j = 0; j < n; ++j) {
                    for (std::size_t i = 0; i < n; ++i) {
                        pts.push_back(Vec4{(static_cast<double>(i) + off) * o.spacing,
                                           (static_cast<double>(j) + off) * o.spacing,
                                           static_cast<double>(k) * o.spacing, w});
                    }
                }
            }
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (const Vec4& p : pts) {
            target.point(view.project(p, o), cell_shade(p[3], 0.8,
                         static_cast<double>(o.layers) * o.spacing), 0.25);
        }
        out = target.finish();
        add_note(out, "points", std::to_string(pts.size()));
        return out;
    }
};

inline ChartOutput lattice4d(const LatticeOpts& o = {}) { return Lattice{}(o); }

}  // namespace termchart::chart::spatial4d

#endif
