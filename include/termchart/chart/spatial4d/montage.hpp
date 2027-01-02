// montage —— montage.hpp —— 切片矩阵墙：w 序列排成网格小图（≤ 1e5 格）
// montage.hpp —— 切片矩阵墙：w 序列排成网格小图（≤ 1e5 格）
#ifndef TERMCHART_CHART_SPATIAL4D_MONTAGE_HPP
#define TERMCHART_CHART_SPATIAL4D_MONTAGE_HPP

#include <algorithm>
#include <functional>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct MontageOpts : View4Options {
    std::size_t panels_x = 4;
    std::size_t panels_y = 2;
    std::size_t thumb = 8;
};

class Montage {
public:
    ChartOutput operator()(const std::function<double(double, double, double)>& field,
                           const MontageOpts& o = {}) const {
        ChartOutput out;
        const std::size_t panels = std::max<std::size_t>(1, o.panels_x) *
                                   std::max<std::size_t>(1, o.panels_y);
        const std::size_t cells = panels * o.thumb * o.thumb;
        if (cells > 100000) {
            add_note(out, "decimated", "grid exceeds 1e5 cells");
            return out;
        }
        const View4 view = make_view4(std::vector<Vec4>{Vec4{-1,-1,-1,0}, Vec4{1,1,1,1}}, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t p = 0; p < panels; ++p) {
            const double w = static_cast<double>(p) / static_cast<double>(std::max<std::size_t>(1, panels - 1));
            const double ox = static_cast<double>(p % o.panels_x) * static_cast<double>(o.thumb);
            const double oy = static_cast<double>(p / o.panels_x) * static_cast<double>(o.thumb);
            for (std::size_t j = 0; j < o.thumb; ++j) {
                for (std::size_t i = 0; i < o.thumb; ++i) {
                    const double x = -1.0 + 2.0 * static_cast<double>(i) / static_cast<double>(o.thumb - 1);
                    const double y = -1.0 + 2.0 * static_cast<double>(j) / static_cast<double>(o.thumb - 1);
                    const double value = field(x, y, w);
                    target.overlay_rect(ox + static_cast<double>(i), oy + static_cast<double>(j),
                                        1.0, 1.0, spatial3d::shade(value));
                }
            }
        }
        out = target.finish();
        add_note(out, "panels", std::to_string(panels));
        (void)view;
        return out;
    }
};

inline ChartOutput montage4d(const std::function<double(double, double, double)>& field,
                             const MontageOpts& o = {}) {
    return Montage{}(field, o);
}

}  // namespace termchart::chart::spatial4d

#endif
