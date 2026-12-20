// @concept C-11
// session_sync.hpp.hpp —— 会话同步
// 手工填实：按版本号同步会话状态。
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

namespace termchart::kit::app::session {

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

}  // namespace termchart::kit::app::session

#endif  // TERMCHART_APP_SESSION_SESSION_SYNC_HPP
