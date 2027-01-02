// quiver —— quiver.hpp —— 矢量场箭头：长度/颜色双编码，箭头几何按索引升序固定
// quiver.hpp —— 矢量场箭头：长度/颜色双编码，箭头几何按索引升序固定
#ifndef TERMCHART_CHART_SPATIAL3D_QUIVER_HPP
#define TERMCHART_CHART_SPATIAL3D_QUIVER_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Vector3 {
    Vec3 at{};
    Vec3 dir{};
};

struct QuiverOpts : ViewOptions {
    double scale = 0.6;
    double head = 0.2;
};

class Quiver {
public:
    ChartOutput operator()(std::span<const Vector3> field, const QuiverOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (field.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> pts;
        pts.reserve(field.size() * 2);
        for (const Vector3& v : field) {
            pts.push_back(v.at);
            pts.push_back(v.at + v.dir * o.scale);
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (const Vector3& v : field) {
            const double len = v.dir.length();
            if (!(len > 1e-9)) continue;
            const Vec3 unit = v.dir / len;
            const Vec3 tip = v.at + v.dir * o.scale;
            const Vec3 helper = std::fabs(unit.y) < 0.9 ? Vec3{0.0, 1.0, 0.0} : Vec3{1.0, 0.0, 0.0};
            const Vec3 side = math::vec::cross(unit, helper) / std::max(1e-12, math::vec::cross(unit, helper).length());
            const Color c = shade(util::clamp<double>(len / 10.0, 0.0, 1.0));
            const auto pa = view.project(v.at, o), pb = view.project(tip, o);
            target.line(pa, pb, c);
            target.line(pb, view.project(tip - unit * o.head + side * o.head * 0.5, o), c);
            target.line(pb, view.project(tip - unit * o.head - side * o.head * 0.5, o), c);
        }
        return target.finish();
    }
};

inline ChartOutput quiver3d(std::span<const Vector3> field, const QuiverOpts& o = {},
                            const IProjector* injected = nullptr) {
    return Quiver{}(field, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
