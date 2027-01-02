// @concept C-12 —— 本文件落地：ARIA 实时区域（保存实时播报策略）
// aria_live.hpp —— ARIA 实时区域
//   调用：AriaLive::set()/policy()（设置播报级别）；当前级别。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_ARIA_LIVE_HPP
#define TERMCHART_WIDGET_A11Y_ARIA_LIVE_HPP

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

// 实时播报级别。
enum class LivePolicy : std::uint8_t { Off, Polite, Assertive };

// ARIA 实时区域：播报级别。
class AriaLive {
public:
    // 设置播报级别。
    void set(LivePolicy policy) noexcept { policy_ = policy; }
    // 当前级别。
    LivePolicy policy() const noexcept { return policy_; }
private:
    LivePolicy policy_ = LivePolicy::Off;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_ARIA_LIVE_HPP
