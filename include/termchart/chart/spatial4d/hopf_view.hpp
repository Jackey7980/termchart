// hopf_view.hpp —— Hopf 纤维化视图：S³→S² 的纤维族（4D 招牌呈现）
//
// 步骤固定（结构文档 3.9）：取 S² 基点 → hopf_fiber 得 S³ 纤维圆周 →
// 球极投影（保角，纤维仍是圆）→ 常规 3D projector → 按基点纬度着色。
// 4D 阶段不再做透视除 W，因此不能复用 Projector4D 的第一阶段。
#ifndef TERMCHART_CHART_SPATIAL4D_HOPF_VIEW_HPP
#define TERMCHART_CHART_SPATIAL4D_HOPF_VIEW_HPP

#include <algorithm>
#include <cmath>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"
#include "termchart/math/spatial4d/hopf.hpp"

namespace termchart::chart::spatial4d {

using spatial3d::ChartOutput;
using Vec3 = math::vec::Vec3;
using Vec4 = math::vec::Vec4;

struct HopfViewOpts : spatial3d::ViewOptions {
    std::size_t fibers = 12;
    std::size_t samples = 24;
};

class HopfView {
public:
    ChartOutput operator()(const HopfViewOpts& o = {}) const {
        ChartOutput out;
        const std::size_t nf = std::max<std::size_t>(1, o.fibers);
        const std::size_t ns = std::max<std::size_t>(3, o.samples);
        std::vector<Vec3> projected;
        std::vector<std::vector<Vec3>> loops;
        for (std::size_t f = 0; f < nf; ++f) {
            const double z = 1.0 - 2.0 * (static_cast<double>(f) + 0.5) / static_cast<double>(nf);
            const double r = std::sqrt(std::max(0.0, 1.0 - z * z));
            const double phi = 3.141592653589793 * (3.0 - std::sqrt(5.0)) * static_cast<double>(f);
            const math::vec::Unit<3, double> base{r * std::cos(phi), r * std::sin(phi), z};
            std::vector<Vec3> loop;
            for (std::size_t s = 0; s <= ns; ++s) {
                const double th = 6.283185307179586 * static_cast<double>(s) / static_cast<double>(ns);
                const Vec4 p = math::spatial4d::hopf_fiber(base, th);
                // 球极投影：以 w=1 为极点，分母为 (1-p[3])。
                const double den = std::max(1e-6, 1.0 - p[3]);
                const Vec3 q{p[0] / den, p[1] / den, p[2] / den};
                loop.push_back(q);
                projected.push_back(q);
            }
            loops.push_back(std::move(loop));
        }
        const spatial3d::View3 view = spatial3d::make_view(projected, o, nullptr);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t f = 0; f < loops.size(); ++f) {
            const double z = 1.0 - 2.0 * (static_cast<double>(f) + 0.5) / static_cast<double>(nf);
            spatial3d::emit_lines(target, view, o, loops[f], true,
                                  spatial3d::shade(util::clamp<double>((z + 1.0) * 0.5, 0.0, 1.0)));
        }
        out = target.finish();
        add_note(out, "projection", "stereographic");
        add_note(out, "fibers", std::to_string(nf));
        return out;
    }
};

inline ChartOutput hopf_view4d(const HopfViewOpts& o = {}) { return HopfView{}(o); }

}  // namespace termchart::chart::spatial4d

#endif
