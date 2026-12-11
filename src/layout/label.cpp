// label.cpp —— 轴名标签实现
#include "termchart/layout/label.hpp"

#include <algorithm>
#include <cmath>

#include "internal.hpp"
#include "termchart/canvas/canvas.hpp"
#include "termchart/layout/canvas_sink.hpp"
#include "termchart/layout/sink.hpp"
#include "termchart/util/utf8.hpp"

namespace termchart::layout {
namespace {

struct Glyph {
    std::string bytes;
    std::size_t width;
};

// 按码点切开轴名（组合记号并回前一个码点，不单独占行），供竖排使用。
std::vector<Glyph> glyphs_of(std::string_view text) {
    std::vector<Glyph> out;
    for (std::size_t pos = 0; pos < text.size();) {
        const util::Utf8Decode d = util::decode(text, pos);
        if (d.consumed <= 0) break;
        pos += static_cast<std::size_t>(d.consumed);
        std::string bytes = util::to_utf8(d.cp);
        const int width = util::codepoint_width(d.cp);
        if (width == 0 && !out.empty()) {
            out.back().bytes += bytes;
            continue;
        }
        out.push_back(Glyph{std::move(bytes), static_cast<std::size_t>(width > 0 ? width : 1)});
    }
    return out;
}

}  // namespace

void draw_axis_label(Sink& sink, std::string_view text, const Rect& rect, Side side,
                     HAlign halign, const Style& style, std::size_t tick_width) {
    if (text.empty()) {
        return;
    }
    const std::size_t cells = cell_width(text);
    const double mid_y = (rect.y + rect.bottom()) / 2.0;
    switch (side) {
        case Side::Bottom: {
            const double start = align_start(rect.x, rect.right(), cells, halign);
            sink.text(Point{start, rect.bottom() + 2.0}, text, style);
            break;
        }
        case Side::Left:
        case Side::Right: {
            // 竖排在刻度带之外并留 1 列空隙：左轴名右沿 = x-3-tick_width，
            // 右轴名左沿 = right+3+tick_width。只留 1 列时 "10" 这类双字符刻度
            // 会和轴名贴在一起（"v10"），看着像被压成一行。
            const std::vector<Glyph> glyphs = glyphs_of(text);
            if (glyphs.empty()) break;
            std::size_t max_width = 1;
            for (const Glyph& g : glyphs) max_width = std::max(max_width, g.width);
            const double top = std::floor(mid_y - static_cast<double>(glyphs.size() - 1) / 2.0 + 0.5);
            const double col =
                side == Side::Left
                    ? rect.x - 3.0 - static_cast<double>(tick_width) -
                          static_cast<double>(max_width - 1)
                    : rect.right() + 3.0 + static_cast<double>(tick_width);
            for (std::size_t i = 0; i < glyphs.size(); ++i) {
                sink.text(Point{col, top + static_cast<double>(i)}, glyphs[i].bytes, style);
            }
            break;
        }
        case Side::Top:
            break;
    }
}

void draw_axis_label(canvas::Canvas& canvas, std::string_view text, const Rect& rect, Side side,
                     HAlign halign, const Style& style, std::size_t tick_width) {
    CanvasSink sink(canvas);
    draw_axis_label(sink, text, rect, side, halign, style, tick_width);
}

namespace {

// 两版抽稀的公共体：用"上一保留项的右沿"与"当前项的左沿"判定最小间隔。
// 位置版把每个标签宽度视为 0（纯按刻度间距抽），宽度版用真实标签半宽。
void thin_tick_labels_impl(const std::vector<double>& positions,
                           const std::vector<std::size_t>* widths,
                           double min_gap_cells, std::vector<std::size_t>& out) {
    out.clear();
    if (positions.empty()) {
        return;
    }
    if (!(min_gap_cells > 0.0)) {
        // 间隔非正：保留全部。
        for (std::size_t i = 0; i < positions.size(); ++i) {
            out.push_back(i);
        }
        return;
    }
    out.push_back(0);  // 始终保留第一个
    double prev_right = positions[0];
    if (widths != nullptr && !widths->empty()) {
        prev_right += static_cast<double>((*widths)[0]) / 2.0;
    }
    for (std::size_t i = 1; i < positions.size(); ++i) {
        const double half = (widths != nullptr && i < widths->size())
                                ? static_cast<double>((*widths)[i]) / 2.0
                                : 0.0;
        const double left = positions[i] - half;
        if (left - prev_right >= min_gap_cells) {
            out.push_back(i);
            prev_right = positions[i] + half;
        }
    }
}

}  // namespace

std::vector<std::size_t> thin_tick_labels(const std::vector<double>& positions,
                                          double min_gap_cells) {
    std::vector<std::size_t> out;
    thin_tick_labels_impl(positions, nullptr, min_gap_cells, out);
    return out;
}

std::vector<std::size_t> thin_tick_labels(const std::vector<double>& positions,
                                          const std::vector<std::size_t>& widths,
                                          double min_gap_cells) {
    std::vector<std::size_t> out;
    thin_tick_labels_impl(positions, &widths, min_gap_cells, out);
    return out;
}

}  // namespace termchart::layout
