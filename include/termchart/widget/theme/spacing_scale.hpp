// @concept C-06 —— 本文件落地：间距标度（按序号生成间距序列）
// spacing_scale.hpp —— 间距标度
//   调用：SpacingScale::at()（第 n 档间距（几何级数 4,8,16,32...））。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_SPACING_SCALE_HPP
#define TERMCHART_WIDGET_THEME_SPACING_SCALE_HPP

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

// 间距标度：按档位序号生成像素值。
class SpacingScale {
public:
    // 第 n 档间距（几何级数 4,8,16,32...）。
    static int at(std::size_t step) noexcept { return 4 * (1 << (step < 8 ? step : 7)); }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_SPACING_SCALE_HPP
