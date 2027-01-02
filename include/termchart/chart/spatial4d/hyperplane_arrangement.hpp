// hyperplane_arrangement —— hyperplane_arrangement.hpp —— 超平面分割的 4D 胞腔：采样符号模式去重后投影
// hyperplane_arrangement.hpp —— 超平面分割的 4D 胞腔：采样符号模式去重后投影
#ifndef TERMCHART_CHART_SPATIAL4D_HYPERPLANE_ARRANGEMENT_HPP
#define TERMCHART_CHART_SPATIAL4D_HYPERPLANE_ARRANGEMENT_HPP

#include <algorithm>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct HyperplaneArrangementOpts : View4Options {
    std::size_t res = 8;
    double extent = 1.0;
    std::size_t max_cells = 4096;
};

class HyperplaneArrangement {
public:
    ChartOutput operator()(std::span<const std::function<double(const Vec4&)>> planes,
                           const HyperplaneArrangementOpts& o = {}) const {
        ChartOutput out;
        if (planes.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const std::size_t n = std::max<std::size_t>(2, o.res);
        std::vector<Vec4> pts;
        std::uint64_t mask_prev = 0;
        for (std::size_t k = 0; k < n; ++k) {
            for (std::size_t j = 0; j < n; ++j) {
                for (std::size_t i = 0; i < n; ++i) {
                    const Vec4 p{-o.extent + 2.0 * o.extent * static_cast<double>(i) / static_cast<double>(n - 1),
                                 -o.extent + 2.0 * o.extent * static_cast<double>(j) / static_cast<double>(n - 1),
                                 -o.extent + 2.0 * o.extent * static_cast<double>(k) / static_cast<double>(n - 1),
                                 -o.extent + 2.0 * o.extent * static_cast<double>(k) / static_cast<double>(n - 1)};
                    std::uint64_t mask = 0;
                    for (std::size_t h = 0; h < std::min<std::size_t>(planes.size(), 16); ++h) {
                        if (planes[h](p) >= 0.0) mask |= std::uint64_t{1} << h;
                    }
                    if (mask != mask_prev) pts.push_back(p);
                    mask_prev = mask;
                }
            }
        }
        if (pts.size() > o.max_cells) {
            add_note(out, "decimated", std::to_string(pts.size() - o.max_cells));
            pts.resize(o.max_cells);
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (const Vec4& p : pts) {
            target.point(view.project(p, o), cell_shade(p[3], 0.8, 2.0 * o.extent), 0.3);
        }
        out = target.finish();
        add_note(out, "cells", std::to_string(pts.size()));
        return out;
    }
};

}  // namespace termchart::chart::spatial4d

#endif
