// ghost_trail —— ghost_trail.hpp —— 残影/多重曝光：历史 N 帧按衰减叠加（帧数 ≤ 8）
// ghost_trail.hpp —— 残影/多重曝光：历史 N 帧按衰减叠加（帧数 ≤ 8）
#ifndef TERMCHART_CHART_SPATIAL3D_GHOST_TRAIL_HPP
#define TERMCHART_CHART_SPATIAL3D_GHOST_TRAIL_HPP

#include <algorithm>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct GhostTrailOpts : ViewOptions {
    std::size_t max_frames = 8;
};

class GhostTrail {
public:
    ChartOutput operator()(std::span<const std::vector<Vec3>> frames, const GhostTrailOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (frames.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const std::size_t first = frames.size() > o.max_frames ? frames.size() - o.max_frames : 0;
        if (first > 0) add_note(out, "decimated", std::to_string(first));
        std::vector<Vec3> all;
        for (std::size_t f = first; f < frames.size(); ++f) {
            all.insert(all.end(), frames[f].begin(), frames[f].end());
        }
        const View3 view = make_view(all, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (std::size_t f = first; f < frames.size(); ++f) {
            const double recency = static_cast<double>(f - first + 1) /
                                   static_cast<double>(frames.size() - first);
            const Color c = Color::rgb(static_cast<std::uint8_t>(60 + 150 * recency),
                                       static_cast<std::uint8_t>(70 + 140 * recency),
                                       static_cast<std::uint8_t>(90 + 140 * recency));
            emit_lines(target, view, o, frames[f], true, c);
        }
        out = target.finish();
        add_note(out, "frames", std::to_string(frames.size() - first));
        return out;
    }
};

inline ChartOutput ghost_trail3d(std::span<const std::vector<Vec3>> frames,
                                 const GhostTrailOpts& o = {}, const IProjector* injected = nullptr) {
    return GhostTrail{}(frames, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
