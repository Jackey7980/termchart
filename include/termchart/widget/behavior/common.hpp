// behavior/common.hpp —— 8 类 Behavior 共用的 Node IR 构建工具（P0 拆分自
// behaviors.hpp；只有这三条共享 helper，各 Behavior 的算法在各自文件里）。
#ifndef TERMCHART_WIDGET_BEHAVIOR_COMMON_HPP
#define TERMCHART_WIDGET_BEHAVIOR_COMMON_HPP

#include <cstdint>
#include <string_view>

#include "termchart/widget/behavior.hpp"

namespace termchart::widget {

// 把一个 CellLength 写进 SubRect 的宽/高（1/64 定点 → 整数格，向下取整）。
inline void set_box_w(SubRect& b, CellLength w) noexcept { b.w = w.floor_units(); }
inline void set_box_h(SubRect& b, CellLength h) noexcept { b.h = h.floor_units(); }

// 追加一个内容节点：content/text/box/state 都是真值。
inline Node& AddContent(Node& parent, ContentKind kind, std::string_view text,
                        int x, int y, int w, int h, std::uint8_t state) {
    parent.children.emplace_back();
    Node& n = parent.children.back();
    n.content = kind;
    n.text = text;
    n.box = SubRect{x, y, w, h};
    n.state = state;
    n.content_version = static_cast<std::uint32_t>(parent.content_version + 1);
    return n;
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_COMMON_HPP
