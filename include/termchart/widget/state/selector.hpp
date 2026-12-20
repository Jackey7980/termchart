// @concept C-02
// selector.hpp.hpp —— 选择器
// 手工填实：按前缀筛选键。
#ifndef TERMCHART_WIDGET_STATE_SELECTOR_HPP
#define TERMCHART_WIDGET_STATE_SELECTOR_HPP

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

// 选择器：按前缀筛选。
class Selector {
public:
    // 用前缀构造。
    explicit Selector(std::string prefix) : prefix_(std::move(prefix)) {}
    // 键是否匹配前缀。
    bool matches(std::string_view key) const { return key.size() >= prefix_.size() && key.substr(0, prefix_.size()) == prefix_; }
private:
    std::string prefix_;
};

}  // namespace termchart::kit::widget::state

#endif  // TERMCHART_WIDGET_STATE_SELECTOR_HPP
