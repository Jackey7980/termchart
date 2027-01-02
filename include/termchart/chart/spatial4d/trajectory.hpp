// trajectory —— trajectory.hpp —— 4D 轨迹：w 作时间轴，尾迹按时间衰减
// trajectory.hpp —— 4D 轨迹：w 作时间轴，尾迹按时间衰减
#ifndef TERMCHART_CHART_SPATIAL4D_TRAJECTORY_HPP
#define TERMCHART_CHART_SPATIAL4D_TRAJECTORY_HPP

#include <span>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Trajectory4Opts : View4Options {
    double point_size = 0.3;
};

class Trajectory4 {
public:
    ChartOutput operator()(std::span<const Vec4> pts, const Trajectory4Opts& o = {}) const {
        ChartOutput out;
        if (pts.size() < 2) {
            add_note(out, "empty", "1");
            return out;
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 1; i < pts.size(); ++i) {
            const double t = static_cast<double>(i) / static_cast<double>(pts.size() - 1);
            target.line(view.project(pts[i - 1], o), view.project(pts[i], o),
                        spatial3d::shade(1.0 - t));
        }
        emit4_points(target, view, o, pts, o.point_size);
        return target.finish();
    }
};

inline ChartOutput trajectory4d(std::span<const Vec4> pts, const Trajectory4Opts& o = {}) {
    return Trajectory4{}(pts, o);
}

}  // namespace termchart::chart::spatial4d

#endif
