// scatter_chart.cpp —— 散点图实现
#include "termchart/chart/cartesian/scatter_chart.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "termchart/layout/axis.hpp"
#include "termchart/layout/grid.hpp"
#include "termchart/chart/scene_sink.hpp"
#include "termchart/layout/title.hpp"
#include "termchart/scale/ticks.hpp"

namespace termchart::chart {
namespace {

// 四档气泡标记：权重归一化后按 25% 分档，避免"半个点的半径"这种画不出来的东西。
constexpr char32_t kBubbleDots[4] = {U'\u00B7', U'\u25CB', U'\u25CF', U'\u25C9'};

char32_t bubble_marker(double weight, double max_weight) noexcept {
    if (max_weight <= 0.0) {
        return kBubbleDots[1];
    }
    const double ratio = std::clamp(weight / max_weight, 0.0, 1.0);
    if (ratio < 0.25) {
        return kBubbleDots[0];
    }
    if (ratio < 0.5) {
        return kBubbleDots[1];
    }
    if (ratio < 0.75) {
        return kBubbleDots[2];
    }
    return kBubbleDots[3];
}

}  // namespace

void ScatterChart::add_series(Series series) {
    series_.push_back(std::move(series));
    weights_.emplace_back();
}

void ScatterChart::set_series(std::vector<Series> series) {
    series_ = std::move(series);
    weights_.assign(series_.size(), {});  // 权重按下标一一对应，必须整重置
}

void ScatterChart::add_bubble_series(Series series, std::vector<double> weights) {
    series_.push_back(std::move(series));
    weights_.push_back(std::move(weights));
}

bool ScatterChart::to_scene(scene::Scene& out, std::uint32_t width, std::uint32_t height, const SceneOptions& opts) const {
    double xmin = std::numeric_limits<double>::quiet_NaN();
    double xmax = std::numeric_limits<double>::quiet_NaN();
    double ymin = std::numeric_limits<double>::quiet_NaN();
    double ymax = std::numeric_limits<double>::quiet_NaN();
    data_bounds(series_, xmin, xmax, ymin, ymax);
    if (!std::isfinite(xmin) || !std::isfinite(xmax)) {
        xmin = -1.0;
        xmax = 1.0;
    }
    if (!std::isfinite(ymin) || !std::isfinite(ymax)) {
        ymin = -1.0;
        ymax = 1.0;
    }
    if (xmin == xmax) xmax = xmin + 1.0;
    if (ymin == ymax) ymax = ymin + 1.0;

    const layout::Margin m{margin_top_, margin_right_, margin_bottom_, margin_left_};
    area_ = make_area(width, height, m, xmin, xmax, ymin, ymax, auto_domain_, include_zero_);
    const Rect inner = area_.inner_rect();
    const int x_target = std::clamp(static_cast<int>(inner.w / 12.0 + 0.5), 2, 6);
    const int y_target = std::clamp(static_cast<int>(inner.h / 4.0 + 0.5), 2, 8);
    const std::vector<double> xticks = scale::ticks_for(area_.x_scale(), x_target);
    const std::vector<double> yticks = scale::ticks_for(area_.y_scale(), y_target);

    SceneSink sink(out, opts);
    layout::draw_grid(sink, area_, xticks, yticks,
                      Style{}.set_fg(default_color(DefaultColor::Muted)));
    layout::draw_axis_x(sink, area_, xticks, "x", Style{});
    layout::draw_axis_y(sink, area_, yticks, "y", Style{});

    scene::SceneBuilder& b = sink.builder();
    b.begin_group(0);
    for (std::size_t s = 0; s < series_.size(); ++s) {
        const Series& series = series_[s];
        const Style style = Style{}.set_fg(series.color);
        const std::vector<double>* weights =
            (s < weights_.size() && !weights_[s].empty()) ? &weights_[s] : nullptr;
        double max_weight = 0.0;
        if (weights) {
            for (double w : *weights) max_weight = std::max(max_weight, w);
        }
        for (std::size_t i = 0; i < series.points.size(); ++i) {
            const Point& pt = series.points[i];
            if (!std::isfinite(pt.x) || !std::isfinite(pt.y)) continue;
            const Point cell = area_.cell_of(pt.x, pt.y);
            if (cell.x < inner.x || cell.x >= inner.right() || cell.y < inner.y ||
                cell.y >= inner.y + inner.h) {
                continue;
            }
            if (!weights) {
                sink.put(cell, kMarkerChar, style);
            } else {
                const double weight = i < weights->size() ? (*weights)[i] : 0.0;
                sink.put(cell, bubble_marker(weight, max_weight), style);
            }
        }
    }

    b.end_group(0);
    draw_legend_for(sink, series_, area_, show_legend_);
    if (!title_.empty()) {
        draw_title_for(sink, title_, area_);
    }
    return true;
}

}  // namespace termchart::chart
