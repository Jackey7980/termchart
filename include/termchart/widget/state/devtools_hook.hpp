// @concept C-02 —— 本文件落地：状态开发工具钩子（登记状态变更回调）
// devtools_hook.hpp —— 状态开发工具钩子
//   调用：DevtoolsHook::set()/changed()（设置回调）；通知一次状态变更。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_STATE_DEVTOOLS_HOOK_HPP
#define TERMCHART_WIDGET_STATE_DEVTOOLS_HOOK_HPP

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

// 状态开发工具钩子。
class DevtoolsHook {
public:
    // 设置回调。
    void set(std::function<void(std::string_view)> fn) { fn_ = std::move(fn); }
    // 通知一次状态变更。
    void changed(std::string_view key) const { if (fn_) fn_(key); }
private:
    std::function<void(std::string_view)> fn_;
};

}  // namespace termchart::widget::state

#endif  // TERMCHART_WIDGET_STATE_DEVTOOLS_HOOK_HPP
