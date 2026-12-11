// radar.cpp —— 雷达图实现（蛛网与数据多边形都走 DDA 线段离散）
#include "termchart/chart/polar/radar.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "termchart/canvas/primitives.hpp"
#include "termchart/layout/legend.hpp"
#include "termchart/layout/title.hpp"
#include "termchart/util/math.hpp"
#include "termchart/util/wcwidth.hpp"

#include "termchart/chart/scene_sink.hpp"

namespace termchart::chart {
namespace {

constexpr double kTwoPi = 2.0 * util::kPi;

struct PolarFrame {
    Point center;
    double rx = 0.0;
    double ry = 0.0;
};

PolarFrame make_frame(const Rect& inner) noexcept {
    return PolarFrame{inner.center(), inner.w / 2.0, inner.h / 2.0};
}

// 图表角（第 i 根轴的扫角）→ 格坐标：画布 y 向下为正，故 sin 取负。
Point polar_cell(const PolarFrame& f, double rnorm, double swept, double start_rad,
                 bool clockwise) noexcept {
    const double ma = clockwise ? (start_rad - swept) : (start_rad + swept);
    return Point{f.center.x + rnorm * f.rx * std::cos(ma),
                 f.center.y - rnorm * f.ry * std::sin(ma)};
}

void draw_segment(canvas::Canvas& canvas, Point from, Point to, char32_t ch,
                  const Style& st) {
    for (const Point& p : canvas::line_points(from, to)) {
        canvas.put(p, ch, st);
    }
}

struct LabelBands {
    double left = 0.0;
    double right = 0.0;
    double top = 0.0;
    double bottom = 0.0;
};

// 轴标签要占的横向带宽。标签画在轴尖外侧，若不从半径里扣掉这条带，
// 最右那根轴的标签会整段落到画布外——字符被 canvas 裁掉，只剩开头一两个字
// （"color" 看起来是 "co"），这就是"标签被遮住、根本看不到"的来源。
LabelBands label_bands(const std::vector<std::string>& labels, std::size_t n,
                       double start_rad, bool clockwise) noexcept {
    LabelBands bands;
    if (n == 0 || labels.empty()) {
        return bands;
    }
    const double slot = kTwoPi / static_cast<double>(n);
    for (std::size_t i = 0; i < n && i < labels.size(); ++i) {
        if (labels[i].empty()) {
            continue;
        }
        const double ma = clockwise ? (start_rad - slot * static_cast<double>(i))
                                    : (start_rad + slot * static_cast<double>(i));
        const double w = static_cast<double>(util::display_width(labels[i]));
        const double c = std::cos(ma);
        if (c > 0.35) {
            bands.right = std::max(bands.right, w + 3.0);
        } else if (c < -0.35) {
            bands.left = std::max(bands.left, w + 3.0);
        } else {
            // 近垂直的轴：标签整行落在轴尖上方/下方，得预留一行，
            // 否则文字会压住蛛网最外侧的顶点（顶端看起来像被切掉）。
            bands.top = 1.0;
            bands.bottom = 1.0;
        }
    }
    return bands;
}

// 标签落格：右侧轴贴轴尖右边，左侧轴让文字右沿停在轴尖左一格，
// 正上/正下水平居中；最后夹进画布，保证整段文字都可见。
Point label_cell(const PolarFrame& f, double swept, double start_rad, bool clockwise,
                 std::size_t text_w, std::uint32_t canvas_w,
                 std::uint32_t canvas_h) noexcept {
    const Point at = polar_cell(f, 1.0, swept, start_rad, clockwise);
    const double dx = at.x - f.center.x;
    const double w = static_cast<double>(text_w);
    double x = at.x + 3.0;
    double y = at.y;
    if (dx < -f.rx * 0.35) {
        x = at.x - w - 2.0;  // 左侧轴：文字右沿与轴尖之间空两格
    } else if (std::abs(dx) <= f.rx * 0.35) {
        // 近垂直的轴：水平居中，并整行让到轴尖上方/下方那一行，
        // 否则文字压住蛛网最外侧的顶点。左右两侧的轴不参与这个位移，
        // 否则同高的两条标签会错开一行。
        x = at.x - (w - 1.0) / 2.0;
        const double dy = at.y - f.center.y;
        if (dy < -f.ry * 0.35) {
            y = at.y - 1.0;
        } else if (dy > f.ry * 0.35) {
            y = at.y + 1.0;
        }
    }
    // 取最近的一格：canvas 的落格是 floor，直接喂浮点会让 5.999999 与 6.000001
    // 落到相邻两行，左右两侧本该对称的标签就错开一行。
    const double max_x = static_cast<double>(canvas_w) - w;
    x = std::clamp(std::floor(x + 0.5), 0.0, std::max(0.0, max_x));
    y = std::clamp(std::floor(y + 0.5), 0.0,
                   std::max(0.0, static_cast<double>(canvas_h) - 1.0));
    return Point{x, y};
}

}  // namespace

void RadarChart::set_values(std::vector<double> values, std::vector<std::string> labels) {
    values_ = std::move(values);
    labels_ = std::move(labels);
}

void RadarChart::draw(DrawContext ctx) {
    const std::size_t n = values_.size();
    if (n < 3) {
        return;  // 少于 3 根轴不成多边形
    }
    double vmax = 0.0;
    for (double v : values_) {
        if (std::isfinite(v)) {
            vmax = std::max(vmax, v);
        }
    }
    if (!(vmax > 0.0)) {
        vmax = 1.0;  // 全零数据：蛛网照画，数据多边形缩在中心
    }

    const layout::Margin m{margin_top_, margin_right_, margin_bottom_, margin_left_};
    const Rect inner{m.left, m.top,
                     static_cast<double>(ctx.canvas.width()) - m.left - m.right,
                     static_cast<double>(ctx.canvas.height()) - m.top - m.bottom};
    if (inner.w < 3.0 || inner.h < 3.0) {
        return;
    }
    const double start_rad = util::deg_to_rad(options_.start_angle);
    const double slot = kTwoPi / static_cast<double>(n);
    const LabelBands bands = label_bands(labels_, n, start_rad, options_.clockwise);
    const Rect plot{inner.x + bands.left, inner.y + bands.top,
                    inner.w - bands.left - bands.right,
                    inner.h - bands.top - bands.bottom};
    if (plot.w < 3.0 || plot.h < 3.0) {
        return;
    }
    const PolarFrame f = make_frame(plot);

    const Style web_style = Style{}.set_fg(default_color(DefaultColor::Muted));
    const Style data_style = Style{}.set_fg(color_);

    // 蛛网：3 层环（1/3、2/3、1 半径处的多边形）+ 每根轴的射线。
    if (ctx.draw_grid) {
        for (const double ring : {1.0 / 3.0, 2.0 / 3.0, 1.0}) {
            for (std::size_t i = 0; i < n; ++i) {
                const double swept = slot * static_cast<double>(i);
                const Point from = polar_cell(f, ring, swept, start_rad, options_.clockwise);
                const Point to =
                    polar_cell(f, ring, swept + slot, start_rad, options_.clockwise);
                draw_segment(ctx.canvas, from, to, U'\u00B7', web_style);  // ·
            }
        }
        for (std::size_t i = 0; i < n; ++i) {
            const Point tip = polar_cell(f, 1.0, slot * static_cast<double>(i),
                                         start_rad, options_.clockwise);
            draw_segment(ctx.canvas, f.center, tip, U'\u00B7', web_style);
        }
    }

    // 数据多边形：'•' 描边 + '●' 顶点。
    std::vector<Point> data_cells;
    data_cells.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double v = std::isfinite(values_[i]) ? values_[i] : 0.0;
        const double rnorm = std::clamp(v / vmax, 0.0, 1.0);
        data_cells.push_back(polar_cell(f, rnorm, slot * static_cast<double>(i),
                                        start_rad, options_.clockwise));
    }
    for (std::size_t i = 0; i < n; ++i) {
        draw_segment(ctx.canvas, data_cells[i], data_cells[(i + 1) % n], U'\u2022',
                     data_style);
    }
    for (const Point& p : data_cells) {
        ctx.canvas.put(p, U'\u25CF', data_style);
    }

