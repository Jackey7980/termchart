// tube —— tube.hpp —— 沿曲线扫掠圆截面：逐段法向用相邻切线叉乘构建，顶点复用
// tube.hpp —— 沿曲线扫掠圆截面：逐段法向用相邻切线叉乘构建，顶点复用
#ifndef TERMCHART_CHART_SPATIAL3D_TUBE_HPP
#define TERMCHART_CHART_SPATIAL3D_TUBE_HPP

#include <array>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct TubeOpts : ViewOptions {
    double radius = 0.15;
    std::size_t sides = 8;
};

class Tube {
public:
    ChartOutput operator()(std::span<const Vec3> path, const TubeOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (path.size() < 2) {
            add_note(out, "empty", "1");
            return out;
        }
        const View3 view = make_view(path, o, injected);
        RasterTarget target(o.cols, o.rows);
        const std::size_t sides = std::max<std::size_t>(3, o.sides);
        std::vector<std::array<Vec3, 8>> rings(path.size());
        for (std::size_t i = 0; i < path.size(); ++i) {
            const Vec3 prev = path[i == 0 ? 0 : i - 1];
            const Vec3 next = path[i + 1 == path.size() ? path.size() - 1 : i + 1];
            Vec3 tangent = next - prev;
            if (tangent.length() < 1e-9) tangent = Vec3{1.0, 0.0, 0.0};
            tangent = tangent / tangent.length();
            const Vec3 helper = std::fabs(tangent.y) < 0.9 ? Vec3{0.0, 1.0, 0.0}
                                                            : Vec3{1.0, 0.0, 0.0};
            const Vec3 u = math::vec::cross(tangent, helper);
            const Vec3 un = u / std::max(1e-12, u.length());
            const Vec3 v = math::vec::cross(tangent, un);
            for (std::size_t k = 0; k < sides && k < 8; ++k) {
                const double a = 6.283185307179586 * static_cast<double>(k) / static_cast<double>(sides);
                rings[i][k] = path[i] + (un * std::cos(a) + v * std::sin(a)) * o.radius;
            }
        }
        for (std::size_t i = 1; i < path.size(); ++i) {
            for (std::size_t k = 0; k < sides && k < 8; ++k) {
                const std::size_t kn = (k + 1) % sides;
                target.line(view.project(rings[i - 1][k], o), view.project(rings[i][k], o),
                            shade(view.project(rings[i][k], o).depth));
                target.line(view.project(rings[i][k], o), view.project(rings[i][kn], o),
                            Color::rgb(150, 170, 200));
            }
        }
        return target.finish();
    }
};

inline ChartOutput tube3d(std::span<const Vec3> path, const TubeOpts& o = {},
                          const IProjector* injected = nullptr) {
    return Tube{}(path, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
