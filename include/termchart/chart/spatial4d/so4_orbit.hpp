// so4_orbit —— so4_orbit.hpp —— SO(4) 轨道族：同一形体沿双旋转的 N 个位姿同时呈现
// so4_orbit.hpp —— SO(4) 轨道族：同一形体沿双旋转的 N 个位姿同时呈现
#ifndef TERMCHART_CHART_SPATIAL4D_SO4_ORBIT_HPP
#define TERMCHART_CHART_SPATIAL4D_SO4_ORBIT_HPP

#include <algorithm>
#include <span>
#include <vector>

#include "termchart/chart/spatial4d/polytope_view.hpp"
#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct So4OrbitOpts : View4Options {
    std::size_t poses = 8;
    double extent = 0.6;
};

class So4Orbit {
public:
    ChartOutput operator()(const So4OrbitOpts& o = {}) const {
        ChartOutput out;
        const std::size_t poses = std::max<std::size_t>(1, o.poses);
        std::vector<Vec4> base;
        for (int s = 0; s < 16; ++s) {
            base.push_back(Vec4{(s & 1 ? 1.0 : -1.0) * o.extent,
                                (s & 2 ? 1.0 : -1.0) * o.extent,
                                (s & 4 ? 1.0 : -1.0) * o.extent,
                                (s & 8 ? 1.0 : -1.0) * o.extent});
        }
        const auto edges = complete_edges(base.size());
        std::vector<Vec4> all;
        for (std::size_t p = 0; p < poses; ++p) {
            const Mat5 rot = rotation_at(wrap_angle(o.theta + 6.283185307179586 *
                                                    static_cast<double>(p) / static_cast<double>(poses)), true);
            for (const Vec4& v : base) all.push_back(rot.transform(v));
        }
        const View4 view = make_view4(all, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t p = 0; p < poses; ++p) {
            std::vector<Vec4> pose(base.size());
            for (std::size_t i = 0; i < base.size(); ++i) {
                pose[i] = all[p * base.size() + i];
            }
            for (const auto& e : edges) {
                target.line(view.project(pose[e.first], o), view.project(pose[e.second], o),
                            cell_shade(pose[e.first][3], 0.6, 2.0 * o.extent));
            }
        }
        out = target.finish();
        add_note(out, "poses", std::to_string(poses));
        return out;
    }
};

inline ChartOutput so4_orbit4d(const So4OrbitOpts& o = {}) { return So4Orbit{}(o); }

}  // namespace termchart::chart::spatial4d

#endif
