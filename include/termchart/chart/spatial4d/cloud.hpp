// cloud —— cloud.hpp —— 4D 点云：w → 颜色与尺寸，两阶段投影后送 3D 深度缓冲
// cloud.hpp —— 4D 点云：w → 颜色与尺寸，两阶段投影后送 3D 深度缓冲
#ifndef TERMCHART_CHART_SPATIAL4D_CLOUD_HPP
#define TERMCHART_CHART_SPATIAL4D_CLOUD_HPP

#include <span>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct CloudOpts : View4Options {
    double size = 0.35;
};

class Cloud {
public:
    ChartOutput operator()(std::span<const Vec4> pts, const CloudOpts& o = {}) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (const Vec4& p : pts) {
            const auto pr = view.project(p, o);
            const double w = util::clamp<double>((p[3] - view.wmin) /
                                                 std::max(1e-9, view.wmax - view.wmin), 0.0, 1.0);
            const Color c = spatial3d::shade(w);
            target.point(pr, c, o.size);
        }
        return target.finish();
    }
};

inline ChartOutput cloud4d(std::span<const Vec4> pts, const CloudOpts& o = {}) {
    return Cloud{}(pts, o);
}

}  // namespace termchart::chart::spatial4d

#endif
