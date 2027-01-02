// @concept C-07 —— 本文件落地：命令历史（保存最近执行的命令）
// history.hpp —— 命令历史
//   调用：History::History()/push()/last()/size()（用容量构造）；记录一条命令。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_COMMAND_HISTORY_HPP
#define TERMCHART_APP_COMMAND_HISTORY_HPP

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

// 命令历史：最近的命令列表。
class History {
public:
    // 用容量构造。
    explicit History(std::size_t capacity) : capacity_(capacity ? capacity : 1) {}
    // 记录一条命令。
    void push(std::string_view cmd) {
        history_.emplace_back(cmd);
        if (history_.size() > capacity_) history_.erase(history_.begin());
    }
    // 最近一条命令；空返回空串。
    std::string_view last() const { return history_.empty() ? std::string_view{} : std::string_view(history_.back()); }
    // 记录数。
    std::size_t size() const noexcept { return history_.size(); }
private:
    std::size_t capacity_;
    std::vector<std::string> history_;
};

}  // namespace termchart::app::command

#endif  // TERMCHART_APP_COMMAND_HISTORY_HPP
