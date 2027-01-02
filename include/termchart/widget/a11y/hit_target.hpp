// @concept C-12 —— 本文件落地：命中目标尺寸（记录命中区域的最小尺寸）
// hit_target.hpp —— 命中目标尺寸
//   调用：HitTarget::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_HIT_TARGET_HPP
#define TERMCHART_WIDGET_A11Y_HIT_TARGET_HPP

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

// 命中目标尺寸：最小宽高。
struct HitTarget {
    double min_width = 0.0;
    double min_height = 0.0;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_HIT_TARGET_HPP
