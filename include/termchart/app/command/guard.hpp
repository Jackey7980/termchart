// @concept C-07 —— 本文件落地：命令守卫（按条件决定是否允许执行命令）
// guard.hpp —— 命令守卫
//   调用：Guard::set()/allows()（设置守卫条件）；检查命令是否允许；无守卫默认允许。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_GUARD_HPP
#define TERMCHART_APP_COMMAND_GUARD_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::command {

// 命令守卫：条件回调。
class Guard {
public:
    // 设置守卫条件。
    void set(std::function<bool(std::string_view)> fn) { fn_ = std::move(fn); }
    // 检查命令是否允许；无守卫默认允许。
    bool allows(std::string_view name) const { return !fn_ || fn_(name); }
private:
    std::function<bool(std::string_view)> fn_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_GUARD_HPP
