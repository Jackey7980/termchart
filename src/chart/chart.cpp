// chart.cpp —— Chart 基类虚表 + 折线/柱状图共享几何辅助
#include "termchart/chart/chart.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include "termchart/canvas/primitives.hpp"
#include "termchart/canvas/scene_renderer.hpp"
#include "termchart/chart/scene_animation.hpp"
#include "termchart/layout/canvas_sink.hpp"
#include "termchart/layout/legend.hpp"
#include "termchart/layout/sink.hpp"
#include "termchart/layout/title.hpp"
#include "termchart/scale/auto_domain.hpp"
#include "termchart/scene/scene.hpp"
#include "termchart/util/math.hpp"
#include "termchart/util/utf8.hpp"

namespace termchart::chart {

Chart::~Chart() = default;

void plot_line(layout::Sink& sink, Point a, Point b, char32_t cp, const Style& style) {
    // 与 Canvas::draw_line 用同一个格点原语（canvas::line_points）：终端字符与
    // Scene 文本逐格一致，不会出现"终端是斜线、导出是直线"。
    for (const Point& p : canvas::line_points(a, b)) {
        sink.put(p, cp, style);
    }
}

void plot_fill(layout::Sink& sink, const Rect& rect, char32_t cp, const Style& style) {
    if (!(rect.w > 0.0) || !(rect.h > 0.0)) {
        return;
    }
    const auto col_begin = static_cast<std::int64_t>(std::floor(rect.x));
    const auto col_end = static_cast<std::int64_t>(std::floor(rect.right()));
    const auto row_begin = static_cast<std::int64_t>(std::floor(rect.y));
    const auto row_end = static_cast<std::int64_t>(std::floor(rect.bottom()));
    if (col_end <= col_begin || row_end <= row_begin) {
        return;
    }
    // 行内连续同字形合并成一次 text：一列一列铺会生成成百上千个 TextOp。
    const std::string unit = util::to_utf8(cp);
    std::string row;
    row.reserve(unit.size() * static_cast<std::size_t>(col_end - col_begin));
    for (std::int64_t col = col_begin; col < col_end; ++col) {
        row += unit;
    }
    for (std::int64_t r = row_begin; r < row_end; ++r) {
        sink.text(Point{static_cast<double>(col_begin), static_cast<double>(r)}, row, style);
    }
}

void Chart::draw(DrawContext ctx) {
    // 唯一绘制通路：Scene 是几何的真源，Canvas 只是它的一种光栅化结果。
    // 图种不再持有第二份"直接往字符格落笔"的几何——那一份会和 Scene 慢慢漂移，
    // 于是终端看着对、导出却错位。开关（网格/轴/图例/标题、样式覆盖）由
    // SceneSink 按通道消费，这里只负责把 Scene 交给光栅器。
    scene::Scene scene;
    if (!to_scene(scene, ctx.canvas.width(), ctx.canvas.height(), ctx)) {
        return;  // 图种明确说"这次画不出来"就保持画布原样，不要半成品
    }
    // 动画是 Scene 的**后处理**：按组进度截断已经生成好的几何。
    // 图种只声明"哪些组可以动"，不参与截断，这样每个图种都不必各写一遍进度逻辑。
    std::vector<GroupProgress> groups;
    animation_groups(groups);
    apply_animation(scene, groups);
    canvas::render_scene(scene, ctx.canvas);
}

void Chart::add_animation(std::string name, AnimationTrack track) {
    // 时长/延迟净化：非有限值在比较里会"全部为假"，静默变成永不完成/立即完成，
    // 所以在入口就归一成有限数，下游不必重复防。
    if (!util::is_finite(track.duration)) {
        track.duration = 0.0;
    }
    if (!util::is_finite(track.delay) || track.delay < 0.0) {
        track.delay = 0.0;
    }
    // 重建状态而不是只改配置：同名重登记是"覆盖"，应该从头再播。
    tracks_.insert_or_assign(std::move(name), AnimationState{track});
}

void Chart::add_animation(std::string name, double duration_seconds, Easing easing,
                          double delay) {
    add_animation(std::move(name), AnimationTrack{duration_seconds, delay, easing});
}

void Chart::clear_animations() noexcept {
    tracks_.clear();
    ticking_ = false;
}

void Chart::tick(double now_seconds) noexcept {
    if (!util::is_finite(now_seconds)) {
        return;
    }
    double dt = 0.0;
    if (!ticking_) {
        clock_origin_ = now_seconds;  // 首帧即起点：省掉"必须先 start"的隐式约定
        ticking_ = true;
    } else {
        dt = now_seconds - clock_now_;
        if (!(dt > 0.0)) {
            dt = 0.0;  // 同一时刻重复 tick / 时钟回拨：不推进（累计 dt 不会被倒退）
        }
    }
    clock_now_ = now_seconds;
    // dt == 0 也会把状态切成"已启动"：首帧 tick 之后进度必须是 0，而不是 1。
    for (auto& entry : tracks_) {
        entry.second.tick(dt);
    }
}

void Chart::restart_animations(double now_seconds) noexcept {
    if (!util::is_finite(now_seconds)) {
        return;
    }
    clock_origin_ = now_seconds;
    clock_now_ = now_seconds;
    ticking_ = true;
    for (auto& entry : tracks_) {
        entry.second.reset();
        entry.second.tick(0.0);  // 立即启动：restart 之后进度应为 0，不是 1
    }
}

double Chart::progress_of(const std::string& name) const noexcept {
    if (tracks_.empty() || !ticking_) {
        return 1.0;  // 没登记 / 没起跑：静态图，行为与加入动画之前一致
    }
    const auto it = tracks_.find(name);
    if (it == tracks_.end()) {
        return 1.0;  // 没登记的组一律全显示（不能因为别人有动画就消失）
    }
    return it->second.progress();
}

bool Chart::animating() const noexcept {
    if (tracks_.empty() || !ticking_) {
        return false;
    }
    for (const auto& entry : tracks_) {
        if (!entry.second.finished()) {
            return true;
        }
    }
    return false;
}

void Chart::animation_groups(std::vector<GroupProgress>& /*out*/) const {
    // 默认：该图种不提供"组 → 进度"映射（to_scene 可能是 false，也可能
    // 是一个不该被动画改写的 Scene）。apply_animation 收到空表即原样返回。
}

void data_bounds(const std::vector<Series>& series, double& xmin, double& xmax,
                 double& ymin, double& ymax) {
    xmin = ymin = std::numeric_limits<double>::infinity();
    xmax = ymax = -std::numeric_limits<double>::infinity();
    for (const auto& s : series) {
        for (const Point& p : s.points) {
            xmin = std::min(xmin, p.x);
            xmax = std::max(xmax, p.x);
            ymin = std::min(ymin, p.y);
            ymax = std::max(ymax, p.y);
        }
    }
}

layout::PlotArea make_area(canvas::Canvas& canvas, const layout::Margin& margin,
                           double xmin, double xmax, double ymin, double ymax,
                           bool auto_domain, bool include_zero,
                           std::optional<scale::Domain> y_override) {
    return make_area(canvas.width(), canvas.height(), margin, xmin, xmax, ymin, ymax,
                     auto_domain, include_zero, y_override);
}

layout::PlotArea make_area(std::uint32_t width, std::uint32_t height,
                           const layout::Margin& margin, double xmin, double xmax,
                           double ymin, double ymax, bool auto_domain, bool include_zero,
                           std::optional<scale::Domain> y_override) {
    const double w = static_cast<double>(width);
    const double h = static_cast<double>(height);
    if (!auto_domain) {
        return layout::PlotArea(w, h, margin, xmin, xmax, ymin, ymax);
    }
    const scale::Domain xd = scale::nice_domain(xmin, xmax, false);
    if (y_override.has_value()) {
        // Y 用权威域、X 保持原有 nice 规整——调用方只买"轴域不许取极值"这一项，
        // 不该顺带改掉 X 的外观。退化/非有限域当没给（否则比例尺 span=0 → 除零）。
        const double lo = y_override->min;
        const double hi = y_override->max;
        if (std::isfinite(lo) && std::isfinite(hi) && hi > lo) {
            return layout::PlotArea(w, h, margin, xd.min, xd.max, lo, hi);
        }
    }
    const scale::Domain yd = scale::nice_domain(ymin, ymax, include_zero);
    return layout::PlotArea(w, h, margin, xd.min, xd.max, yd.min, yd.max);
}

void draw_legend_for(layout::Sink& sink, const std::vector<Series>& series,
                     const layout::PlotArea& area, bool show) {
    if (!show || series.empty()) {
        return;
    }
    std::vector<layout::LegendEntry> entries;
    entries.reserve(series.size());
    for (const auto& s : series) {
        entries.push_back(layout::LegendEntry{s.name, s.color});
    }
    const Rect inner = area.inner_rect();
    const Rect legend_rect{inner.x, 0.0, inner.w, 1.0};
    layout::draw_legend(sink, entries, legend_rect, layout::HAlign::Left);
}

void draw_legend_for(canvas::Canvas& canvas, const std::vector<Series>& series,
                     const layout::PlotArea& area, bool show) {
    layout::CanvasSink sink(canvas);
    draw_legend_for(sink, series, area, show);
}

void draw_title_for(layout::Sink& sink, std::string_view title,
                    const layout::PlotArea& area) {
    const Rect inner = area.inner_rect();
    layout::draw_title(sink, title, Rect{inner.x, 0.0, inner.w, 1.0});
}

void draw_title_for(canvas::Canvas& canvas, std::string_view title,
                    const layout::PlotArea& area) {
    layout::CanvasSink sink(canvas);
    draw_title_for(sink, title, area);
}

}  // namespace termchart::chart
