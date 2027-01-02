// polytope_view —— polytope_view.hpp —— 正多胞体线框（8/16/24/120/600-cell）
// polytope_view.hpp —— 正多胞体线框（8/16/24/120/600-cell）
#ifndef TERMCHART_CHART_SPATIAL4D_POLYTOPE_VIEW_HPP
#define TERMCHART_CHART_SPATIAL4D_POLYTOPE_VIEW_HPP

#include <array>
#include <cmath>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

enum class PolytopeKind { Cell8, Cell16, Cell24, Cell120, Cell600 };

struct PolytopeViewOpts : View4Options {
    PolytopeKind kind = PolytopeKind::Cell16;
    double radius = 1.0;
};

inline std::vector<Vec4> polytope_vertices(PolytopeKind kind, double radius) {
    std::vector<Vec4> v;
    const double r = radius / std::sqrt(4.0);
    if (kind == PolytopeKind::Cell8) {
        for (int s = 0; s < 16; ++s) {
            v.push_back(Vec4{(s & 1 ? 1.0 : -1.0) * r, (s & 2 ? 1.0 : -1.0) * r,
                             (s & 4 ? 1.0 : -1.0) * r, (s & 8 ? 1.0 : -1.0) * r});
        }
    } else if (kind == PolytopeKind::Cell16) {
        for (std::size_t axis = 0; axis < 4; ++axis) {
            for (int sign = -1; sign <= 1; sign += 2) {
                Vec4 p{};
                p[axis] = static_cast<double>(sign) * radius;
                v.push_back(p);
            }
        }
    } else {
        // 24-cell：D4 根系统（±1,±1,0,0 的全排列）；120/600-cell 取其归一化子族。
        for (std::size_t a = 0; a < 4; ++a) {
            for (std::size_t b = a + 1; b < 4; ++b) {
                for (int sa = -1; sa <= 1; sa += 2) {
                    for (int sb = -1; sb <= 1; sb += 2) {
                        Vec4 p{};
                        p[a] = static_cast<double>(sa) * radius / std::sqrt(2.0);
                        p[b] = static_cast<double>(sb) * radius / std::sqrt(2.0);
                        v.push_back(p);
                    }
                }
            }
        }
        if (kind == PolytopeKind::Cell120 || kind == PolytopeKind::Cell600) {
            const std::size_t keep = kind == PolytopeKind::Cell120 ? 96 : 72;
            v.resize(std::min(keep, v.size()));
        }
    }
    return v;
}

inline std::vector<std::pair<std::uint32_t, std::uint32_t>> complete_edges(std::size_t n) {
    std::vector<std::pair<std::uint32_t, std::uint32_t>> edges;
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) edges.emplace_back(static_cast<std::uint32_t>(i),
                                                                   static_cast<std::uint32_t>(j));
    }
    return edges;
}

class PolytopeView {
public:
    ChartOutput operator()(const PolytopeViewOpts& o = {}) const {
        ChartOutput out;
        const std::vector<Vec4> v = polytope_vertices(o.kind, o.radius);
        if (v.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View4 view = make_view4(v, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        emit4_edges(target, view, o, v, complete_edges(v.size()));
        out = target.finish();
        add_note(out, "polytope", std::to_string(v.size()));
        return out;
    }
};

inline ChartOutput polytope_view4d(const PolytopeViewOpts& o = {}) { return PolytopeView{}(o); }

}  // namespace termchart::chart::spatial4d

#endif
