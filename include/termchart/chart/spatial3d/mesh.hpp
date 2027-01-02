// mesh —— mesh.hpp —— 三角网格绘制：几何来自调用方，只做着色、排序、投影与深度
// mesh.hpp —— 三角网格绘制：几何来自调用方，只做着色、排序、投影与深度
#ifndef TERMCHART_CHART_SPATIAL3D_MESH_HPP
#define TERMCHART_CHART_SPATIAL3D_MESH_HPP

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/billboard.hpp"
#include "termchart/chart/spatial3d/depth_sort.hpp"
#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct MeshOpts : ViewOptions {
    bool wireframe = false;
    bool cull_back = false;
    std::size_t max_faces = 100000;
};

class Mesh {
public:
    ChartOutput operator()(std::span<const Vec3> pts,
                           std::span<const std::array<std::uint32_t, 3>> faces,
                           const MeshOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (pts.empty() || faces.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        if (faces.size() > o.max_faces) {
            add_note(out, "decimated", std::to_string(faces.size() - o.max_faces));
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        const std::size_t n = std::min(faces.size(), o.max_faces);
        for (std::size_t i = 0; i < n; ++i) {
            const auto& f = faces[i];
            if (f[0] >= pts.size() || f[1] >= pts.size() || f[2] >= pts.size()) continue;
            const Vec3 a = pts[f[0]], b = pts[f[1]], c = pts[f[2]];
            if (o.cull_back && back_facing(a, b, c, view.center + Vec3{0.0, 0.0, view.radius * 4.0})) {
                continue;
            }
            const auto pa = view.project(a, o), pb = view.project(b, o), pc = view.project(c, o);
            target.triangle(pa, pb, pc, shade((pa.depth + pb.depth + pc.depth) / 3.0), o.wireframe);
        }
        return target.finish();
    }
};

inline ChartOutput mesh3d(std::span<const Vec3> pts,
                          std::span<const std::array<std::uint32_t, 3>> faces,
                          const MeshOpts& o = {}, const IProjector* injected = nullptr) {
    return Mesh{}(pts, faces, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
