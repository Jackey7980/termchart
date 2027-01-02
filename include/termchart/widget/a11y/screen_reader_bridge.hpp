// @concept C-12 —— 本文件落地：读屏桥（登记播报回调）
// screen_reader_bridge.hpp —— 读屏桥
//   调用：ScreenReaderBridge::set()/announce()（设置播报回调）；播报一条消息。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_SCREEN_READER_BRIDGE_HPP
#define TERMCHART_WIDGET_A11Y_SCREEN_READER_BRIDGE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::a11y {

// 读屏桥：播报回调。
class ScreenReaderBridge {
public:
    // 设置播报回调。
    void set(std::function<void(std::string_view)> fn) { fn_ = std::move(fn); }
    // 播报一条消息。
    void announce(std::string_view msg) const { if (fn_) fn_(msg); }
private:
    std::function<void(std::string_view)> fn_;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_SCREEN_READER_BRIDGE_HPP
