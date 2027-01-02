// density —— density.hpp —— 4D 密度投影：沿 w 求和/取最大，落到 3D 点阵
// density.hpp —— 4D 密度投影：沿 w 求和/取最大，落到 3D 点阵
#ifndef TERMCHART_CHART_SPATIAL4D_DENSITY_HPP
#define TERMCHART_CHART_SPATIAL4D_DENSITY_HPP

#include <algorithm>
#include <cmath>
#include <span>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

enum class Density4Reduce { Sum, Max };

struct Density4Opts : View4Options {
    Density4Reduce reduce = Density4Reduce::Sum;
    std::size_t w_steps = 16;
};

class Density4 {
public:
    ChartOutput operator()(std::span<const Vec4> pts, const Density4Opts& o = {}) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        const std::size_t buckets = std::max<std::size_t>(1, o.w_steps);
        std::vector<double> acc(pts.size(), 0.0);
        for (const Vec4& p : pts) {
            const std::size_t b = std::min(buckets - 1,
                static_cast<std::size_t>(std::max(0.0, (p[3] - view.wmin) /
                    std::max(1e-9, view.wmax - view.wmin) * static_cast<double>(buckets))));
            if (o.reduce == Density4Reduce::Sum) acc[b] += 1.0;
            else acc[b] = std::max(acc[b], 1.0);
        }
        double peak = 1e-9;
        for (double v : acc) peak = std::max(peak, v);
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const double t = acc[std::min(acc.size() - 1,
                static_cast<std::size_t>(std::max(0.0, (pts[i][3] - view.wmin) /
                    std::max(1e-9, view.wmax - view.wmin) * static_cast<double>(buckets))))] / peak;
            target.point(view.project(pts[i], o), spatial3d::shade(t), 0.35);
        }
        out = target.finish();
        add_note(out, "reduce", o.reduce == Density4Reduce::Sum ? "sum" : "max");
        return out;
    }
};

inline ChartOutput density4d(std::span<const Vec4> pts, const Density4Opts& o = {}) {
    return Density4{}(pts, o);
}

}  // namespace termchart::chart::spatial4d

#endif
