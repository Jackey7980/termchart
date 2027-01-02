// contour —— contour.hpp —— 切片等值线 + 吊帘：marching squares 逐层提取，最后画吊帘
// contour.hpp —— 切片等值线 + 吊帘：marching squares 逐层提取，最后画吊帘
#ifndef TERMCHART_CHART_SPATIAL3D_CONTOUR_HPP
#define TERMCHART_CHART_SPATIAL3D_CONTOUR_HPP

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct ContourOpts : ViewOptions {
    std::size_t nx = 20;
    std::size_t ny = 20;
    int levels = 4;
    double z_level = 0.0;
};

class Contour {
public:
    ChartOutput operator()(const std::function<double(double, double)>& f, double x0, double x1,
                           double y0, double y1, const ContourOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t nx = std::max<std::size_t>(2, o.nx);
        const std::size_t ny = std::max<std::size_t>(2, o.ny);
        std::vector<std::vector<double>> v(ny + 1, std::vector<double>(nx + 1));
        double vmin = 1e100, vmax = -1e100;
        for (std::size_t j = 0; j <= ny; ++j) {
            for (std::size_t i = 0; i <= nx; ++i) {
                const double x = x0 + (x1 - x0) * static_cast<double>(i) / static_cast<double>(nx);
                const double y = y0 + (y1 - y0) * static_cast<double>(j) / static_cast<double>(ny);
                v[j][i] = f(x, y);
                vmin = std::min(vmin, v[j][i]);
                vmax = std::max(vmax, v[j][i]);
            }
        }
        if (!(vmax > vmin)) {
            add_note(out, "rejected", "constant field");
            return out;
        }
        std::vector<Vec3> all;
        for (std::size_t j = 0; j <= ny; j += std::max<std::size_t>(1, ny / 8)) {
            for (std::size_t i = 0; i <= nx; i += std::max<std::size_t>(1, nx / 8)) {
                all.push_back(Vec3{x0 + (x1 - x0) * static_cast<double>(i) / static_cast<double>(nx),
                                   y0 + (y1 - y0) * static_cast<double>(j) / static_cast<double>(ny), v[j][i]});
            }
        }
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        const int levels = std::max(0, o.levels);
        for (int l = 1; l <= levels; ++l) {
            const double iso = vmin + (vmax - vmin) * static_cast<double>(l) / static_cast<double>(levels + 1);
            for (std::size_t j = 0; j < ny; ++j) {
                for (std::size_t i = 0; i < nx; ++i) {
                    const double a = v[j][i], b = v[j][i + 1], d = v[j + 1][i];
                    const auto lerp = [](double p, double q, double va, double vb, double iso_v) {
                        const double t = std::fabs(vb - va) > 1e-12 ? (iso_v - va) / (vb - va) : 0.0;
                        return p + (q - p) * t;
                    };
                    const Color col = shade(static_cast<double>(l) / static_cast<double>(levels + 1));
                    if ((a < iso) != (b < iso)) {
                        const double xx = lerp(x0, x1, a, b, iso);
                        target.line(view.project(Vec3{xx, y0, iso}, o),
                                    view.project(Vec3{xx, y1, iso}, o), col);
                    }
                    if ((a < iso) != (d < iso)) {
                        const double yy = lerp(y0, y1, a, d, iso);
                        target.line(view.project(Vec3{x0, yy, iso}, o),
                                    view.project(Vec3{x1, yy, iso}, o), col);
                    }
                }
            }
        }
        return target.finish();
    }
};

inline ChartOutput contour3d(const std::function<double(double, double)>& f, double x0, double x1,
                             double y0, double y1, const ContourOpts& o = {},
                             const IProjector* injected = nullptr) {
    return Contour{}(f, x0, x1, y0, y1, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
