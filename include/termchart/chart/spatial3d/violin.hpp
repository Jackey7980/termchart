// violin —— violin.hpp —— 三维小提琴：核密度轮廓（高斯核，逐样本累加，索引升序固定）
// violin.hpp —— 三维小提琴：核密度轮廓（高斯核，逐样本累加，索引升序固定）
#ifndef TERMCHART_CHART_SPATIAL3D_VIOLIN_HPP
#define TERMCHART_CHART_SPATIAL3D_VIOLIN_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Violin3 {
    std::vector<double> values{};
    Vec3 at{};
    double width = 0.8;
};

struct ViolinOpts : ViewOptions {
    std::size_t samples = 24;
    double bandwidth = -1.0;  // <=0 自动按 Silverman 近似
};

class Violin {
public:
    ChartOutput operator()(std::span<const Violin3> groups, const ViolinOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (groups.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> pts;
        for (const Violin3& g : groups) {
            pts.push_back(g.at);
            pts.push_back(g.at + Vec3{0.0, 0.0, 1.0});
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        const std::size_t n = std::max<std::size_t>(4, o.samples);
        for (const Violin3& g : groups) {
            if (g.values.empty()) continue;
            double mean = 0.0;
            for (double x : g.values) mean += x;
            mean /= static_cast<double>(g.values.size());
            double var = 0.0;
            for (double x : g.values) var += (x - mean) * (x - mean);
            var /= static_cast<double>(g.values.size());
            const double sigma = std::sqrt(std::max(1e-12, var));
            const double h = o.bandwidth > 0.0 ? o.bandwidth
                                                : 1.06 * sigma * std::pow(static_cast<double>(g.values.size()), -0.2);
            double peak = 0.0;
            std::vector<double> density(n);
            for (std::size_t k = 0; k < n; ++k) {
                const double y = mean - 3.0 * sigma + 6.0 * sigma * static_cast<double>(k) /
                                                       static_cast<double>(n - 1);
                double sum = 0.0;
                for (double x : g.values) {
                    const double t = (y - x) / h;
                    sum += std::exp(-0.5 * t * t);
                }
                density[k] = sum / (static_cast<double>(g.values.size()) * h);
                peak = std::max(peak, density[k]);
            }
            if (!(peak > 0.0)) continue;
            std::vector<Vec3> left, right;
            for (std::size_t k = 0; k < n; ++k) {
                const double y = mean - 3.0 * sigma + 6.0 * sigma * static_cast<double>(k) /
                                                       static_cast<double>(n - 1);
                const double w = g.width * 0.5 * density[k] / peak;
                left.push_back(Vec3{g.at.x - w, g.at.y, y});
                right.push_back(Vec3{g.at.x + w, g.at.y, y});
            }
            emit_lines(target, view, o, left, false, Color::rgb(150, 210, 235));
            emit_lines(target, view, o, right, false, Color::rgb(150, 210, 235));
        }
        return target.finish();
    }
};

inline ChartOutput violin3d(std::span<const Violin3> groups, const ViolinOpts& o = {},
                            const IProjector* injected = nullptr) {
    return Violin{}(groups, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
