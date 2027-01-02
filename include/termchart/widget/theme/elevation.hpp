// @concept C-06 —— 本文件落地：阴影层级（按序号生成阴影偏移）
// elevation.hpp —— 阴影层级
//   调用：Elevation::offset()（第 n 层 y 偏移）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_ELEVATION_HPP
#define TERMCHART_WIDGET_THEME_ELEVATION_HPP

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

// 阴影层级：按序号生成 y 偏移。
class Elevation {
public:
    // 第 n 层 y 偏移。
    static int offset(std::size_t level) noexcept { return static_cast<int>(level < 6 ? level * 2 : 12); }
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_ELEVATION_HPP
