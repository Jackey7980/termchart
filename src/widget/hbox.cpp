// hbox.cpp —— 水平盒子：壳保留，算法委托 layout/core（S4.7）
#include "termchart/widget/hbox.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "termchart/core/unit.hpp"
#include "termchart/layout/core/box_model.hpp"
#include "termchart/layout/core/core_axis.hpp"
#include "termchart/layout/core/solver.hpp"

namespace termchart::widget {
namespace {

using termchart::core::kFixedPerUnit;

std::int32_t to_fixed(double v) noexcept {
    return static_cast<std::int32_t>(std::llround(v * static_cast<double>(kFixedPerUnit)));
}

}  // namespace

HBox::HBox(std::string id) : Container(std::move(id)) {}

void HBox::layout() {
    using namespace termchart::layout::core;

    const Rect outer = bounds();
    const SubRect outer_sub{to_fixed(outer.x), to_fixed(outer.y),
                            to_fixed(outer.w), to_fixed(outer.h)};
    BoxModel model;
    const Extent pad = Extent::from_fixed(to_fixed(padding_));
    model.padding = Edges{pad, pad, pad, pad};
    const SubRect content = content_box(outer_sub, model);

    std::vector<Widget*> visible;
    std::vector<std::int32_t> intrinsic_w;
    std::vector<std::int32_t> intrinsic_h;
    visible.reserve(children_.size());
    intrinsic_w.reserve(children_.size());
    intrinsic_h.reserve(children_.size());
    for (auto* c : children_) {
        if (!c || !c->visible()) {
            continue;
        }
        const Rect cb = c->bounds();
        visible.push_back(c);
        // 主轴保持孩子自身尺寸（hbox 不拉伸宽）；交叉轴的 Stretch 才填满。
        intrinsic_w.push_back(std::max(0, to_fixed(cb.w)));
        intrinsic_h.push_back(to_fixed(cb.h));
    }
    if (visible.empty()) {
        return;
    }

    const std::int32_t gap = to_fixed(spacing_);

    const WritingMode mode = WritingMode::Ltr;  // RTL 统一由 core_axis 收口
    std::int32_t cursor = inline_start(content, mode);
    for (std::size_t i = 0; i < visible.size(); ++i) {
        const std::int32_t wanted_h = intrinsic_h[i];
        std::int32_t h = wanted_h;
        std::int32_t y = content.y;
        if (align_ == Alignment::Stretch) {
            h = content.h;
        } else if (align_ == Alignment::Center) {
            h = wanted_h;
            y = content.y + (content.h - wanted_h) / 2;
        } else if (align_ == Alignment::End) {
            h = wanted_h;
            y = content.y + content.h - wanted_h;
        }
        h = std::max(0, h);
        y = std::max(content.y, y);

        const SubRect child{cursor, y, intrinsic_w[i], h};
        // 整帧唯一 snap 点：core 负责投影，壳只把结果写回既有 API。
        visible[i]->set_bounds(snap_once(child));
        cursor += intrinsic_w[i] + gap;
    }
}

}  // namespace termchart::widget
