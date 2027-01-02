// @concept C-01 —— 本文件落地：开发工具钩子（登记开发工具回调）
// devtools_hook.hpp.hpp —— 开发工具钩子
// 本文件：登记开发工具回调。
#ifndef TERMCHART_WIDGET_CORE_DEVTOOLS_HOOK_HPP
#define TERMCHART_WIDGET_CORE_DEVTOOLS_HOOK_HPP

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

// 开发工具钩子：回调。
class DevtoolsHook {
public:
    // 设置回调。
    void set(std::function<void(std::string_view)> fn) { fn_ = std::move(fn); }
    // 触发回调。
    void notify(std::string_view tag) const { if (fn_) fn_(tag); }
private:
    std::function<void(std::string_view)> fn_;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_DEVTOOLS_HOOK_HPP
