// interference4 —— interference4.hpp —— 4D 波干涉：相位场切片 + 强度着色
// interference4.hpp —— 4D 波干涉：相位场切片 + 强度着色
#ifndef TERMCHART_CHART_SPATIAL4D_INTERFERENCE4_HPP
#define TERMCHART_CHART_SPATIAL4D_INTERFERENCE4_HPP

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

#include "termchart/chart/spatial4d/scene4d.hpp"

namespace termchart::chart::spatial4d {

struct Interference4Opts : View4Options {
    std::size_t slices = 4;
    std::size_t res = 10;
    double frequency = 3.0;
};

class Interference4 {
public:
    ChartOutput operator()(const std::vector<Vec4>& sources, const Interference4Opts& o = {}) const {
        ChartOutput out;
        if (sources.empty()) {
            add_note(out, "empty", "1");
            return out;
        }
        const std::size_t n = std::max<std::size_t>(2, o.res);
        std::vector<Vec4> pts;
        std::vector<double> intensity;
        for (std::size_t s = 0; s < o.slices; ++s) {
            const double w = static_cast<double>(s) / static_cast<double>(std::max<std::size_t>(1, o.slices - 1));
            for (std::size_t j = 0; j < n; ++j) {
                for (std::size_t i = 0; i < n; ++i) {
                    const Vec4 p{-1.0 + 2.0 * static_cast<double>(i) / static_cast<double>(n - 1),
                                 -1.0 + 2.0 * static_cast<double>(j) / static_cast<double>(n - 1), 0.0, w};
                    double re = 0.0, im = 0.0;
                    for (const Vec4& src : sources) {
                        const Vec4 d = p - src;
                        const double phase = std::sqrt(d.dot(d)) * o.frequency;
                        re += std::cos(phase);
                        im += std::sin(phase);
                    }
                    pts.push_back(p);
                    intensity.push_back((re * re + im * im) / static_cast<double>(sources.size() * sources.size()));
                }
            }
        }
        const View4 view = make_view4(pts, o);
        spatial3d::RasterTarget target(o.cols, o.rows);
        for (std::size_t i = 0; i < pts.size(); ++i) {
            target.point(view.project(pts[i], o), spatial3d::shade(util::clamp<double>(intensity[i], 0.0, 1.0)), 0.3);
        }
        out = target.finish();
        add_note(out, "sources", std::to_string(sources.size()));
        return out;
    }
};

inline ChartOutput interference4d(const std::vector<Vec4>& sources, const Interference4Opts& o = {}) {
    return Interference4{}(sources, o);
}

}  // namespace termchart::chart::spatial4d

#endif
