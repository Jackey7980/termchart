// legend —— legend.hpp —— 维值色标与图例：颜色按整数级量化，保证逐字节确定性
// legend.hpp —— 维值色标与图例：颜色按整数级量化，保证逐字节确定性
#ifndef TERMCHART_CHART_SPATIAL3D_LEGEND_HPP
#define TERMCHART_CHART_SPATIAL3D_LEGEND_HPP

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

inline constexpr int kShadeLevels = 24;

// 归一化标量 → 整数级色标（0..1）；与 shade(depth) 共用量化级别。
[[nodiscard]] inline int shade_level(double t) noexcept {
    const double k = util::clamp<double>(t, 0.0, 1.0);
    return static_cast<int>(std::llround(k * static_cast<double>(kShadeLevels - 1)));
}

[[nodiscard]] inline Color colormap(double t) noexcept {
    return shade(static_cast<double>(shade_level(t)) / static_cast<double>(kShadeLevels - 1));
}

struct LegendOptions {
    double x = 1.0;
    double y = 1.0;
    double width = 12.0;
    int steps = kShadeLevels;
    bool labels = true;
};

inline void draw_legend(RasterTarget& target, double vmin, double vmax,
                        const LegendOptions& o = {}) {
    const int steps = std::max(2, o.steps);
    const double cell_w = o.width / static_cast<double>(steps);
    for (int i = 0; i < steps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(steps - 1);
        target.overlay_rect(o.x + static_cast<double>(i) * cell_w, o.y, cell_w, 1.0, colormap(t));
    }
    if (o.labels) {
        target.overlay_text(o.x, o.y + 1.0, std::to_string(vmin), Color::rgb(200, 200, 200));
        target.overlay_text(o.x + o.width - 4.0, o.y + 1.0, std::to_string(vmax),
                            Color::rgb(200, 200, 200));
    }
}

}  // namespace termchart::chart::spatial3d

#endif
