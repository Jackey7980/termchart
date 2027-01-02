// cell_shade —— cell_shade.hpp —— 4D 单元着色：w 距离 + 面法线 → 明度（整数级量化）
// cell_shade.hpp —— 4D 单元着色：w 距离 + 面法线 → 明度（整数级量化）
#ifndef TERMCHART_CHART_SPATIAL4D_CELL_SHADE_HPP
#define TERMCHART_CHART_SPATIAL4D_CELL_SHADE_HPP

#include <algorithm>
#include <cmath>

#include "termchart/chart/spatial3d/legend.hpp"
#include "termchart/math/vec/vec4.hpp"

namespace termchart::chart::spatial4d {

[[nodiscard]] inline Color cell_shade(double w_distance, double normal_light = 1.0,
                                      double wmax = 1.0) noexcept {
    const double depth = util::clamp<double>(w_distance / std::max(1e-9, wmax), 0.0, 1.0);
    const double lit = util::clamp<double>(normal_light, 0.0, 1.0);
    const double t = spatial3d::shade_level((1.0 - depth) * 0.65 + lit * 0.35);
    return spatial3d::shade(t / static_cast<double>(spatial3d::kShadeLevels - 1));
}

}  // namespace termchart::chart::spatial4d

#endif
