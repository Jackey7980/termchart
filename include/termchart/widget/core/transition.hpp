// @concept C-01 —— 本文件落地：过渡标记（记录过渡是否进行中）
// transition.hpp —— 过渡标记
//   调用：Transition::start()/finish()/active()（开始过渡）；结束过渡。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_TRANSITION_HPP
#define TERMCHART_WIDGET_CORE_TRANSITION_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 过渡标记：是否在进行中。
class Transition {
public:
    // 开始过渡。
    void start() noexcept { active_ = true; }
    // 结束过渡。
    void finish() noexcept { active_ = false; }
    // 是否进行中。
    bool active() const noexcept { return active_; }
private:
    bool active_ = false;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_TRANSITION_HPP
