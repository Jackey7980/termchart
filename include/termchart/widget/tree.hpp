// tree.hpp —— 无状态即时树控件
//
// 节点是轻量值类型（label + children），折叠集合由调用方以路径字符串持有
// （"0/1/2" = 根的第 0 个孩子的第 1 个孩子的第 2 个孩子）。
// 与 chart/hierarchical::tree_view 的分工：那里做几何布局/命中，
// 这里只做终端文本缩进渲染，不重复实现布局算法。
#ifndef TERMCHART_WIDGET_TREE_HPP
#define TERMCHART_WIDGET_TREE_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/color/theme_palette.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/export.hpp"

namespace termchart::widget {

using termchart::color::ThemePalette;

struct TreeNode {
    std::string label;
    std::vector<TreeNode> children;
};

void tree(canvas::Canvas& canvas, Rect rect, const TreeNode& root,
          const std::unordered_set<std::string>& collapsed, const ThemePalette& theme) noexcept;

// 命中查询：返回该屏幕行对应节点的路径；空串表示无节点。
[[nodiscard]] TERMCHART_API std::string tree_path_at(const TreeNode& root,
                                                     const std::unordered_set<std::string>& collapsed,
                                                     std::size_t row) noexcept;

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_TREE_HPP
