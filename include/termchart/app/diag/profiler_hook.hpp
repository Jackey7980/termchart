// @concept C-12 —— 本文件落地：性能分析钩子（登记进入/退出回调供采样）
// profiler_hook.hpp.hpp —— 性能分析钩子
// 本文件：登记进入/退出回调供采样。
#ifndef TERMCHART_APP_DIAG_PROFILER_HOOK_HPP
#define TERMCHART_APP_DIAG_PROFILER_HOOK_HPP

#include <algorithm>

#include <functional>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 性能分析钩子：进入与退出回调。
class ProfilerHook {
public:
    // 设置进入回调。
    void on_enter(std::function<void(std::string_view)> fn) { enter_ = std::move(fn); }
    // 设置退出回调。
    void on_exit(std::function<void(std::string_view)> fn) { exit_ = std::move(fn); }
    // 触发进入。
    void enter(std::string_view tag) const { if (enter_) enter_(tag); }
    // 触发退出。
    void exit(std::string_view tag) const { if (exit_) exit_(tag); }
private:
    std::function<void(std::string_view)> enter_;
    std::function<void(std::string_view)> exit_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_PROFILER_HOOK_HPP
