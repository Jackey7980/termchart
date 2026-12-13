// vbox.cpp —— 垂直盒子：壳保留，算法委托 layout/core（S4.7）
#include "termchart/widget/vbox.hpp"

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

VBox::VBox(std::string id) : Container(std::move(id)) {}

void VBox::layout() {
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
        intrinsic_h.push_back(std::max(0, to_fixed(cb.h)));
        intrinsic_w.push_back(to_fixed(cb.w));
    }
    if (visible.empty()) {
        return;
    }

    const std::int32_t gap = to_fixed(spacing_);

    std::int32_t cursor = content.y;
    for (std::size_t i = 0; i < visible.size(); ++i) {
        const std::int32_t wanted_w = intrinsic_w[i];
        std::int32_t w = wanted_w;
        std::int32_t x = content.x;
        if (align_ == Alignment::Stretch) {
            w = content.w;
        } else if (align_ == Alignment::Center) {
            w = wanted_w;
            x = content.x + (content.w - wanted_w) / 2;
        } else if (align_ == Alignment::End) {
            w = wanted_w;
            x = content.x + content.w - wanted_w;
        }
        w = std::max(0, w);
        x = std::max(content.x, x);

        const SubRect child{x, cursor, w, intrinsic_h[i]};
        visible[i]->set_bounds(snap_once(child));
        cursor += intrinsic_h[i] + gap;
    }
    // 内容溢出视口由调用方裁剪；这里不强行压缩（与委托前行为一致）。
}

}  // namespace termchart::widget
