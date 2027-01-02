// @concept C-02 —— 本文件落地：校验绑定（按校验函数判断值是否合法）
// validation_binding.hpp —— 校验绑定
//   调用：ValidationBinding::set()/valid()（设置校验回调）；校验值；无回调默认合法。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_BINDING_VALIDATION_BINDING_HPP
#define TERMCHART_WIDGET_BINDING_VALIDATION_BINDING_HPP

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

// 校验绑定：校验回调。
class ValidationBinding {
public:
    // 设置校验回调。
    void set(std::function<bool(std::string_view)> fn) { fn_ = std::move(fn); }
    // 校验值；无回调默认合法。
    bool valid(std::string_view value) const { return !fn_ || fn_(value); }
private:
    std::function<bool(std::string_view)> fn_;
};

}  // namespace termchart::widget::binding

#endif  // TERMCHART_WIDGET_BINDING_VALIDATION_BINDING_HPP
