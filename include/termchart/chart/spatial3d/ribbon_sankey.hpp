// ribbon_sankey —— ribbon_sankey.hpp —— 三维桑基带：带宽 = 流量，带体带扭曲与明暗
// ribbon_sankey.hpp —— 三维桑基带：带宽 = 流量，带体带扭曲与明暗
#ifndef TERMCHART_CHART_SPATIAL3D_RIBBON_SANKEY_HPP
#define TERMCHART_CHART_SPATIAL3D_RIBBON_SANKEY_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct SankeyLink {
    Vec3 from{};
    Vec3 to{};
    double value = 0.0;
};

struct RibbonSankeyOpts : ViewOptions {
    double max_width = 1.2;
    std::size_t segments = 8;
    std::size_t max_links = 500;
    double min_share = 0.005;
};

class RibbonSankey {
public:
    ChartOutput operator()(std::span<const SankeyLink> links, const RibbonSankeyOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (links.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> pts;
        double total = 0.0;
        std::vector<std::size_t> kept;
        for (std::size_t i = 0; i < links.size(); ++i) {
            total += std::max(0.0, links[i].value);
            pts.push_back(links[i].from);
            pts.push_back(links[i].to);
        }
        if (!(total > 0.0)) {
            add_note(out, "rejected", "non-positive flow");
            return out;
        }
        for (std::size_t i = 0; i < links.size(); ++i) {
            const double share = std::max(0.0, links[i].value) / total;
            if (share >= o.min_share && kept.size() < o.max_links) kept.push_back(i);
        }
        if (kept.size() < links.size()) {
            add_note(out, "decimated", std::to_string(links.size() - kept.size()));
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        const std::size_t seg = std::max<std::size_t>(2, o.segments);
        for (std::size_t idx : kept) {
            const SankeyLink& l = links[idx];
            const double width = o.max_width * std::max(0.0, l.value) / total * static_cast<double>(links.size());
            std::vector<Vec3> upper, lower;
            for (std::size_t s = 0; s <= seg; ++s) {
                const double t = static_cast<double>(s) / static_cast<double>(seg);
                const Vec3 base = l.from + (l.to - l.from) * t;
                const double twist = std::sin(t * 3.141592653589793) * width * 0.25;
                upper.push_back(base + Vec3{0.0, 0.0, width * 0.5});
                lower.push_back(base + Vec3{twist, 0.0, -width * 0.5});
            }
            const Color c = shade(view.project(l.from, o).depth);
            for (std::size_t s = 1; s <= seg; ++s) {
                target.triangle(view.project(upper[s - 1], o), view.project(upper[s], o),
                                view.project(lower[s], o), c);
                target.triangle(view.project(upper[s - 1], o), view.project(lower[s], o),
                                view.project(lower[s - 1], o), c);
            }
        }
        out = target.finish();
        add_note(out, "links", std::to_string(kept.size()));
        return out;
    }
};

inline ChartOutput ribbon_sankey3d(std::span<const SankeyLink> links,
                                   const RibbonSankeyOpts& o = {},
                                   const IProjector* injected = nullptr) {
    return RibbonSankey{}(links, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
