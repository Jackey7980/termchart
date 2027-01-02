// @concept C-11 —— 本文件落地：崩溃会话（记录异常退出前的会话标记）
// crash_session.hpp —— 崩溃会话
//   调用：CrashSession::mark_crash()/clear()/crashed()（标记为崩溃退出）；清除崩溃标记。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SESSION_CRASH_SESSION_HPP
#define TERMCHART_APP_SESSION_CRASH_SESSION_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::session {

// 崩溃会话：标记是否异常退出。
class CrashSession {
public:
    // 标记为崩溃退出。
    void mark_crash() noexcept { crashed_ = true; }
    // 清除崩溃标记。
    void clear() noexcept { crashed_ = false; }
    // 是否异常退出。
    bool crashed() const noexcept { return crashed_; }
private:
    bool crashed_ = false;
};

}  // namespace termchart::app::session

#endif  // TERMCHART_APP_SESSION_CRASH_SESSION_HPP
