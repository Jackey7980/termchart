// isovolume —— isovolume.hpp —— 4D 等值体：几何来自 math::spatial4d::marching4，本图种只投影着色
// isovolume.hpp —— 4D 等值体：几何来自 math::spatial4d::marching4，本图种只投影着色
#ifndef TERMCHART_CHART_SPATIAL4D_ISOVOLUME_HPP
#define TERMCHART_CHART_SPATIAL4D_ISOVOLUME_HPP

#include <array>
#include <cstdint>
#include <span>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct IsoVolumeOpts : View4Options {
    bool wireframe = true;
};

class Isovolume {
public:
    ChartOutput operator()(std::span<const Vec4> vertices,
                           std::span<const std::array<std::uint32_t, 3>> faces,
                           const IsoVolumeOpts& o = {}) const {
        ChartOutput out;
        if (vertices.empty() || faces.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View4 view = make_view4(vertices, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (const auto& f : faces) {
            if (f[0] >= vertices.size() || f[1] >= vertices.size() || f[2] >= vertices.size()) continue;
            const auto a = view.project(vertices[f[0]], o);
            const auto b = view.project(vertices[f[1]], o);
            const auto c = view.project(vertices[f[2]], o);
            target.triangle(a, b, c, spatial3d::shade((a.depth + b.depth + c.depth) / 3.0),
                            o.wireframe);
        }
        out = target.finish();
        add_note(out, "geometry", "marching4");
        return out;
    }
};

inline ChartOutput isovolume4d(std::span<const Vec4> vertices,
                               std::span<const std::array<std::uint32_t, 3>> faces,
                               const IsoVolumeOpts& o = {}) {
    return Isovolume{}(vertices, faces, o);
}

}  // namespace termchart::chart::spatial4d

#endif
