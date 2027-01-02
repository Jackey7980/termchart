// @concept C-01 —— 本文件落地：受控标记（记录组件是否受控）
// controlled.hpp —— 受控标记
//   调用：Controlled::set_controlled()/controlled()（设置为受控）；是否受控。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_CONTROLLED_HPP
#define TERMCHART_WIDGET_CORE_CONTROLLED_HPP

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

// 受控标记：是否受控。
class Controlled {
public:
    // 设置为受控。
    void set_controlled(bool v) noexcept { controlled_ = v; }
    // 是否受控。
    bool controlled() const noexcept { return controlled_; }
private:
    bool controlled_ = false;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_CONTROLLED_HPP
