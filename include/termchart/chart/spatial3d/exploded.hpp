// exploded —— exploded.hpp —— 爆炸视图：质心方向投影到主导轴离散化 + 包围盒归一位移 + 虚线引导
// exploded.hpp —— 爆炸视图：质心方向投影到主导轴离散化 + 包围盒归一位移 + 虚线引导
#ifndef TERMCHART_CHART_SPATIAL3D_EXPLODED_HPP
#define TERMCHART_CHART_SPATIAL3D_EXPLODED_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Part3 {
    std::vector<Vec3> vertices{};
};

struct ExplodedOpts : ViewOptions {
    double strength = 1.0;
    bool guides = true;
};

class Exploded {
public:
    ChartOutput operator()(std::span<const Part3> parts, const ExplodedOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (parts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> all;
        std::vector<Vec3> centers;
        std::vector<Vec3> sizes;
        for (const Part3& p : parts) {
            if (p.vertices.empty()) continue;
            Vec3 lo{1e100, 1e100, 1e100}, hi{-1e100, -1e100, -1e100};
            Vec3 sum{};
            for (const Vec3& v : p.vertices) {
                all.push_back(v);
                sum = sum + v;
                lo.x = std::min(lo.x, v.x); lo.y = std::min(lo.y, v.y); lo.z = std::min(lo.z, v.z);
                hi.x = std::max(hi.x, v.x); hi.y = std::max(hi.y, v.y); hi.z = std::max(hi.z, v.z);
            }
            centers.push_back(sum / static_cast<double>(p.vertices.size()));
            sizes.push_back(hi - lo);
        }
        if (centers.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        Vec3 global{};
        for (const Vec3& c : centers) global = global + c;
        global = global / static_cast<double>(centers.size());
        const Vec3 extent = view.hi - view.lo;
        for (std::size_t p = 0; p < centers.size(); ++p) {
            const Vec3 delta = centers[p] - global;
            std::size_t axis = 0;
            if (std::fabs(delta.y) > std::fabs(delta[axis])) axis = 1;
            if (std::fabs(delta.z) > std::fabs(delta[axis])) axis = 2;
            const double sign = delta[axis] >= 0.0 ? 1.0 : -1.0;
            Vec3 shift{};
            shift[axis] = sign * o.strength * std::max(0.2, extent[axis]) *
                          std::max(0.1, sizes[p][axis] / std::max(1e-9, extent[axis]));
            for (std::size_t i = 0; i + 1 < parts[p].vertices.size(); i += 2) {
                const Vec3 a = parts[p].vertices[i] + shift;
                const Vec3 b = parts[p].vertices[i + 1] + shift;
                target.line(view.project(a, o), view.project(b, o), shade(view.project(a, o).depth));
                if (o.guides && i % 4 == 0) {
                    const Vec3 ga = parts[p].vertices[i] + shift * 0.1;
                    const Vec3 gb = parts[p].vertices[i] + shift * 0.9;
                    target.line(view.project(ga, o), view.project(gb, o), Color::rgb(110, 115, 130));
                }
            }
        }
        out = target.finish();
        add_note(out, "direction", "dominant-axis");
        return out;
    }
};

inline ChartOutput exploded3d(std::span<const Part3> parts, const ExplodedOpts& o = {},
                              const IProjector* injected = nullptr) {
    return Exploded{}(parts, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
