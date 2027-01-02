// @concept C-02 —— 本文件落地：归约器（按动作更新状态文本）
// reducer.hpp —— 归约器
//   调用：Reducer::fn_()/dispatch()/state()（用归约函数与初值构造）；施加一个动作。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_STATE_REDUCER_HPP
#define TERMCHART_WIDGET_STATE_REDUCER_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::state {

// 归约器：用归约函数更新当前状态。
class Reducer {
public:
    // 用归约函数与初值构造。
    Reducer(std::function<std::string(std::string_view, std::string_view)> fn, std::string initial)
        : fn_(std::move(fn)), state_(std::move(initial)) {}
    // 施加一个动作。
    void dispatch(std::string_view action) { if (fn_) state_ = fn_(state_, action); }
    // 当前状态。
    std::string_view state() const noexcept { return state_; }
private:
    std::function<std::string(std::string_view, std::string_view)> fn_;
    std::string state_;
};

}  // namespace termchart::widget::state

#endif  // TERMCHART_WIDGET_STATE_REDUCER_HPP
