// @concept C-02 —— 本文件落地：副作用标记（记录副作用是否完成）
// effect.hpp —— 副作用标记
//   调用：Effect::done()/completed()（标记完成）；是否完成。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_STATE_EFFECT_HPP
#define TERMCHART_WIDGET_STATE_EFFECT_HPP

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

// 副作用标记：是否已完成。
class Effect {
public:
    // 标记完成。
    void done() noexcept { done_ = true; }
    // 是否完成。
    bool completed() const noexcept { return done_; }
private:
    bool done_ = false;
};

}  // namespace termchart::widget::state

#endif  // TERMCHART_WIDGET_STATE_EFFECT_HPP
