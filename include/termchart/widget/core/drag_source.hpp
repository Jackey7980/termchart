// @concept C-01 —— 本文件落地：拖拽源标记（记录拖拽负载名）
// drag_source.hpp —— 拖拽源标记
//   调用：DragSource::DragSource()/payload()（用负载名构造）；负载名。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_DRAG_SOURCE_HPP
#define TERMCHART_WIDGET_CORE_DRAG_SOURCE_HPP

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

// 拖拽源标记：负载名。
class DragSource {
public:
    // 用负载名构造。
    explicit DragSource(std::string payload) : payload_(std::move(payload)) {}
    // 负载名。
    const std::string& payload() const noexcept { return payload_; }
private:
    std::string payload_;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_DRAG_SOURCE_HPP
