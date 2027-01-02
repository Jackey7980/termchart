// @concept C-03 —— 本文件落地：窗口状态（记录窗口尺寸与位置）
// window_state.hpp.hpp —— 窗口状态
// 本文件：记录窗口尺寸与位置。
#ifndef TERMCHART_APP_WINDOW_WINDOW_STATE_HPP
#define TERMCHART_APP_WINDOW_WINDOW_STATE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::window {

// 窗口状态：位置与尺寸。
struct WindowState {
    int x = 0, y = 0;       // 左上角
    int width = 0, height = 0;  // 尺寸
};

}  // namespace termchart::app::window

#endif  // TERMCHART_APP_WINDOW_WINDOW_STATE_HPP
