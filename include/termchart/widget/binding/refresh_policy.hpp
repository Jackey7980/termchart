// @concept C-02 —— 本文件落地：刷新策略（按间隔决定是否刷新）
// refresh_policy.hpp —— 刷新策略
//   调用：RefreshPolicy::RefreshPolicy()/should_refresh()（用最小间隔构造）；是否应刷新（距上次已超过间隔）。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_BINDING_REFRESH_POLICY_HPP
#define TERMCHART_WIDGET_BINDING_REFRESH_POLICY_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::binding {

// 刷新策略：最小间隔。
class RefreshPolicy {
public:
    // 用最小间隔构造。
    explicit RefreshPolicy(double interval) noexcept : interval_(interval) {}
    // 是否应刷新（距上次已超过间隔）。
    bool should_refresh(double now) noexcept {
        if (now - last_ < interval_) return false;
        last_ = now;
        return true;
    }
private:
    double interval_;
    double last_ = 0.0;
};

}  // namespace termchart::widget::binding

#endif  // TERMCHART_WIDGET_BINDING_REFRESH_POLICY_HPP
