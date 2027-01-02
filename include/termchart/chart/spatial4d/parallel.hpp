// parallel —— parallel.hpp —— 真·四轴平行坐标：4 条轴 + 折线束
// parallel.hpp —— 真·四轴平行坐标：4 条轴 + 折线束
#ifndef TERMCHART_CHART_SPATIAL4D_PARALLEL_HPP
#define TERMCHART_CHART_SPATIAL4D_PARALLEL_HPP

#include <algorithm>
#include <span>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Parallel4Opts : View4Options {
    double width = 40.0;
    double height = 18.0;
};

class Parallel4 {
public:
    ChartOutput operator()(std::span<const Vec4> rows, const Parallel4Opts& o = {}) const {
        ChartOutput out;
        if (rows.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        double lo[4] = {1e100, 1e100, 1e100, 1e100};
        double hi[4] = {-1e100, -1e100, -1e100, -1e100};
        for (const Vec4& r : rows) {
            for (std::size_t a = 0; a < 4; ++a) {
                lo[a] = std::min(lo[a], r[a]);
                hi[a] = std::max(hi[a], r[a]);
            }
        }
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t a = 0; a < 4; ++a) {
            const double x = static_cast<double>(a) / 3.0 * o.width;
            target.overlay_line(x, 0.0, x, o.height, Color::rgb(150, 160, 180));
            target.overlay_text(x, o.height + 0.5, "d" + std::to_string(a), Color::rgb(200, 210, 225));
        }
        for (const Vec4& r : rows) {
            std::vector<std::pair<double, double>> path;
            for (std::size_t a = 0; a < 4; ++a) {
                const double t = hi[a] > lo[a] ? (r[a] - lo[a]) / (hi[a] - lo[a]) : 0.5;
                path.emplace_back(static_cast<double>(a) / 3.0 * o.width, (1.0 - t) * o.height);
            }
            for (std::size_t i = 1; i < path.size(); ++i) {
                target.overlay_line(path[i - 1].first, path[i - 1].second, path[i].first,
                                    path[i].second, cell_shade(r[3], 0.7, std::max(1e-9, hi[3] - lo[3])));
            }
        }
        out = target.finish();
        add_note(out, "axes", "4");
        return out;
    }
};

inline ChartOutput parallel4d(std::span<const Vec4> rows, const Parallel4Opts& o = {}) {
    return Parallel4{}(rows, o);
}

}  // namespace termchart::chart::spatial4d

#endif
