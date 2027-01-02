// schlegel —— schlegel.hpp —— 施莱格尔图：把一个胞腔投到 3D 内部，其余胞腔环绕
// schlegel.hpp —— 施莱格尔图：把一个胞腔投到 3D 内部，其余胞腔环绕
#ifndef TERMCHART_CHART_SPATIAL4D_SCHLEGEL_HPP
#define TERMCHART_CHART_SPATIAL4D_SCHLEGEL_HPP

#include <cmath>
#include <vector>

#include "termchart/chart/spatial4d/polytope_view.hpp"

namespace termchart::chart::spatial4d {

struct SchlegelOpts : View4Options {
    double inner_scale = 0.45;
    PolytopeKind kind = PolytopeKind::Cell8;
};

class Schlegel {
public:
    ChartOutput operator()(const SchlegelOpts& o = {}) const {
        ChartOutput out;
        std::vector<Vec4> v = polytope_vertices(o.kind, 1.0);
        if (v.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec4> inner;
        inner.reserve(v.size());
        for (const Vec4& p : v) {
            const double n = std::max(1e-9, std::sqrt(p.dot(p)));
            Vec4 q = p * (o.inner_scale / n);
            q[3] = p[3] * o.inner_scale;
            inner.push_back(q);
        }
        v.insert(v.end(), inner.begin(), inner.end());
        const View4 view = make_view4(v, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        const auto edges = complete_edges(inner.size());
        for (const auto& e : edges) {
            target.line(view.project(inner[e.first], o), view.project(inner[e.second], o),
                        Color::rgb(170, 190, 225));
            target.line(view.project(v[e.first], o), view.project(inner[e.first], o),
                        Color::rgb(120, 135, 165));
        }
        out = target.finish();
        add_note(out, "projection", "schlegel");
        return out;
    }
};

inline ChartOutput schlegel4d(const SchlegelOpts& o = {}) { return Schlegel{}(o); }

}  // namespace termchart::chart::spatial4d

#endif
