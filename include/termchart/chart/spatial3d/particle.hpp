// particle —— particle.hpp —— 粒子云：逐帧位置 + 速度着色 + 拖尾长度
// particle.hpp —— 粒子云：逐帧位置 + 速度着色 + 拖尾长度
#ifndef TERMCHART_CHART_SPATIAL3D_PARTICLE_HPP
#define TERMCHART_CHART_SPATIAL3D_PARTICLE_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct Velocity {
    Vec3 value{};
};

struct ParticleOpts : ViewOptions {
    double size = 0.3;
    double trail_scale = 0.5;
    std::size_t max_particles = 200000;
};

class Particle {
public:
    ChartOutput operator()(std::span<const Vec3> pts, std::span<const Velocity> vel,
                           const ParticleOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (pts.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        if (vel.size() != pts.size()) {
            add_note(out, "rejected", "velocity size mismatch");
            return out;
        }
        const std::size_t n = std::min(pts.size(), o.max_particles);
        if (n < pts.size()) add_note(out, "decimated", std::to_string(pts.size() - n));
        const View3 view = make_view(pts.first(n), o, injected);
        RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 0; i < n; ++i) {
            if (!valid(pts[i]) || !valid(vel[i].value)) continue;
            const auto pr = view.project(pts[i], o);
            const double speed = std::min(1.0, vel[i].value.length() / 10.0);
            const Color c = Color::rgb(static_cast<std::uint8_t>(60 + 180 * speed),
                                       static_cast<std::uint8_t>(220 - 140 * speed),
                                       static_cast<std::uint8_t>(255 - 200 * speed));
            target.point(pr, c, o.size);
            const Vec3 tail = pts[i] - vel[i].value * o.trail_scale;
            target.line(pr, view.project(tail, o), c);
        }
        return target.finish();
    }
};

inline ChartOutput particle3d(std::span<const Vec3> pts, std::span<const Velocity> vel,
                              const ParticleOpts& o = {}, const IProjector* injected = nullptr) {
    return Particle{}(pts, vel, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
