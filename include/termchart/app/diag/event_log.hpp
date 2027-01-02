// @concept C-12 —— 本文件落地：事件日志（记录带序号的事件）
// event_log.hpp —— 事件日志
//   调用：EventLog::push()/size()/at()（追加一个事件）；事件数。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_EVENT_LOG_HPP
#define TERMCHART_APP_DIAG_EVENT_LOG_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 事件日志：带序号的事件列表。
class EventLog {
public:
    // 追加一个事件。
    void push(std::string_view event) { events_.emplace_back(event); }
    // 事件数。
    std::size_t size() const noexcept { return events_.size(); }
    // 读取第 i 个事件。
    std::string_view at(std::size_t i) const { return i < events_.size() ? std::string_view(events_[i]) : std::string_view{}; }
private:
    std::vector<std::string> events_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_EVENT_LOG_HPP
