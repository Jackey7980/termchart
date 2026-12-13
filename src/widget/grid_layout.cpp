// grid_layout.cpp —— 网格布局：壳保留，余数分配委托 layout/core（S4.7）
#include "termchart/widget/grid_layout.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "termchart/core/unit.hpp"
#include "termchart/layout/core/box_model.hpp"
#include "termchart/layout/core/solver.hpp"

namespace termchart::widget {
namespace {

using termchart::core::kFixedPerUnit;

std::int32_t to_fixed(double v) noexcept {
    return static_cast<std::int32_t>(std::llround(v * static_cast<double>(kFixedPerUnit)));
}

}  // namespace

GridLayout::GridLayout(std::string id) : Container(std::move(id)) {}

void GridLayout::layout() {
    using namespace termchart::layout::core;

    const Rect outer = bounds();
    const SubRect outer_sub{to_fixed(outer.x), to_fixed(outer.y),
                            to_fixed(outer.w), to_fixed(outer.h)};
    BoxModel model;
    const Extent pad = Extent::from_fixed(to_fixed(padding_));
    model.padding = Edges{pad, pad, pad, pad};
    const SubRect content = content_box(outer_sub, model);

    std::size_t visible_count = 0;
    for (auto* c : children_) {
        if (c && c->visible()) {
            ++visible_count;
        }
    }
    if (visible_count == 0 || columns_ == 0) {
        return;
    }

    const std::size_t cols = columns_;
    const std::size_t rows = (visible_count + cols - 1) / cols;
    const std::int32_t gap = to_fixed(spacing_);

    // 列权重来自组件壳（既有 API），余数分配交给 core：整帧不取整、不丢余数。
    std::vector<std::uint32_t> col_weights(cols, 1u);
    for (std::size_t c = 0; c < cols && c < weights_.size(); ++c) {
        if (weights_[c] > 0.0) {
            col_weights[c] = static_cast<std::uint32_t>(std::max(1.0, weights_[c]));
        }
    }
    const std::int32_t cols_gap = gap * static_cast<std::int32_t>(cols - 1);
    const std::int32_t available_w = std::max(0, content.w - cols_gap);
    std::vector<std::int32_t> col_widths(cols, 0);
    distribute_fixed(available_w, col_weights, col_widths);

    const std::int32_t rows_gap = gap * static_cast<std::int32_t>(rows - 1);
    const std::int32_t available_h = std::max(0, content.h - rows_gap);
    std::vector<std::uint32_t> row_weights(rows, 1u);
    std::vector<std::int32_t> row_heights(rows, 0);
    distribute_fixed(available_h, row_weights, row_heights);

    std::vector<std::int32_t> col_x(cols, content.x);
    std::int32_t cursor = content.x;
    for (std::size_t c = 0; c < cols; ++c) {
        col_x[c] = cursor;
        cursor += col_widths[c] + gap;
    }
    std::vector<std::int32_t> row_y(rows, content.y);
    cursor = content.y;
    for (std::size_t r = 0; r < rows; ++r) {
        row_y[r] = cursor;
        cursor += row_heights[r] + gap;
    }

    std::size_t idx = 0;
    for (auto* c : children_) {
        if (!c || !c->visible()) {
            continue;
        }
        const std::size_t col = idx % cols;
        const std::size_t row = idx / cols;
        const std::int32_t cell_w = col_widths[col];
        const std::int32_t cell_h = row_heights[row];

        const Rect cb = c->bounds();
        std::int32_t w = std::max(0, to_fixed(cb.w));
        std::int32_t h = std::max(0, to_fixed(cb.h));
        std::int32_t x = col_x[col];
        std::int32_t y = row_y[row];
        if (align_ == Alignment::Stretch) {
            w = cell_w;
            h = cell_h;
        } else if (align_ == Alignment::Center) {
            x += (cell_w - w) / 2;
            y += (cell_h - h) / 2;
        } else if (align_ == Alignment::End) {
            x += cell_w - w;
            y += cell_h - h;
        }
        x = std::max(content.x, x);
        y = std::max(content.y, y);

        c->set_bounds(snap_once(SubRect{x, y, w, h}));
        ++idx;
    }
}

}  // namespace termchart::widget
