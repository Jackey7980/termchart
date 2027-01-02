// @concept C-11 —— 本文件落地：布局状态（保存文档的滚动位置与光标段落索引）
// layout_state.hpp —— 布局状态
//   调用：LayoutState::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_LAYOUT_STATE_HPP
#define TERMCHART_APP_DOC_LAYOUT_STATE_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::doc {

// 布局状态：文档视图的可持久化几何状态。
struct LayoutState {
    std::size_t scroll_row = 0;     // 首可见段索引
    std::size_t cursor_paragraph = 0;  // 光标所在段
    double zoom = 1.0;              // 缩放系数
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_LAYOUT_STATE_HPP
