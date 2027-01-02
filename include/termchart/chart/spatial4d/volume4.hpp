// volume4 —— volume4.hpp —— 4D 体渲染：沿 w 光线累积（w 当深度方向，屏幕为投影面）
// volume4.hpp —— 4D 体渲染：沿 w 光线累积（w 当深度方向，屏幕为投影面）
#ifndef TERMCHART_CHART_SPATIAL4D_VOLUME4_HPP
#define TERMCHART_CHART_SPATIAL4D_VOLUME4_HPP

#include <algorithm>
#include <cmath>
#include <span>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Volume4Grid {
    std::span<const double> data{};
    std::size_t nx = 0, ny = 0, nz = 0, nw = 0;
};

struct Volume4Opts : View4Options {
    std::size_t w_steps = 64;
    double opacity = 0.12;
    std::size_t max_steps = 512;
};

class Volume4 {
public:
    ChartOutput operator()(const Volume4Grid& grid, const Volume4Opts& o = {}) const {
        ChartOutput out;
        const std::size_t n = grid.nx * grid.ny * grid.nz * grid.nw;
        if (grid.data.size() < n || n == 0) {
            add_note(out, "empty", "1");
            return out;
        }
        std::size_t steps = std::min(o.w_steps, o.max_steps);
        if (steps < o.w_steps) add_note(out, "steps_reduced", std::to_string(steps));
        scene::Scene scene;
        for (std::size_t k = 0; k < grid.nz; ++k) {
            for (std::size_t j = 0; j < grid.ny; ++j) {
                for (std::size_t i = 0; i < grid.nx; ++i) {
                    double T = 1.0;
                    double acc = 0.0;
                    for (std::size_t w = 0; w < steps; ++w) {
                        const std::size_t iw = std::min(grid.nw - 1, w * grid.nw / steps);
                        const double d = util::clamp<double>(
                            grid.data[((iw * grid.nz + k) * grid.ny + j) * grid.nx + i], 0.0, 1.0);
                        const double alpha = 1.0 - std::pow(1.0 - o.opacity * d, 2.0);
                        acc += (1.0 - alpha) * T * d;
                        T *= (1.0 - alpha);
                        if (T < 0.01) break;
                    }
                    if (acc < 1e-3) continue;
                    const Vec4 p{static_cast<double>(i), static_cast<double>(j), static_cast<double>(k),
                                 static_cast<double>(steps) * 0.5 / static_cast<double>(steps)};
                    (void)p;
                    const int level = static_cast<int>(std::llround(acc * 23.0));
                    scene.push(scene::FillOp{spatial3d::shade(static_cast<double>(level) / 23.0)});
                    scene.push(scene::RectOp{Rect{static_cast<double>(i) * (o.cols / static_cast<double>(grid.nx)),
                                                  static_cast<double>(j) * (o.rows / static_cast<double>(grid.ny)),
                                                  o.cols / static_cast<double>(grid.nx),
                                                  o.rows / static_cast<double>(grid.ny)}});
                }
            }
        }
        out.scene = scene;
        add_note(out, "axis", "w");
        add_note(out, "steps", std::to_string(steps));
        return out;
    }
};

inline ChartOutput volume4d(const Volume4Grid& grid, const Volume4Opts& o = {}) {
    return Volume4{}(grid, o);
}

}  // namespace termchart::chart::spatial4d

#endif
