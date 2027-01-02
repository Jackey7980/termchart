// @concept C-03 —— 本文件落地：焦点路由（按窗口 id 记录焦点归属）
// focus_router.hpp —— 焦点路由
//   调用：FocusRouter::focus()/focused()/has_focus()（设置焦点窗口）；当前焦点窗口 id；0 表示无。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_WINDOW_FOCUS_ROUTER_HPP
#define TERMCHART_APP_WINDOW_FOCUS_ROUTER_HPP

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

// 焦点路由：当前焦点窗口 id。
class FocusRouter {
public:
    // 设置焦点窗口。
    void focus(std::uint32_t id) noexcept { focus_ = id; }
    // 当前焦点窗口 id；0 表示无。
    std::uint32_t focused() const noexcept { return focus_; }
    // 是否有焦点。
    bool has_focus() const noexcept { return focus_ != 0; }
private:
    std::uint32_t focus_ = 0;
};

}  // namespace termchart::app::window

#endif  // TERMCHART_APP_WINDOW_FOCUS_ROUTER_HPP
