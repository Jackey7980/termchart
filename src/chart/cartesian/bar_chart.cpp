// bar_chart.cpp —— 笛卡尔柱状图实现（单系列，垂直柱）
#include "termchart/chart/cartesian/bar_chart.hpp"

#include <algorithm>
#include <cmath>

#include "termchart/chart/scene_sink.hpp"
#include "termchart/layout/axis.hpp"
#include "termchart/layout/grid.hpp"
#include "termchart/layout/legend.hpp"
#include "termchart/layout/title.hpp"
#include "termchart/scale/ticks.hpp"

namespace termchart::chart {

void BarChart::set_values(std::vector<double> values,
                          std::vector<std::string> categories, Color color,
                          std::string name) {
    values_ = std::move(values);
    categories_ = std::move(categories);
    color_ = color;
    name_ = std::move(name);
}

bool BarChart::to_scene(scene::Scene& out, std::uint32_t width, std::uint32_t height, const SceneOptions& opts) const {
    if (values_.empty()) {
        return true;  // 空图合法：一个指令都不发，调用方仍能拿到可导出的空 Scene
    }
    double ymin = 0.0;
    double ymax = 0.0;
    for (double v : values_) {
        ymax = std::max(ymax, v);
        ymin = std::min(ymin, v);
    }
    const double xmin = 0.0;
    const double xmax = static_cast<double>(values_.size());
    // 与 draw() 同一个 make_area：布局只有一份。
    const layout::Margin m{margin_top_, margin_right_, margin_bottom_, margin_left_};
    area_ = make_area(width, height, m, xmin, xmax, ymin, ymax, true, true, y_domain_);

    const Rect inner = area_.inner_rect();
    const int x_target = std::clamp(static_cast<int>(inner.w / 12.0 + 0.5), 2, 6);
    const int y_target = std::clamp(static_cast<int>(inner.h / 4.0 + 0.5), 2, 8);
    const std::vector<double> xticks = scale::ticks_for(area_.x_scale(), x_target);
    const std::vector<double> yticks = scale::ticks_for(area_.y_scale(), y_target);

    SceneSink sink(out, opts);
    layout::draw_grid(sink, area_, xticks, yticks,
                      Style{}.set_fg(default_color(DefaultColor::Muted)));
    layout::draw_axis_x(sink, area_, xticks, "category", Style{});
    layout::draw_axis_y(sink, area_, yticks, "value", Style{});

    scene::SceneBuilder& builder = sink.builder();
    const double slot = inner.w / static_cast<double>(values_.size());
    const double bw = slot * 0.7;

    builder.begin_group(0);  // 整组柱子一个分组：交互层按组命中即"这条系列"
    builder.fill(color_);
    // 完整几何（不看进度）：柱高生长由 `apply_animation` 在 Scene 层做，
    // 它按"基线侧固定、另一侧按进度缩"改写 RectOp——正负柱都成立。
    for (std::size_t i = 0; i < values_.size(); ++i) {
        const double x0 = area_.x_scale().forward(static_cast<double>(i) + 0.5);
        const double y0 = area_.y_scale().forward(0.0);
        const double y1 = area_.y_scale().forward(values_[i]);
        const double bx = x0 - bw / 2.0;
        builder.rect(Rect{bx, std::min(y0, y1), bw, std::fabs(y1 - y0)});
    }
    builder.end_group(0);

    if (show_legend_) {
        std::vector<layout::LegendEntry> entries{layout::LegendEntry{name_, color_}};
        layout::draw_legend(sink, entries, Rect{inner.x, 0.0, inner.w, 1.0}, layout::HAlign::Left);
    }
    if (!title_.empty()) {
        layout::draw_title(sink, title_, Rect{inner.x, 0.0, inner.w, 1.0});
    }
    return true;
}

void BarChart::animation_groups(std::vector<GroupProgress>& out) const {
    if (values_.empty()) {
        return;  // to_scene 对空数据不产出组，这里也不能凭空造一个
    }
    out.push_back(GroupProgress{0, progress_of(name_)});
}

}  // namespace termchart::chart
