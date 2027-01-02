// glyph —— glyph.hpp —— 张量字形：按特征值定形的超二次椭球线框
// glyph.hpp —— 张量字形：按特征值定形的超二次椭球线框
#ifndef TERMCHART_CHART_SPATIAL3D_GLYPH_HPP
#define TERMCHART_CHART_SPATIAL3D_GLYPH_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct TensorGlyph {
    Vec3 at{};
    Vec3 axis_u{Vec3{1.0, 0.0, 0.0}};
    Vec3 axis_v{Vec3{0.0, 1.0, 0.0}};
    Vec3 scale{1.0, 0.6, 0.3};
};

struct GlyphOpts : ViewOptions {
    std::size_t rings = 8;
    std::size_t segments = 10;
};

class Glyph {
public:
    ChartOutput operator()(std::span<const TensorGlyph> glyphs, const GlyphOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (glyphs.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        std::vector<Vec3> pts;
        for (const TensorGlyph& g : glyphs) pts.push_back(g.at);
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        const std::size_t rings = std::max<std::size_t>(3, std::min<std::size_t>(16, o.rings));
        const std::size_t segs = std::max<std::size_t>(4, std::min<std::size_t>(24, o.segments));
        for (const TensorGlyph& g : glyphs) {
            const Vec3 u = g.axis_u.length() > 1e-9 ? g.axis_u / g.axis_u.length() : Vec3{1.0, 0.0, 0.0};
            Vec3 v = g.axis_v - u * g.axis_v.dot(u);
            v = v.length() > 1e-9 ? v / v.length() : Vec3{0.0, 1.0, 0.0};
            const Vec3 w = math::vec::cross(u, v);
            for (std::size_t ring = 0; ring < rings; ++ring) {
                const double phi = 3.141592653589793 * static_cast<double>(ring + 1) /
                                   static_cast<double>(rings + 1);
                std::vector<Vec3> loop;
                for (std::size_t s = 0; s <= segs; ++s) {
                    const double th = 6.283185307179586 * static_cast<double>(s) / static_cast<double>(segs);
                    loop.push_back(g.at + u * (std::cos(th) * std::sin(phi) * g.scale.x) +
                                   v * (std::sin(th) * std::sin(phi) * g.scale.y) +
                                   w * (std::cos(phi) * g.scale.z));
                }
                emit_lines(target, view, o, loop, false, shade(view.project(g.at, o).depth));
            }
        }
        return target.finish();
    }
};

inline ChartOutput glyph3d(std::span<const TensorGlyph> glyphs, const GlyphOpts& o = {},
                           const IProjector* injected = nullptr) {
    return Glyph{}(glyphs, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
