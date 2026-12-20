// @concept C-01
// lifecycle.hpp.hpp —— 生命周期标记
// 手工填实：记录组件的挂载/卸载/销毁阶段。
#ifndef TERMCHART_WIDGET_CORE_LIFECYCLE_HPP
#define TERMCHART_WIDGET_CORE_LIFECYCLE_HPP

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

// 生命周期阶段。
enum class LifePhase : std::uint8_t { Created, Mounted, Unmounted, Destroyed };

// 生命周期标记：当前阶段。
class Lifecycle {
public:
    // 进入某阶段。
    void enter(LifePhase phase) noexcept { phase_ = phase; }
    // 当前阶段。
    LifePhase phase() const noexcept { return phase_; }
private:
    LifePhase phase_ = LifePhase::Created;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_LIFECYCLE_HPP
