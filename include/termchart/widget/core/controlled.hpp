// @concept C-01
// controlled.hpp.hpp —— 受控标记
// 手工填实：记录组件是否受控。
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

namespace termchart::kit::widget::core {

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

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_CONTROLLED_HPP
