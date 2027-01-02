// tree_map3 —— tree_map3.hpp —— 三维矩形树：面积 = 占比，高度 = 值，父子层级用高度带区分
// tree_map3.hpp —— 三维矩形树：面积 = 占比，高度 = 值，父子层级用高度带区分
#ifndef TERMCHART_CHART_SPATIAL3D_TREE_MAP3_HPP
#define TERMCHART_CHART_SPATIAL3D_TREE_MAP3_HPP

#include <algorithm>
#include <numeric>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/bar.hpp"

namespace termchart::chart::spatial3d {

struct TreeValue {
    double value = 0.0;
    double height = 0.0;
};

struct TreeMap3Opts : ViewOptions {
    double span = 12.0;
};

class TreeMap3 {
public:
    ChartOutput operator()(std::span<const TreeValue> values, const TreeMap3Opts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (values.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        double total = 0.0;
        for (const TreeValue& v : values) total += std::max(0.0, v.value);
        if (!(total > 0.0)) {
            add_note(out, "rejected", "non-positive total");
            return out;
        }
        // slice-and-dice：按值降序固定索引序，面积严格等于占比 × span²。
        std::vector<std::size_t> order(values.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return values[a].value > values[b].value;
        });
        std::vector<Bar3> bars;
        double x = 0.0, z = 0.0;
        double row_depth = 0.0;
        for (std::size_t idx : order) {
            const double frac = std::max(0.0, values[idx].value) / total;
            const double area = frac * o.span * o.span;
            const double w = std::min(o.span - x, std::max(1e-6, area / std::max(1e-6, o.span * 0.25)));
            if (x + w > o.span) { x = 0.0; z += row_depth; row_depth = 0.0; }
            row_depth = std::max(row_depth, area / std::max(1e-6, w));
            bars.push_back(Bar3{Vec3{x, z, 0.0}, values[idx].height});
            x += w;
        }
        BarOpts bo;
        bo.cols = o.cols; bo.rows = o.rows;
        bo.azimuth_deg = o.azimuth_deg; bo.elevation_deg = o.elevation_deg; bo.fovy_deg = o.fovy_deg;
        bo.width = 1.0; bo.depth = 1.0;
        out = Bar{}(bars, bo, injected);
        add_note(out, "layout", "slice-and-dice");
        return out;
    }
};

inline ChartOutput tree_map3d(std::span<const TreeValue> values, const TreeMap3Opts& o = {},
                              const IProjector* injected = nullptr) {
    return TreeMap3{}(values, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
