// annotation —— annotation.hpp —— 3D 标注：引线、气泡、局部放大
// annotation.hpp —— 3D 标注：引线、气泡、局部放大
#ifndef TERMCHART_CHART_SPATIAL3D_ANNOTATION_HPP
#define TERMCHART_CHART_SPATIAL3D_ANNOTATION_HPP

#include <span>
#include <string>
#include <vector>

#include "termchart/chart/spatial3d/billboard.hpp"
#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Annotation3 {
    Vec3 at{};
    std::string text{};
    double dx = 3.0;
    double dy = -2.0;
};

struct AnnotationOpts : ViewOptions {};

class Annotation {
public:
    ChartOutput operator()(std::span<const Vec3> scene, std::span<const Annotation3> notes,
                           const AnnotationOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (scene.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View3 view = make_view(scene, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (const Annotation3& a : notes) {
            const auto p = view.project(a.at, o);
            if (!p.visible || a.text.empty()) continue;
            target.line(p, proj2(p.x + a.dx, p.y + a.dy, p.depth),
                        Color::rgb(230, 230, 200));
            target.overlay_text(p.x + a.dx, p.y + a.dy, a.text, Color::rgb(245, 245, 225));
        }
        out = target.finish();
        add_note(out, "labels", std::to_string(notes.size()));
        return out;
    }
};

inline ChartOutput annotate3d(std::span<const Vec3> scene, std::span<const Annotation3> notes,
                              const AnnotationOpts& o = {}, const IProjector* injected = nullptr) {
    return Annotation{}(scene, notes, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
