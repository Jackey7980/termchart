// @concept C-11 —— 本文件落地：会话存储（按 id 保存会话数据）
// session_store.hpp —— 会话存储
//   调用：SessionStore::save()/load()/size()（保存会话数据）；读取会话数据；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SESSION_SESSION_STORE_HPP
#define TERMCHART_APP_SESSION_SESSION_STORE_HPP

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

// 会话存储：id 到数据的映射。
class SessionStore {
public:
    // 保存会话数据。
    void save(std::string_view id, std::string data) { data_[std::string(id)] = std::move(data); }
    // 读取会话数据；不存在返回空串。
    std::string_view load(std::string_view id) const {
        auto it = data_.find(std::string(id));
        return it == data_.end() ? std::string_view{} : std::string_view(it->second);
    }
    // 会话数。
    std::size_t size() const noexcept { return data_.size(); }
private:
    std::unordered_map<std::string, std::string> data_;
};

}  // namespace termchart::app::session

#endif  // TERMCHART_APP_SESSION_SESSION_STORE_HPP
