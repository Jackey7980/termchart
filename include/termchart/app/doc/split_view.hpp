// @concept C-11 —— 本文件落地：分屏视图（保存左右两个视图的分割比例）
// split_view.hpp —— 分屏视图
//   调用：SplitView::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_SPLIT_VIEW_HPP
#define TERMCHART_APP_DOC_SPLIT_VIEW_HPP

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

// 分屏视图：左右两个视图 id 与分界线比例。
struct SplitView {
    std::string left;
    std::string right;
    double ratio = 0.5;  // 左侧占比，0..1
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_SPLIT_VIEW_HPP
