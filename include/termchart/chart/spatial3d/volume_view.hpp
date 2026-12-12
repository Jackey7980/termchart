// volume_view.hpp —— 体渲染：emission-absorption 前向累积，三线性采样 + 半格偏移
//
// 顺序钉死：C += (1-α)T·c；T *= (1-α)；T<0.01 提前终止；步数上限写进 notes。
#ifndef TERMCHART_CHART_SPATIAL3D_VOLUME_VIEW_HPP
#define TERMCHART_CHART_SPATIAL3D_VOLUME_VIEW_HPP

#include <algorithm>
#include <cmath>
#include <span>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct VolumeGrid3 {
    std::span<const double> data{};
    std::size_t nx = 0, ny = 0, nz = 0;
    Vec3 lo{0.0, 0.0, 0.0};
    Vec3 hi{1.0, 1.0, 1.0};
};

struct VolumeViewOpts : ViewOptions {
    std::size_t steps = 48;
    double opacity = 0.12;
    double threshold = 0.01;
    std::size_t max_samples = 10000000;
};

class VolumeView {
public:
    ChartOutput operator()(const VolumeGrid3& grid, const VolumeViewOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t n = grid.nx * grid.ny * grid.nz;
        if (grid.data.size() < n || n == 0) {
            add_note(out, "empty", "1");
            return out;
        }
        const std::size_t rays = static_cast<std::size_t>(o.cols * 2.0) *
                                 static_cast<std::size_t>(o.rows * 4.0);
        std::size_t steps = o.steps;
        if (rays * steps > o.max_samples) {
            steps = std::max<std::size_t>(4, o.max_samples / std::max<std::size_t>(1, rays));
            add_note(out, "steps_reduced", std::to_string(steps));
        }
        // 相机正交基：视线 + 屏幕右/上，保证任意视角都走同一条管线。
        math::spatial3d::Camera cam{};
        if (injected != nullptr) cam.eye = Vec3{0.0, 0.0, 8.0};
        Vec3 dir = cam.target - cam.eye;
        dir = dir.length() > 1e-9 ? dir / dir.length() : Vec3{0.0, 0.0, -1.0};
        Vec3 right = math::vec::cross(dir, cam.up);
        right = right.length() > 1e-9 ? right / right.length() : Vec3{1.0, 0.0, 0.0};
        const Vec3 up = math::vec::cross(right, dir).normalized();
        const Vec3 center = (grid.lo + grid.hi) * 0.5;
        const double radius = std::max(1e-6, (grid.hi - grid.lo).length() * 0.5);
        const auto sample = [&](const Vec3& p) {
            const double fx = (p.x - grid.lo.x) / std::max(1e-9, grid.hi.x - grid.lo.x) *
                              static_cast<double>(grid.nx - 1);
            const double fy = (p.y - grid.lo.y) / std::max(1e-9, grid.hi.y - grid.lo.y) *
                              static_cast<double>(grid.ny - 1);
            const double fz = (p.z - grid.lo.z) / std::max(1e-9, grid.hi.z - grid.lo.z) *
                              static_cast<double>(grid.nz - 1);
            if (fx < 0 || fy < 0 || fz < 0 || fx > static_cast<double>(grid.nx - 1) ||
                fy > static_cast<double>(grid.ny - 1) || fz > static_cast<double>(grid.nz - 1)) {
                return 0.0;
            }
            const std::size_t i0 = static_cast<std::size_t>(fx), j0 = static_cast<std::size_t>(fy),
                              k0 = static_cast<std::size_t>(fz);
            const std::size_t i1 = std::min(i0 + 1, grid.nx - 1);
            const std::size_t j1 = std::min(j0 + 1, grid.ny - 1);
            const std::size_t k1 = std::min(k0 + 1, grid.nz - 1);
            const double tx = fx - static_cast<double>(i0);
            const double ty = fy - static_cast<double>(j0);
            const double tz = fz - static_cast<double>(k0);
            const auto at = [&](std::size_t i, std::size_t j, std::size_t k) {
                return grid.data[(k * grid.ny + j) * grid.nx + i];
            };
            const auto lx = [](double a, double b, double t) { return a + (b - a) * t; };
            return lx(lx(lx(at(i0,j0,k0), at(i1,j0,k0), tx), lx(at(i0,j1,k0), at(i1,j1,k0), tx), ty),
                      lx(lx(at(i0,j0,k1), at(i1,j0,k1), tx), lx(at(i0,j1,k1), at(i1,j1,k1), tx), ty), tz);
        };
        scene::Scene scene;
        const double span = 2.0 * radius;
        for (int sy = 0; sy < static_cast<int>(o.rows * 4.0); ++sy) {
            for (int sx = 0; sx < static_cast<int>(o.cols * 2.0); ++sx) {
                const double ox = (static_cast<double>(sx) / (o.cols * 2.0) - 0.5) * span;
                const double oy = (static_cast<double>(sy) / (o.rows * 4.0) - 0.5) * span;
                const Vec3 start = center + right * ox + up * oy - dir * radius * 2.0;
                double T = 1.0;
                double acc = 0.0;
                for (std::size_t s = 0; s < steps; ++s) {
                    const double t = (static_cast<double>(s) + 0.5) / static_cast<double>(steps);
                    const Vec3 p = start + dir * (t * radius * 4.0);
                    const double d = util::clamp<double>(sample(p), 0.0, 1.0);
                    const double alpha = 1.0 - std::pow(1.0 - o.opacity * d, 2.0);
                    acc += (1.0 - alpha) * T * d;
                    T *= (1.0 - alpha);
                    if (T < o.threshold) break;
                }
                if (acc < 1e-3) continue;
                const int level = static_cast<int>(std::llround(util::clamp<double>(acc, 0.0, 1.0) * 23.0));
                scene.push(scene::FillOp{shade(static_cast<double>(level) / 23.0)});
                scene.push(scene::RectOp{Rect{static_cast<double>(sx) / 2.0, static_cast<double>(sy) / 4.0, 0.5, 0.25}});
            }
        }
        out.scene = scene;
        add_note(out, "sampling", "trilinear+half-cell");
        add_note(out, "steps", std::to_string(steps));
        (void)injected;
        return out;
    }
};

}  // namespace termchart::chart::spatial3d

#endif
