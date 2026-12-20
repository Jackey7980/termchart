// @concept C-01
// state.hpp.hpp —— 状态标志
// 手工填实：记录组件状态位。
#ifndef TERMCHART_WIDGET_CORE_STATE_HPP
#define TERMCHART_WIDGET_CORE_STATE_HPP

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

// 组件状态位。
enum class StateFlag : std::uint8_t { Normal = 0, Hover = 1, Focus = 2, Disabled = 4, Error = 8 };

// 状态标志集合：按位组合。
class State {
public:
    // 置位。
    void set(std::uint8_t bits) noexcept { bits_ |= bits; }
    // 清位。
    void clear(std::uint8_t bits) noexcept { bits_ &= static_cast<std::uint8_t>(~bits); }
    // 测试位。
    bool has(std::uint8_t bits) const noexcept { return (bits_ & bits) != 0; }
    // 当前标志。
    std::uint8_t bits() const noexcept { return bits_; }
private:
    std::uint8_t bits_ = 0;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_STATE_HPP
