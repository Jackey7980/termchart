// @concept C-12 —— 本文件落地：日志接收器（把日志行转发到回调）
// log_sink.hpp —— 日志接收器
//   调用：LogSink::LogSink()/write()/bound()（用回调构造）；接收一行。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_LOG_SINK_HPP
#define TERMCHART_APP_DIAG_LOG_SINK_HPP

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

// 日志接收器：把行交给回调处理。
class LogSink {
public:
    // 用回调构造。
    explicit LogSink(std::function<void(std::string_view)> sink) : sink_(std::move(sink)) {}
    // 接收一行。
    void write(std::string_view line) { if (sink_) sink_(line); }
    // 是否已绑定回调。
    bool bound() const noexcept { return static_cast<bool>(sink_); }
private:
    std::function<void(std::string_view)> sink_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_LOG_SINK_HPP
