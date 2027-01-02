// spherechart —— spherechart.hpp —— 超球面片参数化：S³ 上的函数分布投影
// spherechart.hpp —— 超球面片参数化：S³ 上的函数分布投影
#ifndef TERMCHART_CHART_SPATIAL4D_SPHERECHART_HPP
#define TERMCHART_CHART_SPATIAL4D_SPHERECHART_HPP

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct SphereChartOpts : View4Options {
    std::size_t res = 10;
    double radius = 1.0;
};

class SphereChart {
public:
    ChartOutput operator()(const std::function<double(double, double, double)>& f,
                           const SphereChartOpts& o = {}) const {
        ChartOutput out;
        const std::size_t n = std::max<std::size_t>(4, o.res);
        std::vector<Vec4> pts;
        std::vector<double> value;
        for (std::size_t k = 0; k <= n; ++k) {
            const double psi = 3.141592653589793 * static_cast<double>(k) / static_cast<double>(n);
            for (std::size_t j = 0; j < n; ++j) {
                const double th = 6.283185307179586 * static_cast<double>(j) / static_cast<double>(n);
                for (std::size_t i = 0; i < n; ++i) {
                    const double ph = 6.283185307179586 * static_cast<double>(i) / static_cast<double>(n);
                    const Vec4 p{o.radius * std::cos(psi),
                                 o.radius * std::sin(psi) * std::cos(th),
                                 o.radius * std::sin(psi) * std::sin(th) * std::cos(ph),
                                 o.radius * std::sin(psi) * std::sin(th) * std::sin(ph)};
                    pts.push_back(p);
                    value.push_back(f(p[0], p[1], p[2]));
                }
            }
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 0; i < pts.size(); ++i) {
            target.point(view.project(pts[i], o), spatial3d::shade(util::clamp<double>(value[i], 0.0, 1.0)), 0.25);
        }
        out = target.finish();
        add_note(out, "manifold", "S3");
        return out;
    }
};

inline ChartOutput spherechart4d(const std::function<double(double, double, double)>& f,
                                 const SphereChartOpts& o = {}) {
    return SphereChart{}(f, o);
}

}  // namespace termchart::chart::spatial4d

#endif
