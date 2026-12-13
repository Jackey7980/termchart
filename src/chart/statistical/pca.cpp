// pca.cpp —— 主成分投影实现：协方差矩阵 + 幂迭代（PC1 → 降幂 → PC2）
#include "termchart/chart/statistical/pca.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "termchart/chart/scene_sink.hpp"

#include "termchart/layout/axis.hpp"
#include "termchart/layout/grid.hpp"
#include "termchart/layout/title.hpp"
#include "termchart/math/numeric/pca.hpp"
#include "termchart/scale/ticks.hpp"

namespace termchart::chart {

void PcaChart::set_data(std::vector<std::vector<double>> rows) {
    rows_ = std::move(rows);
    fit();
}

void PcaChart::fit() {
    projected_.clear();
    ratio_.clear();
    // 有效行：非空、维度一致（以首有效行为准）、全有限。
    std::vector<std::vector<double>> rows;
    std::size_t d = 0;
    for (const auto& r : rows_) {
        bool ok = !r.empty();
        for (double x : r) {
            if (!std::isfinite(x)) {
                ok = false;
            }
        }
        if (!ok) {
            continue;
        }
        if (d == 0) {
            d = r.size();
        }
        if (r.size() == d) {
            rows.push_back(r);
        }
    }
    const std::size_t n = rows.size();
    if (n < 2 || d == 0) {
        return;
    }

    // 展平成行主序样本表，协方差与特征分解交给 math（L1 唯一真身）。
    std::vector<double> samples;
    samples.reserve(n * d);
    for (const auto& r : rows) {
        samples.insert(samples.end(), r.begin(), r.end());
    }
    const math::numeric::PcaResult model = math::numeric::pca(samples, n, d, 2);
    if (!model.ok) {
        return;
    }
    const std::size_t k = model.eigenvalues.size();

    // 第二主方向：维度为 1 时不存在，退化为 e0（与原"降幂后零矩阵保持初值"一致）。
    std::vector<double> v2(d, 0.0);
    if (k >= 2) {
        for (std::size_t j = 0; j < d; ++j) {
            v2[j] = model.components[d + j];
        }
    } else if (d > 0) {
        v2[0] = 1.0;
    }

    projected_.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        double p1 = 0.0;
        double p2 = 0.0;
        for (std::size_t j = 0; j < d; ++j) {
            const double centered = samples[i * d + j] - model.mean[j];
            p1 += centered * model.components[j];
            p2 += centered * v2[j];
        }
        projected_.push_back(Point{p1, p2});
    }

    ratio_.assign(2, 0.0);
    for (std::size_t c = 0; c < k && c < 2; ++c) {
        ratio_[c] = model.explained_variance_ratio[c];
    }
}

bool PcaChart::to_scene(scene::Scene& out, std::uint32_t width,
                         std::uint32_t height, const SceneOptions& opts) const {
    if (projected_.empty()) {
        return true;
    }
    double xmin = projected_.front().x;
    double xmax = xmin;
    double ymin = projected_.front().y;
    double ymax = ymin;
    for (const Point& p : projected_) {
        xmin = std::min(xmin, p.x);
        xmax = std::max(xmax, p.x);
        ymin = std::min(ymin, p.y);
        ymax = std::max(ymax, p.y);
    }
    if (!(xmax - xmin > 1e-12)) {
        xmin -= 1.0;
        xmax += 1.0;
    }
    if (!(ymax - ymin > 1e-12)) {
        ymin -= 1.0;
        ymax += 1.0;
    }
    const layout::Margin m{margin_top_, margin_right_, margin_bottom_, margin_left_};
    area_ = make_area(width, height, m, xmin, xmax, ymin, ymax, false, false);

    const std::vector<double> xticks = scale::ticks_for(area_.x_scale());
    const std::vector<double> yticks = scale::ticks_for(area_.y_scale());
    SceneSink sink(out, opts);
    layout::draw_grid(sink, area_, xticks, yticks,
                      Style{}.set_fg(default_color(DefaultColor::Muted)));
    layout::draw_axis_x(sink, area_, xticks, "PC1", Style{});
    layout::draw_axis_y(sink, area_, yticks, "PC2", Style{});

    const Style st = Style{}.set_fg(color_);
    scene::SceneBuilder& b = sink.builder();
    b.begin_group(0);
    for (const Point& p : projected_) {
        sink.put(area_.cell_of(p.x, p.y), kMarkerChar, st);
    }
    b.end_group(0);
    if (!title_.empty()) {
        draw_title_for(sink, title_, area_);
    }
    return true;
}

}  // namespace termchart::chart
