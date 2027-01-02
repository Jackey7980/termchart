// @concept C-02 —— 本文件落地：选择器（按前缀筛选键）
// selector.hpp —— 选择器
//   调用：Selector::Selector()/matches()（用前缀构造）；键是否匹配前缀。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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

namespace termchart::widget::state {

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

}  // namespace termchart::widget::state

#endif  // TERMCHART_WIDGET_STATE_SELECTOR_HPP
