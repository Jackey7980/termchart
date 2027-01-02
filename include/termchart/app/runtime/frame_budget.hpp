// @concept C-07 —— 本文件落地：帧预算（跟踪一帧内已用时间与剩余预算）
// frame_budget.hpp —— 帧预算
//   调用：FrameBudget::FrameBudget()/spend()/remaining()/exceeded()/next_frame()（用总预算构造）；记录一段开销；超支返回 true。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_FRAME_BUDGET_HPP
#define TERMCHART_APP_RUNTIME_FRAME_BUDGET_HPP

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

// 帧预算：以抽象时间单位跟踪单帧开销。
class FrameBudget {
public:
    // 用总预算构造。
    explicit FrameBudget(double budget) noexcept : budget_(budget) {}
    // 记录一段开销；超支返回 true。
    bool spend(double cost) noexcept {
        used_ += cost;
        return used_ > budget_;
    }
    // 剩余预算；不为负。
    double remaining() const noexcept { return used_ < budget_ ? budget_ - used_ : 0.0; }
    // 是否超支。
    bool exceeded() const noexcept { return used_ > budget_; }
    // 开始新一帧：清零已用。
    void next_frame() noexcept { used_ = 0.0; }
private:
    double budget_;
    double used_ = 0.0;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_FRAME_BUDGET_HPP
