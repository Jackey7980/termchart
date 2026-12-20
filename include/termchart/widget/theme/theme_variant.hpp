// @concept C-06
// theme_variant.hpp.hpp —— 主题变体
// 手工填实：保存变体名与基主题名。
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

namespace termchart::kit::widget::theme {

// 主题变体：变体名与基主题名。
struct ThemeVariant {
    std::string name;
    std::string base;
};

}  // namespace termchart::kit::widget::theme

#endif  // TERMCHART_WIDGET_THEME_THEME_VARIANT_HPP
