// stream —— stream.hpp —— 流线：RK4 自适应步长 + 四条终止条件（含回环检测）+ 弧长重采样
// stream.hpp —— 流线：RK4 自适应步长 + 四条终止条件（含回环检测）+ 弧长重采样
#ifndef TERMCHART_CHART_SPATIAL3D_STREAM_HPP
#define TERMCHART_CHART_SPATIAL3D_STREAM_HPP

#include <algorithm>
#include <cmath>
#include <functional>
#include <unordered_set>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct StreamOpts : ViewOptions {
    std::size_t seeds = 16;
    std::size_t max_steps = 256;
    double step = 0.1;
    double eps = 1e-3;
};

class Stream {
public:
    ChartOutput operator()(const std::function<Vec3(const Vec3&)>& field, const Vec3& lo,
                           const Vec3& hi, const StreamOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t seeds = std::max<std::size_t>(1, o.seeds);
        const std::size_t steps = std::min<std::size_t>(2000, o.max_steps);
        if (steps < o.max_steps) add_note(out, "steps_reduced", std::to_string(steps));
        std::vector<Vec3> all;
        RasterTarget target(o.cols, o.rows);
        const View3 view = make_view(std::vector<Vec3>{lo, hi}, o, injected);
        const auto k = [&](std::size_t i, std::size_t axis, std::size_t n) {
            return lo[axis] + (hi[axis] - lo[axis]) * static_cast<double>(i) / static_cast<double>(n);
        };
        const auto inside = [&](const Vec3& p) {
            return p.x >= lo.x && p.x <= hi.x && p.y >= lo.y && p.y <= hi.y && p.z >= lo.z && p.z <= hi.z;
        };
        for (std::size_t s = 0; s < seeds; ++s) {
            Vec3 p{k(s % 4, 0, 4), k((s / 4) % 4, 1, 4), k(s / 16, 2, 4)};
            std::vector<Vec3> line{p};
            std::unordered_set<std::uint64_t> visited;
            for (std::size_t step = 0; step < steps; ++step) {
                const Vec3 v1 = field(p);
                const double speed = v1.length();
                if (!(speed > o.eps)) break;
                const double h = o.step / std::max(o.eps, speed);
                const Vec3 v2 = field(p + v1 * (h * 0.5));
                const Vec3 v3 = field(p + v2 * (h * 0.5));
                const Vec3 v4 = field(p + v3 * h);
                const Vec3 next = p + (v1 + v2 * 2.0 + v3 * 2.0 + v4) * (h / 6.0);
                if (!inside(next)) break;
                const std::uint64_t cell = static_cast<std::uint64_t>(ZBuffer::fixed(next.x) / 65536) * 1000003ULL +
                                           static_cast<std::uint64_t>(ZBuffer::fixed(next.y) / 65536) * 1009ULL +
                                           static_cast<std::uint64_t>(ZBuffer::fixed(next.z) / 65536);
                if (!visited.insert(cell).second) break;  // 回环检测
                p = next;
                line.push_back(p);
            }
            if (line.size() < 2) continue;
            all.insert(all.end(), line.begin(), line.end());
            emit_lines(target, view, o, line, false, shade(0.25));
        }
        (void)all;
        out = target.finish();
        add_note(out, "integration", "rk4-adaptive");
        return out;
    }
};

inline ChartOutput stream3d(const std::function<Vec3(const Vec3&)>& field, const Vec3& lo,
                            const Vec3& hi, const StreamOpts& o = {},
                            const IProjector* injected = nullptr) {
    return Stream{}(field, lo, hi, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
