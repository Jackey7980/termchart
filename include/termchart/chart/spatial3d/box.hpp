// box —— box.hpp —— 三维箱线：四分位盒 + 须 + 离群点
// box.hpp —— 三维箱线：四分位盒 + 须 + 离群点
#ifndef TERMCHART_CHART_SPATIAL3D_BOX_HPP
#define TERMCHART_CHART_SPATIAL3D_BOX_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Box3 {
    std::vector<double> values{};
    Vec3 at{};
    double width = 0.6;
};

struct BoxOpts : ViewOptions {};

class Box {
public:
    ChartOutput operator()(std::span<const Box3> boxes, const BoxOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (boxes.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> pts;
        for (const Box3& b : boxes) {
            pts.push_back(b.at);
            pts.push_back(b.at + Vec3{0.0, 0.0, 1.0});
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (const Box3& b : boxes) {
            std::vector<double> v = b.values;
            if (v.empty()) continue;
            std::sort(v.begin(), v.end());
            const auto q = [&](double p) {
                const double at = p * static_cast<double>(v.size() - 1);
                const std::size_t i = static_cast<std::size_t>(std::floor(at));
                const std::size_t j = std::min(v.size() - 1, i + 1);
                return v[i] + (v[j] - v[i]) * (at - static_cast<double>(i));
            };
            const double q1 = q(0.25), q2 = q(0.5), q3 = q(0.75);
            const double iqr = q3 - q1;
            const double lo = q1 - 1.5 * iqr, hi = q3 + 1.5 * iqr;
            const double hx = b.width * 0.5;
            const Vec3 b0{b.at.x - hx, b.at.y, q1};
            const Vec3 b1{b.at.x + hx, b.at.y, q3};
            const auto pa = view.project(b0, o), pb = view.project(b1, o);
            target.triangle(pa, view.project(Vec3{b.at.x + hx, b.at.y, q1}, o), pb,
                            Color::rgb(120, 190, 230));
            target.triangle(pa, pb, view.project(Vec3{b.at.x - hx, b.at.y, q3}, o),
                            Color::rgb(120, 190, 230));
            target.line(view.project(Vec3{b.at.x, b.at.y, lo}, o), pa, Color::rgb(200, 210, 225));
            target.line(pb, view.project(Vec3{b.at.x, b.at.y, hi}, o), Color::rgb(200, 210, 225));
            target.line(view.project(Vec3{b.at.x - hx * 0.7, b.at.y, q2}, o),
                        view.project(Vec3{b.at.x + hx * 0.7, b.at.y, q2}, o), Color::rgb(250, 230, 120));
            for (double x : v) {
                if (x < lo || x > hi) target.point(view.project(Vec3{b.at.x, b.at.y, x}, o),
                                                   Color::rgb(230, 90, 90), 0.25);
            }
        }
        return target.finish();
    }
};

inline ChartOutput box3d(std::span<const Box3> boxes, const BoxOpts& o = {},
                         const IProjector* injected = nullptr) {
    return Box{}(boxes, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
