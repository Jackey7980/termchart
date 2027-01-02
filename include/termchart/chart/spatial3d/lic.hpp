// lic —— lic.hpp —— 线积分卷积切片：Sobol 噪声 + Hanning 核 + 场强调制对比度
// lic.hpp —— 线积分卷积切片：Sobol 噪声 + Hanning 核 + 场强调制对比度
#ifndef TERMCHART_CHART_SPATIAL3D_LIC_HPP
#define TERMCHART_CHART_SPATIAL3D_LIC_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include "termchart/chart/spatial3d/raster_target.hpp"
#include "termchart/math/random/random_sobol.hpp"

namespace termchart::chart::spatial3d {

struct LicOpts : ViewOptions {
    std::size_t res = 24;
    std::size_t kernel = 8;
    std::uint64_t seed = 1;
    double z = 0.0;
};

class Lic {
public:
    ChartOutput operator()(const std::function<Vec3(double, double)>& field, double x0, double x1,
                           double y0, double y1, const LicOpts& o = {},
                           const IProjector* injected = nullptr) const {
        ChartOutput out;
        const std::size_t r = std::max<std::size_t>(4, o.res);
        const int L = static_cast<int>(std::max<std::size_t>(2, o.kernel));
        // 1. Sobol 噪声（显式 seed），不用伪随机以避免低频斑块。
        std::vector<double> noise(r * r);
        for (std::size_t i = 0; i < noise.size(); ++i) {
            noise[i] = math::random::sobol_coord(0, o.seed + i) * 2.0 - 1.0;
        }
        const auto sample_noise = [&](double x, double y) {
            const double u = util::clamp<double>((x - x0) / std::max(1e-9, x1 - x0), 0.0, 1.0) * static_cast<double>(r - 1);
            const double v = util::clamp<double>((y - y0) / std::max(1e-9, y1 - y0), 0.0, 1.0) * static_cast<double>(r - 1);
            const std::size_t i = static_cast<std::size_t>(u), j = static_cast<std::size_t>(v);
            const std::size_t i1 = std::min(i + 1, r - 1), j1 = std::min(j + 1, r - 1);
            const double tx = u - static_cast<double>(i), ty = v - static_cast<double>(j);
            const double a = noise[j * r + i] * (1.0 - tx) + noise[j * r + i1] * tx;
            const double b = noise[j1 * r + i] * (1.0 - tx) + noise[j1 * r + i1] * tx;
            return a * (1.0 - ty) + b * ty;  // 2. 每步双线性取样
        };
        std::vector<Vec3> pts;
        pts.reserve(r * r);
        for (std::size_t j = 0; j < r; ++j) {
            for (std::size_t i = 0; i < r; ++i) {
                pts.push_back(Vec3{x0 + (x1 - x0) * static_cast<double>(i) / static_cast<double>(r - 1),
                                   y0 + (y1 - y0) * static_cast<double>(j) / static_cast<double>(r - 1), o.z});
            }
        }
        const View3 view = make_view(pts, o, injected);
        RasterTarget target(o.cols, o.rows);
        for (std::size_t j = 0; j < r; ++j) {
            for (std::size_t i = 0; i < r; ++i) {
                const Vec3 p = pts[j * r + i];
                const Vec3 v = field(p.x, p.y);
                const double speed = std::min(1.0, v.length() / 10.0);
                double acc = 0.0;
                double weight_sum = 0.0;
                for (int s = -L / 2; s <= L / 2; ++s) {
                    const double t = static_cast<double>(s) / static_cast<double>(L);
                    const double w = 0.5 - 0.5 * std::cos(6.283185307179586 * (static_cast<double>(s) + L / 2) / static_cast<double>(L));
                    const Vec3 q = p + v * t;
                    acc += w * sample_noise(q.x, q.y);
                    weight_sum += w;
                }
                const double raw = weight_sum > 0.0 ? acc / weight_sum : 0.0;
                const double value = util::clamp<double>(0.5 + raw * (0.25 + 0.75 * speed), 0.0, 1.0);
                target.point(view.project(p, o), shade(value), 0.35);
            }
        }
        out = target.finish();
        add_note(out, "seed", std::to_string(o.seed));
        return out;
    }
};

inline ChartOutput lic3d(const std::function<Vec3(double, double)>& field, double x0, double x1,
                         double y0, double y1, const LicOpts& o = {},
                         const IProjector* injected = nullptr) {
    return Lic{}(field, x0, x1, y0, y1, o, injected);
}

}  // namespace termchart::chart::spatial3d

#endif
