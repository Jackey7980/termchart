// @concept C-12 —— 本文件落地：文本缩放（保存文本缩放系数）
// text_scale.hpp —— 文本缩放
//   调用：TextScale::set()/scale()（设置缩放；非正值忽略）；当前缩放。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_TEXT_SCALE_HPP
#define TERMCHART_WIDGET_A11Y_TEXT_SCALE_HPP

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

// 文本缩放：正数系数。
class TextScale {
public:
    // 设置缩放；非正值忽略。
    void set(double scale) noexcept { if (scale > 0.0) scale_ = scale; }
    // 当前缩放。
    double scale() const noexcept { return scale_; }
private:
    double scale_ = 1.0;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_TEXT_SCALE_HPP
