// @concept C-02
// effect.hpp.hpp —— 副作用标记
// 手工填实：记录副作用是否完成。
#ifndef TERMCHART_WIDGET_STATE_EFFECT_HPP
#define TERMCHART_WIDGET_STATE_EFFECT_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::kit::widget::state {

// 副作用标记：是否已完成。
class Effect {
public:
    // 标记完成。
    void done() noexcept { done_ = true; }
    // 是否完成。
    bool completed() const noexcept { return done_; }
private:
    bool done_ = false;
};

}  // namespace termchart::kit::widget::state

#endif  // TERMCHART_WIDGET_STATE_EFFECT_HPP
