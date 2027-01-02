// bubble4 —— bubble4.hpp —— 4D 气泡：xyz 定位，尺寸与颜色各编一列
// bubble4.hpp —— 4D 气泡：xyz 定位，尺寸与颜色各编一列
#ifndef TERMCHART_CHART_SPATIAL4D_BUBBLE4_HPP
#define TERMCHART_CHART_SPATIAL4D_BUBBLE4_HPP

#include <span>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Bubble4 {
    Vec4 at{};
    double size = 1.0;
    double color_value = 0.0;
};

struct Bubble4Opts : View4Options {
    double scale = 0.2;
};

class Bubble4View {
public:
    ChartOutput operator()(std::span<const Bubble4> bubbles, const Bubble4Opts& o = {}) const {
        ChartOutput out;
        if (bubbles.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec4> pts;
        pts.reserve(bubbles.size());
        for (const auto& b : bubbles) pts.push_back(b.at);
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (const auto& b : bubbles) {
            target.point(view.project(b.at, o), spatial3d::shade(b.color_value),
                         std::max(0.2, o.scale * b.size));
        }
        return target.finish();
    }
};

inline ChartOutput bubble4d(std::span<const Bubble4> bubbles, const Bubble4Opts& o = {}) {
    return Bubble4View{}(bubbles, o);
}

}  // namespace termchart::chart::spatial4d

#endif