    // 轴标签：落在绘图区外侧预留的标签带里，整段文字都留在画布内。
    for (std::size_t i = 0; i < n && i < labels_.size(); ++i) {
        if (labels_[i].empty()) {
            continue;
        }
        const Point at =
            label_cell(f, slot * static_cast<double>(i), start_rad, options_.clockwise,
                       static_cast<std::size_t>(util::display_width(labels_[i])),
                       ctx.canvas.width(), ctx.canvas.height());
        ctx.canvas.draw_text(at, labels_[i], Style{});
    }

    if (options_.show_legend && ctx.draw_legend) {
        const std::vector<layout::LegendEntry> entries{
            layout::LegendEntry{name_, color_}};
        const Rect legend_rect{inner.x, 0.0, inner.w, 1.0};
        layout::draw_legend(ctx.canvas, entries, legend_rect, layout::HAlign::Left);
    }
    if (ctx.draw_title && !title_.empty()) {
        layout::draw_title(ctx.canvas, title_, Rect{inner.x, 0.0, inner.w, 1.0});
    }
}

bool RadarChart::to_scene(scene::Scene& out, std::uint32_t width,
                           std::uint32_t height) const {
    const std::size_t n = values_.size();
    if (n < 3) {
        return true;  // 少于 3 根轴不成多边形
    }
    double vmax = 0.0;
    for (double v : values_) {
        if (std::isfinite(v)) {
            vmax = std::max(vmax, v);
        }
    }
    if (!(vmax > 0.0)) {
        vmax = 1.0;  // 全零数据：蛛网照画，数据多边形缩在中心
    }

    const layout::Margin m{margin_top_, margin_right_, margin_bottom_, margin_left_};
    const Rect inner{m.left, m.top,
                     static_cast<double>(width) - m.left - m.right,
                     static_cast<double>(height) - m.top - m.bottom};
    if (inner.w < 3.0 || inner.h < 3.0) {
        return true;
    }
    const double start_rad = util::deg_to_rad(options_.start_angle);
    const double slot = kTwoPi / static_cast<double>(n);
    const LabelBands bands = label_bands(labels_, n, start_rad, options_.clockwise);
    const Rect plot{inner.x + bands.left, inner.y + bands.top,
                    inner.w - bands.left - bands.right,
                    inner.h - bands.top - bands.bottom};
    if (plot.w < 3.0 || plot.h < 3.0) {
        return true;
    }
    const PolarFrame f = make_frame(plot);

    const Style web_style = Style{}.set_fg(default_color(DefaultColor::Muted));
    const Style data_style = Style{}.set_fg(color_);

    SceneSink sink(out);
    scene::SceneBuilder& b = sink.builder();
    b.begin_group(0);

    // 蛛网：3 层环（多边形）+ 每根轴的射线（与 draw() 一致）。
    for (const double ring : {1.0 / 3.0, 2.0 / 3.0, 1.0}) {
        for (std::size_t i = 0; i < n; ++i) {
            const double swept = slot * static_cast<double>(i);
            const Point from = polar_cell(f, ring, swept, start_rad, options_.clockwise);
            const Point to =
                polar_cell(f, ring, swept + slot, start_rad, options_.clockwise);
            for (const Point& p : canvas::line_points(from, to)) {
                sink.put(p, U'\u00B7', web_style);
            }
        }
    }
    for (std::size_t i = 0; i < n; ++i) {
        const Point tip = polar_cell(f, 1.0, slot * static_cast<double>(i),
                                     start_rad, options_.clockwise);
        for (const Point& p : canvas::line_points(f.center, tip)) {
            sink.put(p, U'\u00B7', web_style);
        }
    }

    // 数据多边形：'•' 描边 + '●' 顶点。
    std::vector<Point> data_cells;
    data_cells.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double v = std::isfinite(values_[i]) ? values_[i] : 0.0;
        const double rnorm = std::clamp(v / vmax, 0.0, 1.0);
        data_cells.push_back(polar_cell(f, rnorm, slot * static_cast<double>(i),
                                        start_rad, options_.clockwise));
    }
    for (std::size_t i = 0; i < n; ++i) {
        for (const Point& p :
             canvas::line_points(data_cells[i], data_cells[(i + 1) % n])) {
            sink.put(p, U'\u2022', data_style);
        }
    }
    for (const Point& p : data_cells) {
        sink.put(p, U'\u25CF', data_style);
    }

    // 轴标签：与 draw() 同一口径，落在预留标签带内。
    for (std::size_t i = 0; i < n && i < labels_.size(); ++i) {
        if (labels_[i].empty()) {
            continue;
        }
        const Point at =
            label_cell(f, slot * static_cast<double>(i), start_rad, options_.clockwise,
                       static_cast<std::size_t>(util::display_width(labels_[i])), width,
                       height);
        sink.text(at, labels_[i], Style{});
    }

    if (options_.show_legend) {
        const std::vector<layout::LegendEntry> entries{
            layout::LegendEntry{name_, color_}};
        const Rect legend_rect{inner.x, 0.0, inner.w, 1.0};
        layout::draw_legend(sink, entries, legend_rect, layout::HAlign::Left);
    }
    if (!title_.empty()) {
        layout::draw_title(sink, title_, Rect{inner.x, 0.0, inner.w, 1.0});
    }
    b.end_group(0);
    return true;
}

}  // namespace termchart::chart
