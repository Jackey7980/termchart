// quiver —— quiver.hpp —— 4D 矢量场：w 分量参与长度修正，投影后画箭头
// quiver.hpp —— 4D 矢量场：w 分量参与长度修正，投影后画箭头
#ifndef TERMCHART_CHART_SPATIAL4D_QUIVER_HPP
#define TERMCHART_CHART_SPATIAL4D_QUIVER_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Vector4 {
    Vec4 at{};
    Vec4 dir{};
};

struct Quiver4Opts : View4Options {
    double scale = 0.3;
};

class Quiver4 {
public:
    ChartOutput operator()(std::span<const Vector4> field, const Quiver4Opts& o = {}) const {
        ChartOutput out;
        if (field.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec4> pts;
        for (const auto& v : field) {
            pts.push_back(v.at);
            pts.push_back(v.at + v.dir * o.scale);
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (const auto& v : field) {
            const double len = std::sqrt(v.dir.dot(v.dir));
            if (!(len > 1e-9)) continue;
            const auto a = view.project(v.at, o);
            const auto b = view.project(v.at + v.dir * o.scale, o);
            target.line(a, b, cell_shade(v.at[3], 0.6, 2.0));
            target.point(b, cell_shade(v.at[3], 0.8, 2.0), 0.2);
        }
        out = target.finish();
        add_note(out, "w_component", "length-corrected");
        return out;
    }
};

inline ChartOutput quiver4d(std::span<const Vector4> field, const Quiver4Opts& o = {}) {
    return Quiver4{}(field, o);
}

}  // namespace termchart::chart::spatial4d

#endif
