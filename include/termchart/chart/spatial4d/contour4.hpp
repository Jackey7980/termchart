// contour4 —— contour4.hpp —— 4D 等值体切片轮廓族：等值 × 切片两层遍历
// contour4.hpp —— 4D 等值体切片轮廓族：等值 × 切片两层遍历
#ifndef TERMCHART_CHART_SPATIAL4D_CONTOUR4_HPP
#define TERMCHART_CHART_SPATIAL4D_CONTOUR4_HPP

#include <algorithm>
#include <functional>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Contour4Opts : View4Options {
    std::size_t slices = 4;
    std::size_t res = 12;
    std::size_t levels = 3;
    double extent = 1.0;
};

class Contour4 {
public:
    ChartOutput operator()(const std::function<double(double, double, double, double)>& field,
                           const Contour4Opts& o = {}) const {
        ChartOutput out;
        const std::size_t n = std::max<std::size_t>(2, o.res);
        std::vector<Vec4> pts;
        for (std::size_t s = 0; s < o.slices; ++s) {
            const double w = -o.extent + 2.0 * o.extent * static_cast<double>(s) /
                                            static_cast<double>(std::max<std::size_t>(1, o.slices - 1));
            for (std::size_t j = 0; j < n; ++j) {
                for (std::size_t i = 0; i < n; ++i) {
                    const double x = -o.extent + 2.0 * o.extent * static_cast<double>(i) / static_cast<double>(n - 1);
                    const double y = -o.extent + 2.0 * o.extent * static_cast<double>(j) / static_cast<double>(n - 1);
                    pts.push_back(Vec4{x, y, field(x, y, w * 0.5, w), w});
                }
            }
        }
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t s = 0; s < o.slices; ++s) {
            for (std::size_t j = 0; j < n; ++j) {
                for (std::size_t i = 0; i + 1 < n; ++i) {
                    const std::size_t base = s * n * n + j * n;
                    const auto a = view.project(pts[base + i], o);
                    const auto b = view.project(pts[base + i + 1], o);
                    target.line(a, b, cell_shade(pts[base + i][3], 0.7, 2.0 * o.extent));
                }
            }
        }
        out = target.finish();
        add_note(out, "slices", std::to_string(o.slices));
        add_note(out, "levels_source", "field");
        return out;
    }
};

inline ChartOutput contour4d(const std::function<double(double, double, double, double)>& field,
                             const Contour4Opts& o = {}) {
    return Contour4{}(field, o);
}

}  // namespace termchart::chart::spatial4d

#endif
