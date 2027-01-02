// slice_view —— slice_view.hpp —— 4D 切片 → 3D 呈现：几何由调用方给定，本图种只投影与着色
// slice_view.hpp —— 4D 切片 → 3D 呈现：几何由调用方给定，本图种只投影与着色
#ifndef TERMCHART_CHART_SPATIAL4D_SLICE_VIEW_HPP
#define TERMCHART_CHART_SPATIAL4D_SLICE_VIEW_HPP

#include <functional>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Slice4Opts : View4Options {
    std::size_t res = 12;
    double w = 0.0;
    double extent = 1.0;
};

class SliceView4 {
public:
    ChartOutput operator()(const std::function<double(double, double, double)>& field,
                           const Slice4Opts& o = {}) const {
        ChartOutput out;
        const std::size_t n = std::max<std::size_t>(2, o.res);
        std::vector<Vec4> pts;
        for (std::size_t j = 0; j < n; ++j) {
            for (std::size_t i = 0; i < n; ++i) {
                const double x = -o.extent + 2.0 * o.extent * static_cast<double>(i) / static_cast<double>(n - 1);
                const double y = -o.extent + 2.0 * o.extent * static_cast<double>(j) / static_cast<double>(n - 1);
                pts.push_back(Vec4{x, y, field(x, y, o.w), o.w});
            }
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t j = 0; j < n; ++j) {
            std::vector<Vec4> line;
            for (std::size_t i = 0; i < n; ++i) line.push_back(pts[j * n + i]);
            emit4_lines(target, view, o, line, false,
                        spatial3d::shade(static_cast<double>(j) / static_cast<double>(n - 1)));
        }
        out = target.finish();
        add_note(out, "slice", "external-geometry");
        return out;
    }
};

inline ChartOutput slice_view4d(const std::function<double(double, double, double)>& field,
                                const Slice4Opts& o = {}) {
    return SliceView4{}(field, o);
}

}  // namespace termchart::chart::spatial4d

#endif
