// @concept C-12 —— 本文件落地：事件轨迹（记录带时间戳的事件名）
// trace.hpp —— 事件轨迹
//   调用：Trace::record()/size()/at()（记录一个事件）；事件数。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_TRACE_HPP
#define TERMCHART_APP_DIAG_TRACE_HPP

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

// 一条轨迹事件。
struct TraceEvent { double time = 0.0; std::string name; };

// 事件轨迹：按时间顺序记录事件。
class Trace {
public:
    // 记录一个事件。
    void record(double time, std::string_view name) { events_.push_back({time, std::string(name)}); }
    // 事件数。
    std::size_t size() const noexcept { return events_.size(); }
    // 读取第 i 个事件；越界返回 nullptr。
    const TraceEvent* at(std::size_t i) const { return i < events_.size() ? &events_[i] : nullptr; }
private:
    std::vector<TraceEvent> events_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_TRACE_HPP
