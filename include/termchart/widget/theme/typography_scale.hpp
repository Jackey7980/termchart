// @concept C-06 —— 本文件落地：字体标度（按序号生成字号）
// typography_scale.hpp.hpp —— 字体标度
// 本文件：按序号生成字号。
#ifndef TERMCHART_WIDGET_THEME_TYPOGRAPHY_SCALE_HPP
#define TERMCHART_WIDGET_THEME_TYPOGRAPHY_SCALE_HPP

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

// 字体标度：按档位序号生成字号。
class TypographyScale {
public:
    // 第 n 档字号。
    static int at(std::size_t step) noexcept {
        static constexpr int kSizes[] = {10, 12, 14, 16, 18, 22, 28};
        return kSizes[step < 7 ? step : 6];
    }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_TYPOGRAPHY_SCALE_HPP
