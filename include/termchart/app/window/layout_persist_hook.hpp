// @concept C-03 —— 本文件落地：布局持久化钩子（登记保存布局的回调）
// layout_persist_hook.hpp —— 布局持久化钩子
//   调用：LayoutPersistHook::set()/save()/bound()（设置回调）；触发保存。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_WINDOW_LAYOUT_PERSIST_HOOK_HPP
#define TERMCHART_APP_WINDOW_LAYOUT_PERSIST_HOOK_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::window {

// 布局持久化钩子：保存布局的回调。
class LayoutPersistHook {
public:
    // 设置回调。
    void set(std::function<void(std::string_view)> fn) { fn_ = std::move(fn); }
    // 触发保存。
    void save(std::string_view layout) const { if (fn_) fn_(layout); }
    // 是否已绑定。
    bool bound() const noexcept { return static_cast<bool>(fn_); }
private:
    std::function<void(std::string_view)> fn_;
};

}  // namespace termchart::app::window

#endif  // TERMCHART_APP_WINDOW_LAYOUT_PERSIST_HOOK_HPP
