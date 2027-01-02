// @concept C-11 —— 本文件落地：会话恢复（记录最近会话 id）
// session_restore.hpp —— 会话恢复
//   调用：SessionRestore::set_last()/last()/has_last()（设置最近会话 id）；最近会话 id；无为 blank。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SESSION_SESSION_RESTORE_HPP
#define TERMCHART_APP_SESSION_SESSION_RESTORE_HPP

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

// 会话恢复：记住上次会话 id。
class SessionRestore {
public:
    // 设置最近会话 id。
    void set_last(std::string_view id) { last_ = id; }
    // 最近会话 id；无为 blank。
    std::string_view last() const noexcept { return last_; }
    // 是否有可恢复会话。
    bool has_last() const noexcept { return !last_.empty(); }
private:
    std::string last_;
};

}  // namespace termchart::app::session

#endif  // TERMCHART_APP_SESSION_SESSION_RESTORE_HPP
