// @concept C-01
// suspense.hpp.hpp —— 挂起状态
// 手工填实：记录组件是否等待数据。
#ifndef TERMCHART_WIDGET_CORE_SUSPENSE_HPP
#define TERMCHART_WIDGET_CORE_SUSPENSE_HPP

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

// 挂起状态：是否等待数据。
class Suspense {
public:
    // 标记等待。
    void suspend() noexcept { suspended_ = true; }
    // 标记就绪。
    void resume() noexcept { suspended_ = false; }
    // 是否挂起。
    bool suspended() const noexcept { return suspended_; }
private:
    bool suspended_ = false;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_SUSPENSE_HPP
