// terrain.hpp —— 地形：高度场 → 网格 → 法向光照 × 分层设色 → 最后画等高线
//
// 四层顺序不可换（结构文档 3.9）：分层色 × 光照、等高线最后且带深度偏移、
// 底面投影不写深度。这里把光照后的颜色写进分层色标，等高线走 depth_bias。
#ifndef TERMCHART_CHART_SPATIAL3D_TERRAIN_HPP
#define TERMCHART_CHART_SPATIAL3D_TERRAIN_HPP

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

#include "termchart/chart/spatial3d/legend.hpp"
#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct TerrainOpts : ViewOptions {
    std::size_t nx = 24;
    std::size_t ny = 24;
    bool contours = true;
    int contour_levels = 4;
    bool base_shadow = false;
};

class Terrain {
public:
    ChartOutput operator()(const std::function<double(double, double)>& h, double x0, double x1,
                           double y0, double y1, const TerrainOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t nx = std::max<std::size_t>(2, o.nx);
        const std::size_t ny = std::max<std::size_t>(2, o.ny);
        std::vector<Vec3> pts((nx + 1) * (ny + 1));
        double zmin = 1e100;
        double zmax = -1e100;
        for (std::size_t j = 0; j <= ny; ++j) {
            const double y = y0 + (y1 - y0) * static_cast<double>(j) / static_cast<double>(ny);
            for (std::size_t i = 0; i <= nx; ++i) {
                const double x = x0 + (x1 - x0) * static_cast<double>(i) / static_cast<double>(nx);
                const double z = h(x, y);
                pts[j * (nx + 1) + i] = Vec3{x, y, z};
                zmin = std::min(zmin, z);
                zmax = std::max(zmax, z);
            }
        }
        if (!(zmax > zmin)) zmax = zmin + 1.0;
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        bool shadow_layer = false;
        const auto vertex = [&](std::size_t i, std::size_t j) -> Vec3 {
            return pts[j * (nx + 1) + i];
        };
        // 分层设色 × 光照（相乘，不相加）。
        for (std::size_t j = 0; j + 1 < ny; ++j) {
            for (std::size_t i = 0; i + 1 < nx; ++i) {
                const Vec3 a = vertex(i, j), b = vertex(i + 1, j), c = vertex(i, j + 1);
                const Vec3 n = math::vec::cross(b - a, c - a);
                const double light = 0.35 + 0.65 * std::max(0.0, n.normalized().dot(
                                                                  Vec3{0.4, 0.4, 0.82}));
                const double ht = (a.z - zmin) / (zmax - zmin);
                const Color band = colormap(ht);
                const Rgb rgb = band.rgb();
                const Color lit = Color::rgb(static_cast<std::uint8_t>(rgb.r * light),
                                             static_cast<std::uint8_t>(rgb.g * light),
                                             static_cast<std::uint8_t>(rgb.b * light));
                const auto pa = view.project(a, o), pb = view.project(b, o), pc = view.project(c, o);
                target.triangle(pa, pb, pc, lit);
            }
        }
        // 等高线最后画，带深度偏移，避免与面共面闪烁。
        if (o.contours) {
            for (int level = 1; level <= std::max(0, o.contour_levels); ++level) {
                const double z = zmin + (zmax - zmin) * static_cast<double>(level) /
                                            static_cast<double>(o.contour_levels + 1);
                for (std::size_t j = 0; j + 1 < ny; ++j) {
                    for (std::size_t i = 0; i + 1 < nx; ++i) {
                        const Vec3 a = vertex(i, j), b = vertex(i + 1, j), c = vertex(i, j + 1);
                        if (!((a.z - z) * (b.z - z) <= 0.0 || (a.z - z) * (c.z - z) <= 0.0)) continue;
                        const auto pa = view.project(a, o), pb = view.project(b, o);
                        target.line(pa, pb, Color::rgb(235, 235, 245), 1.0, 1.0 / 65535.0);
                    }
                }
            }
        }
        if (o.base_shadow) {
            for (std::size_t i = 0; i + 1 < nx; ++i) {
                target.line(view.project(Vec3{x0 + (x1 - x0) * static_cast<double>(i) / static_cast<double>(nx), y0, zmin}, o),
                            view.project(Vec3{x0 + (x1 - x0) * static_cast<double>(i + 1) / static_cast<double>(nx), y0, zmin}, o),
                            Color::rgb(60, 64, 72));
            }
            shadow_layer = true;
        }
        out = target.finish();
        if (shadow_layer) add_note(out, "base_shadow", "depth_write=false");
        return out;
    }
};

inline ChartOutput terrain3d(const std::function<double(double, double)>& h, double x0, double x1,
                             double y0, double y1, const TerrainOpts& o = {},
                             const IProjector* injected = nullptr) {
    return Terrain{}(h, x0, x1, y0, y1, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
