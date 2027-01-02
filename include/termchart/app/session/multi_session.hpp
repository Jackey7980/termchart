// @concept C-11 —— 本文件落地：多会话管理（管理多个会话 id）
// multi_session.hpp —— 多会话管理
//   调用：MultiSession::add()/activate()/active()/size()（加入一个会话）；切换当前会话；不存在返回 false。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SESSION_MULTI_SESSION_HPP
#define TERMCHART_APP_SESSION_MULTI_SESSION_HPP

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

// 多会话管理：会话 id 集合与当前会话。
class MultiSession {
public:
    // 加入一个会话。
    void add(std::string_view id) { ids_[std::string(id)] = true; }
    // 切换当前会话；不存在返回 false。
    bool activate(std::string_view id) {
        if (!ids_.count(std::string(id))) return false;
        active_ = id;
        return true;
    }
    // 当前会话 id。
    std::string_view active() const noexcept { return active_; }
    // 会话数。
    std::size_t size() const noexcept { return ids_.size(); }
private:
    std::unordered_map<std::string, bool> ids_;
    std::string active_;
};

}  // namespace termchart::app::session

#endif  // TERMCHART_APP_SESSION_MULTI_SESSION_HPP
