// polar3 —— polar3.hpp —— 径向三维柱 / 玫瑰曲面：极坐标 (θ,r) + 高度
// polar3.hpp —— 径向三维柱 / 玫瑰曲面：极坐标 (θ,r) + 高度
#ifndef TERMCHART_CHART_SPATIAL3D_POLAR3_HPP
#define TERMCHART_CHART_SPATIAL3D_POLAR3_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Polar3Value {
    double theta = 0.0;
    double radius = 0.0;
    double height = 0.0;
};

struct Polar3Opts : ViewOptions {
    double width = 0.25;
    bool surface = false;  // true = 玫瑰曲面，false = 径向柱
};

class Polar3 {
public:
    ChartOutput operator()(std::span<const Polar3Value> values, const Polar3Opts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (values.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> pts;
        pts.reserve(values.size() * 2);
        for (const Polar3Value& v : values) {
            if (!valid_coord(v.theta) || !valid_coord(v.radius) || !valid_coord(v.height)) continue;
            const Vec3 base{std::cos(v.theta) * v.radius, std::sin(v.theta) * v.radius, 0.0};
            pts.push_back(base);
            pts.push_back(base + Vec3{0.0, 0.0, v.height});
        }
        if (pts.empty()) {
            add_note(out, "invalid", std::to_string(values.size()));
            return out;
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        if (o.surface) {
            std::vector<Vec3> ring;
            for (std::size_t i = 0; i < values.size(); ++i) {
                ring.push_back(pts[i * 2 + 1]);
            }
            emit_lines(target, view, o, ring, true, Color::rgb(210, 130, 190));
            for (std::size_t i = 0; i < values.size(); ++i) {
                target.line(view.project(pts[i * 2], o), view.project(pts[i * 2 + 1], o),
                            Color::rgb(140, 90, 140));
            }
        } else {
            for (std::size_t i = 0; i < values.size(); ++i) {
                const Vec3 lo = pts[i * 2], hi = pts[i * 2 + 1];
                const double dt = o.width / std::max(0.1, values[i].radius);
                const Vec3 a{std::cos(values[i].theta - dt) * values[i].radius,
                             std::sin(values[i].theta - dt) * values[i].radius, lo.z};
                const Vec3 b{std::cos(values[i].theta + dt) * values[i].radius,
                             std::sin(values[i].theta + dt) * values[i].radius, lo.z};
                const Vec3 c = b + Vec3{0.0, 0.0, hi.z};
                const Vec3 d = a + Vec3{0.0, 0.0, hi.z};
                const Color col = shade(view.project(hi, o).depth);
                target.triangle(view.project(a, o), view.project(b, o), view.project(c, o), col);
                target.triangle(view.project(a, o), view.project(c, o), view.project(d, o), col);
            }
        }
        return target.finish();
    }
};

inline ChartOutput polar3d(std::span<const Polar3Value> values, const Polar3Opts& o = {},
                           const IProjector* injected = nullptr) {
    return Polar3{}(values, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
