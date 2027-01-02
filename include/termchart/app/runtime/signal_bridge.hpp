// @concept C-07 —— 本文件落地：信号桥（把外部信号名映射为处理回调）
// signal_bridge.hpp —— 信号桥
//   调用：SignalBridge::connect()/emit()（登记一个信号处理器）；触发一个信号；未登记返回 false。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_SIGNAL_BRIDGE_HPP
#define TERMCHART_APP_RUNTIME_SIGNAL_BRIDGE_HPP

#include <algorithm>
#include <unordered_map>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::app::runtime {

// 信号桥：信号名到回调的映射。
class SignalBridge {
public:
    // 登记一个信号处理器。
    void connect(std::string_view signal, std::function<void()> handler) {
        handlers_[std::string(signal)] = std::move(handler);
    }
    // 触发一个信号；未登记返回 false。
    bool emit(std::string_view signal) const {
        auto it = handlers_.find(std::string(signal));
        if (it == handlers_.end() || !it->second) return false;
        it->second();
        return true;
    }
private:
    std::unordered_map<std::string, std::function<void()>> handlers_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_SIGNAL_BRIDGE_HPP
