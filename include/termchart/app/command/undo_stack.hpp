// @concept C-07 —— 本文件落地：撤销栈（保存可撤销命令的快照文本）
// undo_stack.hpp —— 撤销栈
//   调用：UndoStack::UndoStack()/push()/pop()/size()（用容量构造）；压入一个快照。
//   拒绝：空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_UNDO_STACK_HPP
#define TERMCHART_APP_COMMAND_UNDO_STACK_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::command {

// 撤销栈：保存快照文本，栈深受限。
class UndoStack {
public:
    // 用容量构造。
    explicit UndoStack(std::size_t capacity) : capacity_(capacity ? capacity : 1) {}
    // 压入一个快照。
    void push(std::string_view snapshot) {
        stack_.emplace_back(snapshot);
        if (stack_.size() > capacity_) stack_.erase(stack_.begin());
    }
    // 弹出最近快照；空返回空串。
    std::string pop() {
        if (stack_.empty()) return {};
        std::string v = std::move(stack_.back());
        stack_.pop_back();
        return v;
    }
    // 栈深。
    std::size_t size() const noexcept { return stack_.size(); }
private:
    std::size_t capacity_;
    std::vector<std::string> stack_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_UNDO_STACK_HPP
