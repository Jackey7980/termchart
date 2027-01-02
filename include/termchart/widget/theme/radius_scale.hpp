// @concept C-06 —— 本文件落地：圆角标度（按序号生成圆角半径）
// radius_scale.hpp.hpp —— 圆角标度
// 本文件：按序号生成圆角半径。
#ifndef TERMCHART_WIDGET_THEME_RADIUS_SCALE_HPP
#define TERMCHART_WIDGET_THEME_RADIUS_SCALE_HPP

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

// 圆角标度：按档位序号生成半径。
class RadiusScale {
public:
    // 第 n 档半径。
    static int at(std::size_t step) noexcept {
        static constexpr int kRadii[] = {0, 2, 4, 8, 16};
        return kRadii[step < 5 ? step : 4];
    }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_RADIUS_SCALE_HPP
