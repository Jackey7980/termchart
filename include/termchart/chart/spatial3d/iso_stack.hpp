// iso_stack —— iso_stack.hpp —— 嵌套等值面堆叠：阈值层序 = 数据序 = 绘制序
// iso_stack.hpp —— 嵌套等值面堆叠：阈值层序 = 数据序 = 绘制序
#ifndef TERMCHART_CHART_SPATIAL3D_ISO_STACK_HPP
#define TERMCHART_CHART_SPATIAL3D_ISO_STACK_HPP

#include <algorithm>
#include <functional>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/contour.hpp"

namespace termchart::chart::spatial3d {

struct IsoStackOpts : ViewOptions {
    std::size_t nx = 18;
    std::size_t ny = 18;
    std::size_t layers = 4;
    double z_gap = 0.9;
};

class IsoStack {
public:
    ChartOutput operator()(const std::function<double(double, double)>& f, double x0, double x1,
                           double y0, double y1, std::span<const double> thresholds,
                           const IsoStackOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (thresholds.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const std::size_t layers = std::min<std::size_t>(thresholds.size(), o.layers);
        if (layers < thresholds.size()) {
            add_note(out, "decimated", std::to_string(thresholds.size() - layers));
        }
        for (std::size_t l = 0; l < layers; ++l) {
            ContourOpts co;
            co.cols = o.cols; co.rows = o.rows;
            co.azimuth_deg = o.azimuth_deg; co.elevation_deg = o.elevation_deg; co.fovy_deg = o.fovy_deg;
            co.nx = o.nx; co.ny = o.ny;
            co.levels = 1;
            co.z_level = static_cast<double>(l) * o.z_gap;
            ChartOutput layer = Contour{}(f, x0, x1, y0, y1, co, injected);
            // 层序固定：先出现的阈值先绘制。
            if (out.scene.size() > 0 && !layer.scene.empty()) {
                out.scene.push(scene::GroupOp{static_cast<std::uint32_t>(l + 1), true});
            }
            for (const auto& cmd : layer.scene.commands()) out.scene.push(cmd);
            out.scene.push(scene::GroupOp{static_cast<std::uint32_t>(l + 1), false});
        }
        add_note(out, "layer_order", "data");
        return out;
    }
};

inline ChartOutput iso_stack3d(const std::function<double(double, double)>& f, double x0, double x1,
                               double y0, double y1, std::span<const double> thresholds,
                               const IsoStackOpts& o = {}, const IProjector* injected = nullptr) {
    return IsoStack{}(f, x0, x1, y0, y1, thresholds, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
