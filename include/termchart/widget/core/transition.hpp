// @concept C-01
// transition.hpp.hpp —— 过渡标记
// 手工填实：记录过渡是否进行中。
#ifndef TERMCHART_WIDGET_CORE_TRANSITION_HPP
#define TERMCHART_WIDGET_CORE_TRANSITION_HPP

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

// 过渡标记：是否在进行中。
class Transition {
public:
    // 开始过渡。
    void start() noexcept { active_ = true; }
    // 结束过渡。
    void finish() noexcept { active_ = false; }
    // 是否进行中。
    bool active() const noexcept { return active_; }
private:
    bool active_ = false;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_TRANSITION_HPP
