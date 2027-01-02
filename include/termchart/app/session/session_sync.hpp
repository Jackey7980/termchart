// @concept C-11 —— 本文件落地：会话同步（按版本号同步会话状态）
// session_sync.hpp —— 会话同步
//   调用：SessionSync::update()/state()/version()（更新状态并递增版本）；当前状态。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SESSION_SESSION_SYNC_HPP
#define TERMCHART_APP_SESSION_SESSION_SYNC_HPP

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

// 会话同步：带版本的状态标记。
class SessionSync {
public:
    // 更新状态并递增版本。
    void update(std::string_view state) { state_ = state; ++version_; }
    // 当前状态。
    std::string_view state() const noexcept { return state_; }
    // 当前版本。
    std::uint64_t version() const noexcept { return version_; }
private:
    std::string state_;
    std::uint64_t version_ = 0;
};

}  // namespace termchart::app::session

#endif  // TERMCHART_APP_SESSION_SESSION_SYNC_HPP
