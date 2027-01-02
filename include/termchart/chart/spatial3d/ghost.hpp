// ghost —— ghost.hpp —— 幽灵参照：半透明背景轮廓/对照层（depth_write=false）
// ghost.hpp —— 幽灵参照：半透明背景轮廓/对照层（depth_write=false）
#ifndef TERMCHART_CHART_SPATIAL3D_GHOST_HPP
#define TERMCHART_CHART_SPATIAL3D_GHOST_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct GhostOpts : ViewOptions {
    bool depth_write = false;
};

class Ghost {
public:
    ChartOutput operator()(std::span<const Vec3> foreground, std::span<const Vec3> reference,
                           const GhostOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (reference.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> all(foreground.begin(), foreground.end());
        all.insert(all.end(), reference.begin(), reference.end());
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        target.add_layer(LayerOptions{true, o.depth_write, 1.0, 0});
        emit_lines(target, view, o, reference, true, Color::rgb(80, 88, 104));
        target.add_layer(LayerOptions{true, true, 1.0, 0});
        emit_lines(target, view, o, foreground, true, Color::rgb(210, 225, 240));
        out = target.finish();
        add_note(out, "reference", "depth_write=" + std::string(o.depth_write ? "1" : "0"));
        return out;
    }
};

inline ChartOutput ghost3d(std::span<const Vec3> foreground, std::span<const Vec3> reference,
                           const GhostOpts& o = {}, const IProjector* injected = nullptr) {
    return Ghost{}(foreground, reference, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
