// @concept C-06 —— 本文件落地：主题变体（保存变体名与基主题名）
// theme_variant.hpp.hpp —— 主题变体
// 本文件：保存变体名与基主题名。
#ifndef TERMCHART_WIDGET_THEME_THEME_VARIANT_HPP
#define TERMCHART_WIDGET_THEME_THEME_VARIANT_HPP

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

// 主题变体：变体名与基主题名。
struct ThemeVariant {
    std::string name;
    std::string base;
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_THEME_VARIANT_HPP
