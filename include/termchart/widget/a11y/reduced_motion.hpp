// @concept C-12 —— 本文件落地：减少动效（标记是否要求减少动效）
// reduced_motion.hpp —— 减少动效
//   调用：ReducedMotion::set()/enabled()（设置是否启用）；是否启用。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_REDUCED_MOTION_HPP
#define TERMCHART_WIDGET_A11Y_REDUCED_MOTION_HPP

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

// 减少动效模式。
class ReducedMotion {
public:
    // 设置是否启用。
    void set(bool enabled) noexcept { enabled_ = enabled; }
    // 是否启用。
    bool enabled() const noexcept { return enabled_; }
private:
    bool enabled_ = false;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_REDUCED_MOTION_HPP
