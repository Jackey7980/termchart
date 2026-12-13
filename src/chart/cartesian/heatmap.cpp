// heatmap.cpp —— 笛卡尔热力图实现（先算网格，再逐格上色）
#include "termchart/chart/cartesian/heatmap.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "termchart/canvas/canvas.hpp"
#include "termchart/core/rgb.hpp"
#include "termchart/detail/block_chars.hpp"
#include "termchart/layout/axis.hpp"
#include "termchart/layout/grid.hpp"
#include "termchart/chart/scene_sink.hpp"
#include "termchart/layout/title.hpp"
#include "termchart/scale/ticks.hpp"

namespace termchart::chart {
namespace {

constexpr int kMaxGridDim = 128;  // 每个方向的格数上限，防病态输入爆内存

// 归一化计数 t → 密度字符（1×1 块）：点数越多越"实"。最低档也**非空格**，否则
// "有点但很少"的格会与"无数据"无法区分。
char32_t heat_char(double t) noexcept {
    constexpr char32_t kLevels[4] = {detail::kLightShade, detail::kMediumShade,
                                     detail::kDarkShade, detail::kFullBlock};
    int idx = static_cast<int>(t * 4.0);
    idx = std::clamp(idx, 0, 3);
    return kLevels[static_cast<std::size_t>(idx)];
}

// 水平色标：在内框上方行画一条从冷到热的色带 + 名称，帮助读者把颜色读回数量。
// 字形/文本走 Sink 抽象（canvas 是一条真彩带，Scene 则是一串 TextOp）。
void draw_colorbar(layout::Sink& sink, const Rect& inner, color::ColormapKind kind,
                   const std::string& name) {
    const int len = static_cast<int>(std::min(24.0, inner.w));
    if (len < 1) {
        return;
    }
    const double x0 = std::floor(inner.x);
    for (int i = 0; i < len; ++i) {
        const double t = len <= 1 ? 0.0
                                  : static_cast<double>(i) / static_cast<double>(len - 1);
        const Rgb rgb = color::sample(kind, t);
        sink.put(Point{x0 + static_cast<double>(i), 0.0}, detail::kFullBlock,
                 Style{}.set_fg(Color::rgb(rgb.r, rgb.g, rgb.b)));
    }
    if (!name.empty()) {
        sink.text(Point{x0 + static_cast<double>(len) + 1.0, 0.0}, name, Style{});
    }
}

}  // namespace

void HeatmapChart::set_values(std::vector<Point> points, color::ColormapKind kind,
                              std::string name) {
    points_ = std::move(points);
    kind_ = kind;
    name_ = std::move(name);
}

bool HeatmapChart::to_scene(scene::Scene& out, std::uint32_t width,
                             std::uint32_t height, const SceneOptions& opts) const {
    std::vector<Point> pts;
    pts.reserve(points_.size());
    for (const Point& p : points_) {
        if (std::isfinite(p.x) && std::isfinite(p.y)) {
            pts.push_back(p);
        }
    }
    if (pts.empty()) {
        return true;
    }

    double xmin = pts.front().x, xmax = pts.front().x, ymin = pts.front().y, ymax = pts.front().y;
    for (const Point& p : pts) {
        xmin = std::min(xmin, p.x);
        xmax = std::max(xmax, p.x);
        ymin = std::min(ymin, p.y);
        ymax = std::max(ymax, p.y);
    }
    if (!(xmax > xmin)) xmax = xmin + 1.0;
    if (!(ymax > ymin)) ymax = ymin + 1.0;
    const double span_x = xmax - xmin;
    const double span_y = ymax - ymin;

    double step_x = cell_size_;
    double step_y = cell_size_;
    if (!(step_x > 0.0) || !(step_y > 0.0)) {
        const double k = std::ceil(std::sqrt(static_cast<double>(pts.size())));
        const double steps = std::clamp(k, 1.0, static_cast<double>(kMaxGridDim));
        step_x = span_x / steps;
        step_y = span_y / steps;
    }
    const int cols = std::clamp(static_cast<int>(std::ceil(span_x / step_x)), 1, kMaxGridDim);
    const int rows = std::clamp(static_cast<int>(std::ceil(span_y / step_y)), 1, kMaxGridDim);
    const double cell_w = span_x / static_cast<double>(cols);
    const double cell_h = span_y / static_cast<double>(rows);

    const auto dim_cols = static_cast<std::size_t>(cols);
    const auto dim_rows = static_cast<std::size_t>(rows);
    std::vector<std::size_t> count(dim_cols * dim_rows, 0);
    for (const Point& p : pts) {
        const int col = std::clamp(static_cast<int>(std::floor((p.x - xmin) / cell_w)), 0, cols - 1);
        const int row = std::clamp(static_cast<int>(std::floor((p.y - ymin) / cell_h)), 0, rows - 1);
        ++count[static_cast<std::size_t>(row) * dim_cols + static_cast<std::size_t>(col)];
    }
    std::size_t max_count = 0;
    for (std::size_t c : count) {
        max_count = std::max(max_count, c);
    }
    if (max_count == 0) {
        return true;
    }

    const layout::Margin m{margin_top_, margin_right_, margin_bottom_, margin_left_};
    area_ = make_area(width, height, m, xmin, xmax, ymin, ymax, false, false);
    const std::vector<double> xticks = scale::ticks_for(area_.x_scale());
    const std::vector<double> yticks = scale::ticks_for(area_.y_scale());

    SceneSink sink(out, opts);
    layout::draw_grid(sink, area_, xticks, yticks,
                      Style{}.set_fg(default_color(DefaultColor::Muted)));

    const Rect inner = area_.inner_rect();
    scene::SceneBuilder& b = sink.builder();
    b.begin_group(0);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const std::size_t idx =
                static_cast<std::size_t>(row) * dim_cols + static_cast<std::size_t>(col);
            const std::size_t c = count[idx];
            if (c == 0) {
                continue;
            }
            const double dx0 = xmin + cell_w * static_cast<double>(col);
            const double dy0 = ymin + cell_h * static_cast<double>(row);
            const double px0 = area_.x_scale().forward(dx0);
            const double px1 = area_.x_scale().forward(dx0 + cell_w);
            const double py0 = area_.y_scale().forward(dy0 + cell_h);
            const double py1 = area_.y_scale().forward(dy0);
            const Rect cell_rect = Rect{px0, py0, px1 - px0, py1 - py0}.intersection(inner);
            if (cell_rect.empty()) {
                continue;
            }
            const double t = static_cast<double>(c) / static_cast<double>(max_count);
            const Rgb rgb = color::sample(kind_, t);
            // 密度用"字形 × 颜色"双重编码：16 色终端里颜色分不出 5 档，靠 ░▒▓█ 才看得清。
            plot_fill(sink, cell_rect, heat_char(t), Style{}.set_fg(Color::rgb(rgb.r, rgb.g, rgb.b)));
        }
    }

    layout::draw_axis_x(sink, area_, xticks, "x", Style{});
    layout::draw_axis_y(sink, area_, yticks, "y", Style{});

    if (show_legend_) {
        draw_colorbar(sink, inner, kind_, name_);
    }
    if (!title_.empty()) {
        layout::draw_title(sink, title_, Rect{inner.x, 0.0, inner.w, 1.0});
    }
    b.end_group(0);
    return true;
}

}  // namespace termchart::chart
