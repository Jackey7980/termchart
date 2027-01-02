// @concept C-12 —— 本文件落地：键盘导航（按方向键产生导航意图）
// keyboard_nav.hpp —— 键盘导航
//   调用：KeyboardNav::to_string()（方向转字符串）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_KEYBOARD_NAV_HPP
#define TERMCHART_WIDGET_A11Y_KEYBOARD_NAV_HPP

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

// 导航方向。
enum class NavDirection : std::uint8_t { Up, Down, Left, Right };

// 键盘导航：把方向映射为文本意图。
class KeyboardNav {
public:
    // 方向转字符串。
    static std::string_view to_string(NavDirection d) {
        switch (d) {
            case NavDirection::Up: return "up";
            case NavDirection::Down: return "down";
            case NavDirection::Left: return "left";
            case NavDirection::Right: return "right";
        }
        return "";
    }
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_KEYBOARD_NAV_HPP
