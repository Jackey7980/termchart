// @concept C-11 —— 本文件落地：会话目录（列出所有会话 id）
// session_catalog.hpp —— 会话目录
//   调用：SessionCatalog::add()/at()/size()（加入一个会话 id）；第 i 个会话 id；越界返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SESSION_SESSION_CATALOG_HPP
#define TERMCHART_APP_SESSION_SESSION_CATALOG_HPP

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

// 会话目录：有序会话 id 列表。
class SessionCatalog {
public:
    // 加入一个会话 id。
    void add(std::string_view id) { ids_.emplace_back(id); }
    // 第 i 个会话 id；越界返回空串。
    std::string_view at(std::size_t i) const { return i < ids_.size() ? std::string_view(ids_[i]) : std::string_view{}; }
    // 会话数。
    std::size_t size() const noexcept { return ids_.size(); }
private:
    std::vector<std::string> ids_;
};

}  // namespace termchart::app::session

#endif  // TERMCHART_APP_SESSION_SESSION_CATALOG_HPP
