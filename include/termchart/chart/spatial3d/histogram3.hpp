// histogram3 —— histogram3.hpp —— 3D 直方/体素柱阵：线性分箱后复用 bar 几何
// histogram3.hpp —— 3D 直方/体素柱阵：线性分箱后复用 bar 几何
#ifndef TERMCHART_CHART_SPATIAL3D_HISTOGRAM3_HPP
#define TERMCHART_CHART_SPATIAL3D_HISTOGRAM3_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/bar.hpp"

namespace termchart::chart::spatial3d {

struct Histogram3Opts : ViewOptions {
    std::size_t bins = 12;
    double width = 0.4;
    double depth = 0.4;
    double xmin = 0.0;
    double xmax = 1.0;
};

class Histogram3 {
public:
    ChartOutput operator()(std::span<const double> values, const Histogram3Opts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (values.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const std::size_t bins = std::max<std::size_t>(1, o.bins);
        std::vector<std::size_t> counts(bins, 0);
        std::size_t dropped = 0;
        for (double x : values) {
            if (!valid_coord(x) || !(o.xmax > o.xmin)) {
                ++dropped;
                continue;
            }
            const double k = (x - o.xmin) / (o.xmax - o.xmin);
            const std::size_t i = std::min(bins - 1, static_cast<std::size_t>(std::max(0.0, k * static_cast<double>(bins))));
            ++counts[i];
        }
        std::vector<Bar3> bars;
        bars.reserve(bins);
        const double step = (o.xmax - o.xmin) / static_cast<double>(bins);
        std::size_t max_count = 1;
        for (std::size_t i = 0; i < bins; ++i) max_count = std::max(max_count, counts[i]);
        for (std::size_t i = 0; i < bins; ++i) {
            bars.push_back(Bar3{Vec3{o.xmin + step * (static_cast<double>(i) + 0.5), 0.0, 0.0},
                                static_cast<double>(counts[i]) / static_cast<double>(max_count)});
        }
        BarOpts bo;
        bo.cols = o.cols;
        bo.rows = o.rows;
        bo.azimuth_deg = o.azimuth_deg;
        bo.elevation_deg = o.elevation_deg;
        bo.fovy_deg = o.fovy_deg;
        bo.width = o.width;
        bo.depth = o.depth;
        out = Bar{}(bars, bo, injected);
        if (dropped > 0) add_note(out, "invalid", std::to_string(dropped));
        add_note(out, "bins", std::to_string(bins));
        return out;
    }
};

inline ChartOutput histogram3d(std::span<const double> values, const Histogram3Opts& o = {},
                               const IProjector* injected = nullptr) {
    return Histogram3{}(values, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
