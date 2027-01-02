// stream —— stream.hpp —— 4D 流线：4D 积分后走两阶段投影；回环检测与步数上限
// stream.hpp —— 4D 流线：4D 积分后走两阶段投影；回环检测与步数上限
#ifndef TERMCHART_CHART_SPATIAL4D_STREAM_HPP
#define TERMCHART_CHART_SPATIAL4D_STREAM_HPP

#include <algorithm>
#include <functional>
#include <unordered_set>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Stream4Opts : View4Options {
    std::size_t seeds = 8;
    std::size_t steps = 64;
    double h = 0.08;
    double extent = 1.0;
};

class Stream4 {
public:
    ChartOutput operator()(const std::function<Vec4(const Vec4&)>& field,
                           const Stream4Opts& o = {}) const {
        ChartOutput out;
        const std::size_t steps = std::min<std::size_t>(2000, o.steps);
        std::vector<std::vector<Vec4>> lines;
        std::vector<Vec4> all;
        for (std::size_t s = 0; s < o.seeds; ++s) {
            const double t = static_cast<double>(s) / static_cast<double>(std::max<std::size_t>(1, o.seeds - 1));
            Vec4 p{-o.extent + 2.0 * o.extent * t, -o.extent + 2.0 * o.extent * (t * 0.5), 0.0, -o.extent};
            std::vector<Vec4> line{p};
            std::unordered_set<std::uint64_t> visited;
            for (std::size_t step = 0; step < steps; ++step) {
                const Vec4 v = field(p);
                const double speed = std::sqrt(v.dot(v));
                if (!(speed > 1e-6)) break;
                const Vec4 next = p + v * (o.h / speed);
                const std::uint64_t cell =
                    static_cast<std::uint64_t>(static_cast<std::int64_t>(next[0] * 1000)) ^
                    (static_cast<std::uint64_t>(static_cast<std::int64_t>(next[1] * 1000)) << 11) ^
                    (static_cast<std::uint64_t>(static_cast<std::int64_t>(next[3] * 1000)) << 22);
                if (!visited.insert(cell).second) break;
                p = next;
                line.push_back(p);
            }
            all.insert(all.end(), line.begin(), line.end());
            lines.push_back(std::move(line));
        }
        if (all.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const View4 view = make_view4(all, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (const auto& line : lines) {
            emit4_lines(target, view, o, line, false, Color::rgb(160, 205, 220));
        }
        out = target.finish();
        add_note(out, "integration", "4d-euler");
        return out;
    }
};

inline ChartOutput stream4d(const std::function<Vec4(const Vec4&)>& field,
                            const Stream4Opts& o = {}) {
    return Stream4{}(field, o);
}

}  // namespace termchart::chart::spatial4d

#endif
