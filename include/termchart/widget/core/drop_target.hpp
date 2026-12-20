// @concept C-01
// drop_target.hpp.hpp —— 放置目标标记
// 手工填实：记录接受的负载名。
#ifndef TERMCHART_WIDGET_CORE_DROP_TARGET_HPP
#define TERMCHART_WIDGET_CORE_DROP_TARGET_HPP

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

// 放置目标标记：接受的负载名。
class DropTarget {
public:
    // 设置接受的负载名。
    void accept(std::string_view payload) { accepted_ = payload; }
    // 是否接受某负载。
    bool accepts(std::string_view payload) const { return accepted_ == payload; }
private:
    std::string accepted_;
};

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_DROP_TARGET_HPP
