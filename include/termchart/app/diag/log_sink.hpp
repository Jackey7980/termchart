// @concept C-12
// log_sink.hpp.hpp —— 日志接收器
// 手工填实：把日志行转发到回调。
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

namespace termchart::kit::app::diag {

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

}  // namespace termchart::kit::app::diag

#endif  // TERMCHART_APP_DIAG_LOG_SINK_HPP
