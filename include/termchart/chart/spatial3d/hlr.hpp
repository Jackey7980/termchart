// hlr.hpp —— 隐藏线（默认关闭）：深度测试 + run-length + 深度偏移 + 迟滞 k=2
//
// 不做线段-面几何求交；输出单位是子线段，不是子像素。打开前必须由调用方
// 显式把 enabled=true 并填好深度缓冲（线框默认 depth_write=false，不消隐）。
#ifndef TERMCHART_CHART_SPATIAL3D_HLR_HPP
#define TERMCHART_CHART_SPATIAL3D_HLR_HPP

#include <algorithm>
#include <cmath>
#include <span>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"

namespace termchart::chart::spatial3d {

struct HlrOpts : ViewOptions {
    bool enabled = false;
    std::size_t hysteresis = 2;
    double epsilon = 1.0 / 65535.0;
    std::size_t max_segments = 50000;
};

class Hlr {
public:
    ChartOutput operator()(std::span<const Vec3> lines, RasterTarget& filled,
                           const HlrOpts& o = {}, const IProjector* injected = nullptr) const {
        ChartOutput out;
        if (lines.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        if (!o.enabled) {
            add_note(out, "visibility", "no-hlr");
            return out;
        }
        const View3 view = make_view(lines, o, injected);
        const std::size_t k = std::max<std::size_t>(1, o.hysteresis);
        std::size_t emitted = 0;
        for (std::size_t i = 1; i < lines.size(); ++i) {
            const auto a = view.project(lines[i - 1], o);
            const auto b = view.project(lines[i], o);
            if (!a.visible || !b.visible) continue;
            const int x0 = ZBuffer::sub_x(a.x), y0 = ZBuffer::sub_y(a.y);
            const int x1 = ZBuffer::sub_x(b.x), y1 = ZBuffer::sub_y(b.y);
            const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
            if (steps == 0) continue;
            bool state = true;
            std::size_t agree = 0;
            int run = -1;
            for (int s = 0; s <= steps; ++s) {
                const double t = static_cast<double>(s) / static_cast<double>(steps);
                const int sx = x0 + static_cast<int>(std::llround((x1 - x0) * t));
                const int sy = y0 + static_cast<int>(std::llround((y1 - y0) * t));
                const double depth = a.depth + (b.depth - a.depth) * t + o.epsilon;
                const bool sample = filled.zbuffer().at(sx, sy) > ZBuffer::quantize_depth(depth);
                if (sample == state) {
                    agree = 0;
                } else if (++agree >= k) {
                    state = sample;
                    agree = 0;
                }
                if (state && run < 0) run = s;
                if ((!state || s == steps) && run >= 0) {
                    const double t0 = static_cast<double>(run) / static_cast<double>(steps);
                    const double t1 = static_cast<double>(s) / static_cast<double>(steps);
                    const Projected p0 = billboard_pt(a, b, t0);
                    const Projected p1 = billboard_pt(a, b, t1);
                    filled.line(p0, p1, Color::rgb(225, 230, 240), 1.0, o.epsilon);
                    ++emitted;
                    run = -1;
                }
            }
            if (emitted > o.max_segments) {
                add_note(out, "decimated", std::to_string(emitted - o.max_segments));
                break;
            }
        }
        out = filled.finish();
        add_note(out, "visibility", "hlr");
        return out;
    }

private:
    static Projected billboard_pt(const Projected& a, const Projected& b, double t) noexcept {
        Projected p;
        p.x = a.x + (b.x - a.x) * t;
        p.y = a.y + (b.y - a.y) * t;
        p.depth = a.depth + (b.depth - a.depth) * t;
        p.visible = true;
        return p;
    }
};

}  // namespace termchart::chart::spatial3d

#endif
