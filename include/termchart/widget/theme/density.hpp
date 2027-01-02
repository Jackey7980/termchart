// @concept C-06 —— 本文件落地：密度（保存密度系数）
// density.hpp.hpp —— 密度
// 本文件：保存密度系数。
#ifndef TERMCHART_WIDGET_THEME_DENSITY_HPP
#define TERMCHART_WIDGET_THEME_DENSITY_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::theme {

// 密度：正数系数。
class Density {
public:
    // 设置密度；非正值忽略。
    void set(double value) noexcept { if (value > 0.0) value_ = value; }
    // 当前密度。
    double value() const noexcept { return value_; }
private:
    double value_ = 1.0;
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_DENSITY_HPP
