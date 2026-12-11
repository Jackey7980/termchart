// connector.cpp —— 三种折线落笔方式的实现
#include "termchart/canvas/connector.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "termchart/detail/box_chars.hpp"

namespace termchart::canvas {

namespace {

// 盲文点位：table[列][行] -> 位掩码（列 0/1，行 0..3）。
constexpr std::uint8_t kBrailleBits[2][4] = {
    {0x01, 0x02, 0x04, 0x40},
    {0x08, 0x10, 0x20, 0x80},
};

constexpr std::uint8_t kHalfTop = 0x01;
constexpr std::uint8_t kHalfBottom = 0x02;

struct Resolution {
    int cols = 1;  // 一格内的横向子像素数
    int rows = 1;  // 一格内的纵向子像素数
};

Resolution resolution_of(ConnectorStyle style) noexcept {
    switch (style) {
        case ConnectorStyle::Braille:
            return Resolution{2, 4};
        case ConnectorStyle::HalfBlock:
            return Resolution{1, 2};
        case ConnectorStyle::Glyph:
            break;
    }
    return Resolution{1, 1};
}

char32_t segment_char(Point a, Point b) noexcept {
    if (a.y == b.y) {
        return U'\u2500';  // ─
    }
    if (a.x == b.x) {
        return U'\u2502';  // │
    }
    const bool down = (b.y > a.y) == (b.x > a.x);
    return down ? U'\u2572' : U'\u2571';  // ╲ / ╱
}

// 子像素掩码 -> 字符。半块三档只有 ▀ / ▄ / █。
char32_t glyph_for(ConnectorStyle style, std::uint8_t bits) noexcept {
    if (style == ConnectorStyle::HalfBlock) {
        if (bits == (kHalfTop | kHalfBottom)) {
            return U'\u2588';  // █
        }
        return bits == kHalfTop ? U'\u2580' : U'\u2584';  // ▀ / ▄
    }
    return static_cast<char32_t>(0x2800 + bits);  // 盲文空白是 U+2800
}

}  // namespace

ConnectorLayer::ConnectorLayer(Canvas& canvas, ConnectorStyle style)
    : canvas_(&canvas),
      style_(style),
      width_(canvas.width()),
      height_(canvas.height()) {
    if (style_ != ConnectorStyle::Glyph && width_ > 0 && height_ > 0) {
        cells_.assign(static_cast<std::size_t>(width_) * height_, MaskCell{});
    }
}

ConnectorLayer::~ConnectorLayer() { flush(); }

void ConnectorLayer::draw_axis_run(std::span<const Point> points, const Style& style) {
    if (points.size() < 2) {
        return;
    }
    const std::vector<Point> line(points.begin(), points.end());
    canvas_->draw_polyline(line, ::termchart::detail::BoxWeight::Light, U'*', style);
}

void ConnectorLayer::polyline(std::span<const Point> points, const Style& style) {
    if (canvas_ == nullptr || points.size() < 2) {
        return;
    }
    // 连续的轴对齐段攒成一趟交给 draw_polyline，拐角才会合成 ┌┐└┘├┤┬┴┼。
    std::vector<Point> run;
    const auto flush_run = [&] {
        draw_axis_run(run, style);
        run.clear();
    };
    for (std::size_t i = 1; i < points.size(); ++i) {
        const Point a = points[i - 1];
        const Point b = points[i];
        if (a.x == b.x || a.y == b.y) {
            if (run.empty()) {
                run.push_back(a);
            }
            run.push_back(b);
        } else {
            flush_run();
            segment(a, b, style);
        }
    }
    flush_run();
}

void ConnectorLayer::segment(Point a, Point b, const Style& style) {
    if (canvas_ == nullptr) {
        return;
    }
    if (a.x == b.x || a.y == b.y) {
        const Point ends[2] = {a, b};
        draw_axis_run(std::span<const Point>(ends, 2), style);
        return;
    }
    if (style_ == ConnectorStyle::Glyph) {
        canvas_->draw_line(a, b, segment_char(a, b), style);
        return;
    }
    mark(a, b, style);
}

void ConnectorLayer::mark(Point a, Point b, const Style& style) {
    const Resolution res = resolution_of(style_);
    if (cells_.empty()) {
        return;
    }
    // Bresenham 走在子像素栅格上：相邻两次落点必然共边，不会出现断点。
    int x0 = static_cast<int>(std::lround(a.x * res.cols));
    int y0 = static_cast<int>(std::lround(a.y * res.rows));
    const int x1 = static_cast<int>(std::lround(b.x * res.cols));
    const int y1 = static_cast<int>(std::lround(b.y * res.rows));
    const int dx = std::abs(x1 - x0);
    const int dy = std::abs(y1 - y0);
    const int step_x = x0 < x1 ? 1 : -1;
    const int step_y = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        if (x0 >= 0 && y0 >= 0) {
            const auto cy = static_cast<std::uint32_t>(y0) / static_cast<std::uint32_t>(res.rows);
            const auto cx = static_cast<std::uint32_t>(x0) / static_cast<std::uint32_t>(res.cols);
            if (cx < width_ && cy < height_) {
                const int sub_col = x0 - static_cast<int>(cx) * res.cols;
                const int sub_row = y0 - static_cast<int>(cy) * res.rows;
                std::uint8_t bit = 0;
                if (style_ == ConnectorStyle::HalfBlock) {
                    bit = sub_row == 0 ? kHalfTop : kHalfBottom;
                } else {
                    bit = kBrailleBits[sub_col][sub_row];
                }
                MaskCell& cell = cells_[static_cast<std::size_t>(cy) * width_ + cx];
                if (cell.bits == 0) {
                    cell.style = style;
                }
                cell.bits = static_cast<std::uint8_t>(cell.bits | bit);
            }
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x0 += step_x;
        }
        if (e2 < dx) {
            err += dx;
            y0 += step_y;
        }
    }
}

void ConnectorLayer::flush() {
    if (canvas_ == nullptr || cells_.empty()) {
        return;
    }
    for (std::uint32_t y = 0; y < height_; ++y) {
        for (std::uint32_t x = 0; x < width_; ++x) {
            const MaskCell& cell = cells_[static_cast<std::size_t>(y) * width_ + x];
            if (cell.bits == 0) {
                continue;
            }
            canvas_->put(Point{static_cast<double>(x), static_cast<double>(y)},
                         glyph_for(style_, cell.bits), cell.style);
        }
    }
    cells_.clear();
}

}  // namespace termchart::canvas
