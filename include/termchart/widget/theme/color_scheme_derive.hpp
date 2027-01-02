// @concept C-06 —— 本文件落地：配色派生（按基色派生明暗两个变体）
// color_scheme_derive.hpp.hpp —— 配色派生
// 本文件：按基色派生明暗两个变体。
#ifndef TERMCHART_WIDGET_THEME_COLOR_SCHEME_DERIVE_HPP
#define TERMCHART_WIDGET_THEME_COLOR_SCHEME_DERIVE_HPP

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

// 配色派生：按亮度调整颜色分量。
class ColorSchemeDerive {
public:
    // 派生变体：factor>1 变亮，factor<1 变暗，钳制到 0..255。
    static unsigned char derive(unsigned char base, double factor) {
        double v = base * factor;
        if (v < 0.0) v = 0.0;
        if (v > 255.0) v = 255.0;
        return static_cast<unsigned char>(v);
    }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_COLOR_SCHEME_DERIVE_HPP
