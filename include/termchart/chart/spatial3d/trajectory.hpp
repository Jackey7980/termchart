// trajectory —— trajectory.hpp —— 3D 轨迹：位置序列 + 时间渐变 + 尾迹衰减
// trajectory.hpp —— 3D 轨迹：位置序列 + 时间渐变 + 尾迹衰减
#ifndef TERMCHART_CHART_SPATIAL3D_TRAJECTORY_HPP
#define TERMCHART_CHART_SPATIAL3D_TRAJECTORY_HPP

#include <span>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct TrajectoryOpts : ViewOptions {
    bool axes = false;
    double point_size = 0.4;
    std::size_t trail = 8;  // 尾迹长度（点）
};

class Trajectory {
public:
    ChartOutput operator()(std::span<const Vec3> pts, const TrajectoryOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        for (const Vec3& p : pts) {
            if (!valid(p)) {
                add_note(out, "invalid", "1");
                return out;
            }
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 1; i < pts.size(); ++i) {
            const auto a = view.project(pts[i - 1], o);
            const auto b = view.project(pts[i], o);
            const double recency = static_cast<double>(std::min(o.trail, pts.size() - i)) /
                                   static_cast<double>(std::max<std::size_t>(1, o.trail));
            const Color c = Color::rgb(static_cast<std::uint8_t>(90 + 120 * recency),
                                       static_cast<std::uint8_t>(110 + 90 * recency),
                                       static_cast<std::uint8_t>(200 - 80 * recency));
            target.line(a, b, c);
        }
        emit_points(target, view, o, pts, o.point_size);
        return target.finish();
    }
};

inline ChartOutput trajectory3d(std::span<const Vec3> pts, const TrajectoryOpts& o = {},
                                const IProjector* injected = nullptr) {
    return Trajectory{}(pts, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
