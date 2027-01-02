// @concept C-09 —— 本文件落地：content / padding / border / margin（规格 1.17.2 / 1.18.2，header-only）
// box_model.hpp —— content / padding / border / margin（规格 1.17.2 / 1.18.2，header-only）
//   调用：Edges::horizontal()/vertical()/outer_w()/outer_h()/content_w()/content_h()（外框尺寸 = content + padding + border + margin）；已知外框能装下的 content 尺寸；不会小于 0。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_LAYOUT_CORE_BOX_MODEL_HPP
#define TERMCHART_LAYOUT_CORE_BOX_MODEL_HPP

#include "termchart/core/sub_rect.hpp"
#include "termchart/layout/core/constraints.hpp"

namespace termchart::layout::core {

struct Edges {
    Extent top{};
    Extent right{};
    Extent bottom{};
    Extent left{};

    [[nodiscard]] constexpr Extent horizontal() const noexcept { return left + right; }
    [[nodiscard]] constexpr Extent vertical() const noexcept { return top + bottom; }
};

struct BoxModel {
    Edges padding;
    Edges border;
    Edges margin;

    // 外框尺寸 = content + padding + border + margin。
    [[nodiscard]] constexpr Extent outer_w(Extent content_w) const noexcept {
        return content_w + padding.horizontal() + border.horizontal() + margin.horizontal();
    }
    [[nodiscard]] constexpr Extent outer_h(Extent content_h) const noexcept {
        return content_h + padding.vertical() + border.vertical() + margin.vertical();
    }
    // 已知外框能装下的 content 尺寸；不会小于 0。
    [[nodiscard]] constexpr Extent content_w(Extent outer) const noexcept {
        const std::int32_t total = (padding.horizontal() + border.horizontal() + margin.horizontal()).fixed();
        const std::int32_t left = outer.fixed() - total;
        return Extent::from_fixed(left > 0 ? left : 0);
    }
    [[nodiscard]] constexpr Extent content_h(Extent outer) const noexcept {
        const std::int32_t total = (padding.vertical() + border.vertical() + margin.vertical()).fixed();
        const std::int32_t left = outer.fixed() - total;
        return Extent::from_fixed(left > 0 ? left : 0);
    }
};

// 从外框扣掉 margin + border + padding，得到 content box。
[[nodiscard]] constexpr SubRect content_box(const SubRect& outer, const BoxModel& model) noexcept {
    const std::int32_t mx = (model.margin.left + model.border.left + model.padding.left).fixed();
    const std::int32_t my = (model.margin.top + model.border.top + model.padding.top).fixed();
    const std::int32_t mw = (model.margin.horizontal() + model.border.horizontal() +
                            model.padding.horizontal()).fixed();
    const std::int32_t mh = (model.margin.vertical() + model.border.vertical() +
                            model.padding.vertical()).fixed();
    const std::int32_t w = outer.w - mw > 0 ? outer.w - mw : 0;
    const std::int32_t h = outer.h - mh > 0 ? outer.h - mh : 0;
    return SubRect{static_cast<std::int32_t>(outer.x + mx),
                   static_cast<std::int32_t>(outer.y + my), w, h};
}

}  // namespace termchart::layout::core

#endif  // TERMCHART_LAYOUT_CORE_BOX_MODEL_HPP
