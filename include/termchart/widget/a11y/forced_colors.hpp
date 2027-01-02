// @concept C-12 —— 本文件落地：强制颜色（标记系统是否接管配色）
// forced_colors.hpp —— 强制颜色
//   调用：ForcedColors::set()/enabled()（设置是否启用）；是否启用。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_FORCED_COLORS_HPP
#define TERMCHART_WIDGET_A11Y_FORCED_COLORS_HPP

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

// 强制颜色模式。
class ForcedColors {
public:
    // 设置是否启用。
    void set(bool enabled) noexcept { enabled_ = enabled; }
    // 是否启用。
    bool enabled() const noexcept { return enabled_; }
private:
    bool enabled_ = false;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_FORCED_COLORS_HPP
