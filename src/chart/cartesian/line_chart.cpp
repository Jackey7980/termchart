// line_chart.cpp —— 笛卡尔折线图实现
#include "termchart/chart/cartesian/line_chart.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/chart/scene_sink.hpp"
#include "termchart/layout/axis.hpp"
#include "termchart/layout/grid.hpp"
#include "termchart/layout/reference.hpp"
#include "termchart/layout/sink.hpp"
#include "termchart/layout/title.hpp"
#include "termchart/scale/ticks.hpp"
#include "termchart/scene/scene.hpp"

namespace termchart::chart {

bool LineChart::to_scene(scene::Scene& out, std::uint32_t width, std::uint32_t height, const SceneOptions& opts) const {
    double xmin, xmax, ymin, ymax;
    data_bounds(series_, xmin, xmax, ymin, ymax);
    if (!std::isfinite(xmin)) {
        xmin = 0.0;
        xmax = 1.0;
        ymin = 0.0;
        ymax = 1.0;
    }
    // 与 draw() 走**同一个** make_area：布局只有一份，"第几列是刻度"不可能
    // 在两条通路上算出不同答案。
    const layout::Margin m{margin_top_, margin_right_, margin_bottom_, margin_left_};
    area_ = make_area(width, height, m, xmin, xmax, ymin, ymax, auto_domain_, include_zero_,
                      y_domain_);

    const Rect inner = area_.inner_rect();
    const int x_target = std::clamp(static_cast<int>(inner.w / 12.0 + 0.5), 2, 6);
    const int y_target = std::clamp(static_cast<int>(inner.h / 4.0 + 0.5), 2, 8);
    const std::vector<double> xticks =
        x_ticks_.empty() ? scale::ticks_for(area_.x_scale(), x_target) : x_ticks_;
    const std::vector<double> yticks = scale::ticks_for(area_.y_scale(), y_target);

    SceneSink sink(out, opts);

    layout::draw_grid(sink, area_, xticks, yticks,
                      Style{}.set_fg(default_color(DefaultColor::Muted)));
    if (x_tick_formatter_) {
        std::vector<std::string> labels;
        labels.reserve(xticks.size());
        for (const double t : xticks) {
            labels.push_back(x_tick_formatter_(t));
        }
        layout::draw_axis_x(sink, area_, xticks, labels, "x", Style{});
    } else {
        layout::draw_axis_x(sink, area_, xticks, "x", Style{});
    }
    layout::draw_axis_y(sink, area_, yticks, "y", Style{});
    if (emphasize_zero_) {
        layout::draw_zero_line_y(sink, area_, area_.y_scale(), Style{});
    }

    scene::SceneBuilder& builder = sink.builder();
    std::uint32_t group = 0;
    for (const Series& s : series_) {
        if (s.points.empty()) {
            continue;
        }
        // 与 draw() 同源：已按 x 升序则跳过拷贝 + 排序。
        const std::vector<Point>* ppts = &s.points;
        std::vector<Point> pts_buf;
        if (!std::is_sorted(s.points.begin(), s.points.end(),
                            [](const Point& a, const Point& b) { return a.x < b.x; })) {
            pts_buf = s.points;
            std::sort(pts_buf.begin(), pts_buf.end(),
                      [](const Point& a, const Point& b) { return a.x < b.x; });
            ppts = &pts_buf;
        }
        const std::vector<Point>& pts = *ppts;

        // 这里出的是**完整几何**，不看进度：动画由 `apply_animation` 在
        // Scene 层统一施加（见 chart/scene_animation.hpp）。两条理由：
        //   1. 一份 Scene 可以反复截断出多帧，不必每帧重算轴/刻度/文本；
        //   2. 动画逻辑只有一个实现点，新增图种不用再抄一遍截断代码。
        // 代价是截断发生在屏幕空间，非线性比例尺下与"数据坐标插值"差一点点。
        builder.begin_group(group);

        // 折线走矢量：终端侧由 render_scene 光栅成盲文，比逐格 • 更连续。
        builder.stroke(s.color, 1.0);
        builder.move_to(area_.cell_of(pts[0].x, pts[0].y));
        for (std::size_t i = 1; i < pts.size(); ++i) {
            builder.line_to(area_.cell_of(pts[i].x, pts[i].y));
        }

        // 标记点是符号，不是几何：矢量小圆会被半块光栅成实心方块，那就不是 ● 了。
        const Style marker_style = Style{}.set_fg(s.color);
        for (const Point& p : pts) {
            sink.put(area_.cell_of(p.x, p.y), kMarkerChar, marker_style);
        }

        builder.end_group(group);
        ++group;
    }

    draw_legend_for(sink, series_, area_, show_legend_);
    if (!title_.empty()) {
        // 与 draw() 同一口径：标题在 Margin.top 那一行，to_scene 不能另算一套。
        layout::draw_title(sink, title_, Rect{inner.x, 0.0, inner.w, 1.0});
    }
    return true;
}

void LineChart::animation_groups(std::vector<GroupProgress>& out) const {
    // 组号分配必须与 to_scene 的 begin_group **逐条对齐**：空系列在那边被
    // 跳过（不占组号），这里也必须跳过——否则第二个系列会拿到组 0 的进度。
    std::uint32_t group = 0;
    for (const Series& s : series_) {
        if (s.points.empty()) {
            continue;
        }
        out.push_back(GroupProgress{group, progress_of(s.name)});
        ++group;
    }
}

}  // namespace termchart::chart
