// @concept C-01 —— 本文件落地：尺寸观察（记录最近一次尺寸）
// size_observer.hpp.hpp —— 尺寸观察
// 本文件：记录最近一次尺寸。
#ifndef TERMCHART_WIDGET_CORE_SIZE_OBSERVER_HPP
#define TERMCHART_WIDGET_CORE_SIZE_OBSERVER_HPP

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

// 尺寸观察：最近一次宽高。
class SizeObserver {
public:
    // 记录尺寸。
    void observe(double w, double h) noexcept { w_ = w; h_ = h; }
    // 宽。
    double width() const noexcept { return w_; }
    // 高。
    double height() const noexcept { return h_; }
private:
    double w_ = 0.0, h_ = 0.0;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_SIZE_OBSERVER_HPP
