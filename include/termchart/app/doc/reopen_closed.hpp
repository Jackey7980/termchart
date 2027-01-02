// @concept C-11 —— 本文件落地：重开记录（保存最近关闭的文档 id 供重开）
// reopen_closed.hpp —— 重开记录
//   调用：ReopenClosed::push()/pop()/size()（记录一个关闭的文档）；取出最近关闭的文档；空返回空串。
//   拒绝：空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_REOPEN_CLOSED_HPP
#define TERMCHART_APP_DOC_REOPEN_CLOSED_HPP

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

// 重开记录：最近关闭的文档 id 栈。
class ReopenClosed {
public:
    // 记录一个关闭的文档。
    void push(std::string_view id) { closed_.emplace_back(std::string(id)); }
    // 取出最近关闭的文档；空返回空串。
    std::string pop() {
        if (closed_.empty()) return {};
        std::string id = std::move(closed_.back());
        closed_.pop_back();
        return id;
    }
    // 记录数。
    std::size_t size() const noexcept { return closed_.size(); }
private:
    std::vector<std::string> closed_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_REOPEN_CLOSED_HPP
