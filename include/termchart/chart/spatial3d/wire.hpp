// wire —— wire.hpp —— 线框曲面 / 网格线：按 rows×cols 线性布局，或按显式边表绘制
// wire.hpp —— 线框曲面 / 网格线：按 rows×cols 线性布局，或按显式边表绘制
#ifndef TERMCHART_CHART_SPATIAL3D_WIRE_HPP
#define TERMCHART_CHART_SPATIAL3D_WIRE_HPP

#include <array>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct WireOpts : ViewOptions {
    std::size_t grid_rows = 0;  // 0 = 显式边表；>0 = 规则网格
    std::size_t grid_cols = 0;
    Color color = Color::rgb(200, 210, 225);
};

class Wire {
public:
    ChartOutput operator()(std::span<const Vec3> pts,
                           std::span<const std::pair<std::uint32_t, std::uint32_t>> edges,
                           const WireOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        if (o.grid_rows > 0 && o.grid_cols > 0) {
            for (std::size_t r = 0; r < o.grid_rows; ++r) {
                for (std::size_t c = 0; c < o.grid_cols; ++c) {
                    const std::size_t i = r * o.grid_cols + c;
                    if (i >= pts.size()) break;
                    if (c + 1 < o.grid_cols && i + 1 < pts.size()) {
                        target.line(view.project(pts[i], o), view.project(pts[i + 1], o), o.color);
                    }
                    if (r + 1 < o.grid_rows && i + o.grid_cols < pts.size()) {
                        target.line(view.project(pts[i], o), view.project(pts[i + o.grid_cols], o), o.color);
                    }
                }
            }
        } else {
            for (const auto& e : edges) {
                if (e.first >= pts.size() || e.second >= pts.size()) continue;
                target.line(view.project(pts[e.first], o), view.project(pts[e.second], o), o.color);
            }
        }
        return target.finish();
    }
};

inline ChartOutput wire3d(std::span<const Vec3> pts,
                          std::span<const std::pair<std::uint32_t, std::uint32_t>> edges,
                          const WireOpts& o = {}, const IProjector* injected = nullptr) {
    return Wire{}(pts, edges, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
