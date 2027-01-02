// @concept C-11 —— 本文件落地：脏标记跟踪（按文档 id 跟踪未保存状态）
// dirty_tracker.hpp —— 脏标记跟踪
//   调用：DirtyTracker::mark()/clear()/is_dirty()/count()（标记一个文档为脏）；清理一个文档的脏标记。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_DIRTY_TRACKER_HPP
#define TERMCHART_APP_DOC_DIRTY_TRACKER_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::doc {

// 脏标记跟踪：按 id 记录哪些文档被修改过。
class DirtyTracker {
public:
    // 标记一个文档为脏。
    void mark(std::string_view id) { dirty_[std::string(id)] = true; }
    // 清理一个文档的脏标记。
    void clear(std::string_view id) { dirty_.erase(std::string(id)); }
    // 查询是否脏。
    bool is_dirty(std::string_view id) const { return dirty_.count(std::string(id)) != 0; }
    // 脏文档数。
    std::size_t count() const noexcept { return dirty_.size(); }
private:
    std::unordered_map<std::string, bool> dirty_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_DIRTY_TRACKER_HPP
