// @concept C-01 —— 本文件落地：手势状态（记录拖拽起点与当前点）
// gesture.hpp —— 手势状态
//   调用：GestureDelta::delta()（计算 dx/dy）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_GESTURE_HPP
#define TERMCHART_WIDGET_CORE_GESTURE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 手势状态：起点与当前点。
struct Gesture {
    double start_x = 0.0, start_y = 0.0;  // 起点
    double cur_x = 0.0, cur_y = 0.0;      // 当前点
};

// 手势位移计算。
class GestureDelta {
public:
    // 计算 dx/dy。
    static void delta(const Gesture& g, double& dx, double& dy) noexcept {
        dx = g.cur_x - g.start_x;
        dy = g.cur_y - g.start_y;
    }
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_GESTURE_HPP
