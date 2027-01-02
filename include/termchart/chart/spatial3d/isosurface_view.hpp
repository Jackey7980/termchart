// isosurface_view —— isosurface_view.hpp —— 等值面呈现：几何来自 math::marching_*，本图种只着色/排序/投影
// isosurface_view.hpp —— 等值面呈现：几何来自 math::marching_*，本图种只着色/排序/投影
#ifndef TERMCHART_CHART_SPATIAL3D_ISOSURFACE_VIEW_HPP
#define TERMCHART_CHART_SPATIAL3D_ISOSURFACE_VIEW_HPP

#include <array>
#include <cstdint>
#include <span>

#include "termchart/chart/spatial3d/mesh.hpp"

namespace termchart::chart::spatial3d {

struct IsoSurfaceOpts : ViewOptions {
    bool wireframe = true;
};

class IsosurfaceView {
public:
    ChartOutput operator()(std::span<const Vec3> vertices,
                           std::span<const std::array<std::uint32_t, 3>> faces,
                           const IsoSurfaceOpts& o = {}, const IProjector* injected = nullptr) const {
        MeshOpts mo;
        mo.cols = o.cols; mo.rows = o.rows;
        mo.azimuth_deg = o.azimuth_deg; mo.elevation_deg = o.elevation_deg; mo.fovy_deg = o.fovy_deg;
        mo.wireframe = o.wireframe;
        ChartOutput out = Mesh{}(vertices, faces, mo, injected);
        add_note(out, "geometry", "external");  // 明确不算法
        return out;
    }
};

inline ChartOutput isosurface3d(std::span<const Vec3> vertices,
                                std::span<const std::array<std::uint32_t, 3>> faces,
                                const IsoSurfaceOpts& o = {}, const IProjector* injected = nullptr) {
    return IsosurfaceView{}(vertices, faces, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
