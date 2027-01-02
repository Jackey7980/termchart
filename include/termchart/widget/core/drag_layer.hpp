// @concept C-01 —— 本文件落地：拖拽层（记录拖拽层顺序值）
// drag_layer.hpp —— 拖拽层
//   调用：DragLayer::DragLayer()/order()（用层序号构造）；层序号。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_DRAG_LAYER_HPP
#define TERMCHART_WIDGET_CORE_DRAG_LAYER_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 拖拽层：z 顺序值（非整数 z-index，仅层内序号）。
class DragLayer {
public:
    // 用层序号构造。
    explicit constexpr DragLayer(std::uint8_t order) noexcept : order_(order) {}
    // 层序号。
    constexpr std::uint8_t order() const noexcept { return order_; }
private:
    std::uint8_t order_ = 0;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_DRAG_LAYER_HPP
