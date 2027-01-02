// hedgehog —— hedgehog.hpp —— 刺猬图：逐点短刺，只看方向不编码长度
// hedgehog.hpp —— 刺猬图：逐点短刺，只看方向不编码长度
#ifndef TERMCHART_CHART_SPATIAL3D_HEDGEHOG_HPP
#define TERMCHART_CHART_SPATIAL3D_HEDGEHOG_HPP

#include <span>
#include <vector>

#include "termchart/chart/spatial3d/quiver.hpp"

namespace termchart::chart::spatial3d {

struct HedgehogOpts : ViewOptions {
    double length = 0.35;
};

class Hedgehog {
public:
    ChartOutput operator()(std::span<const Vector3> field, const HedgehogOpts& o = {},
                           const IProjector* injected = nullptr) const {
        std::vector<Vector3> normalized;
        normalized.reserve(field.size());
        for (const Vector3& v : field) {
            const double n = v.dir.length();
            normalized.push_back(Vector3{v.at, n > 1e-9 ? v.dir / n * o.length : Vec3{}});
        }
        QuiverOpts qo;
        qo.cols = o.cols; qo.rows = o.rows;
        qo.azimuth_deg = o.azimuth_deg; qo.elevation_deg = o.elevation_deg; qo.fovy_deg = o.fovy_deg;
        qo.scale = 1.0;
        ChartOutput out = Quiver{}(normalized, qo, injected);
        add_note(out, "encoding", "direction-only");
        return out;
    }
};

inline ChartOutput hedgehog3d(std::span<const Vector3> field, const HedgehogOpts& o = {},
                              const IProjector* injected = nullptr) {
    return Hedgehog{}(field, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
