// hypersurface —— hypersurface.hpp —— w=f(x,y,z) 超曲面：切片族 + 时间轴展开
// hypersurface.hpp —— w=f(x,y,z) 超曲面：切片族 + 时间轴展开
#ifndef TERMCHART_CHART_SPATIAL4D_HYPERSURFACE_HPP
#define TERMCHART_CHART_SPATIAL4D_HYPERSURFACE_HPP

#include <algorithm>
#include <functional>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct HypersurfaceOpts : View4Options {
    std::size_t res = 8;
    double extent = 1.0;
};

class Hypersurface {
public:
    ChartOutput operator()(const std::function<double(double, double, double)>& f,
                           const HypersurfaceOpts& o = {}) const {
        ChartOutput out;
        const std::size_t n = std::max<std::size_t>(2, o.res);
        std::vector<Vec4> pts;
        pts.reserve(n * n * n);
        for (std::size_t k = 0; k < n; ++k) {
            for (std::size_t j = 0; j < n; ++j) {
                for (std::size_t i = 0; i < n; ++i) {
                    const double x = -o.extent + 2.0 * o.extent * static_cast<double>(i) / static_cast<double>(n - 1);
                    const double y = -o.extent + 2.0 * o.extent * static_cast<double>(j) / static_cast<double>(n - 1);
                    const double z = -o.extent + 2.0 * o.extent * static_cast<double>(k) / static_cast<double>(n - 1);
                    pts.push_back(Vec4{x, y, z, f(x, y, z)});
                }
            }
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t k = 0; k < n; ++k) {
            for (std::size_t j = 0; j < n; ++j) {
                std::vector<Vec4> line;
                for (std::size_t i = 0; i < n; ++i) line.push_back(pts[(k * n + j) * n + i]);
                emit4_lines(target, view, o, line, false,
                            spatial3d::shade(static_cast<double>(k) / static_cast<double>(n - 1)));
            }
        }
        out = target.finish();
        add_note(out, "slices", std::to_string(n));
        return out;
    }
};

inline ChartOutput hypersurface4d(const std::function<double(double, double, double)>& f,
                                  const HypersurfaceOpts& o = {}) {
    return Hypersurface{}(f, o);
}

}  // namespace termchart::chart::spatial4d

#endif
