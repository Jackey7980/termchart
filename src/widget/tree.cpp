#include "termchart/widget/tree.hpp"

#include <cstdint>
#include <utility>

#include "termchart/core/point.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {
namespace {

struct VisibleNode {
    std::string path;
    std::string prefix;
    std::string label;
    bool has_children = false;
};

void collect(const TreeNode& node, const std::string& path, const std::string& prefix,
             const std::unordered_set<std::string>& collapsed, std::vector<VisibleNode>& out) {
    out.push_back(VisibleNode{path, prefix, node.label, !node.children.empty()});
    if (collapsed.contains(path)) {
        return;
    }
    for (std::size_t i = 0; i < node.children.size(); ++i) {
        const bool last = i + 1 == node.children.size();
        const std::string child_path = path.empty() ? std::to_string(i)
                                                    : path + "/" + std::to_string(i);
        collect(node.children[i], child_path, prefix + (last ? "└── " : "├── "), collapsed, out);
    }
}

std::vector<VisibleNode> flatten(const TreeNode& root,
                                 const std::unordered_set<std::string>& collapsed) {
    std::vector<VisibleNode> out;
    collect(root, std::string{}, std::string{}, collapsed, out);
    return out;
}

}  // namespace

std::string tree_path_at(const TreeNode& root, const std::unordered_set<std::string>& collapsed,
                         std::size_t row) noexcept {
    const std::vector<VisibleNode> nodes = flatten(root, collapsed);
    return row < nodes.size() ? nodes[row].path : std::string{};
}

void tree(canvas::Canvas& canvas, Rect rect, const TreeNode& root,
          const std::unordered_set<std::string>& collapsed, const ThemePalette& theme) noexcept {
    if (rect.empty()) {
        return;
    }
    const std::vector<VisibleNode> nodes = flatten(root, collapsed);
    const std::uint32_t rows = static_cast<std::uint32_t>(rect.h);
    for (std::uint32_t row = 0; row < rows && row < nodes.size(); ++row) {
        const VisibleNode& node = nodes[row];
        std::string text = node.prefix + node.label;
        if (node.has_children) {
            text += collapsed.contains(node.path) ? " [+]" : " [-]";
        }
        const Style style = style_fg_bg(
            node.has_children ? theme.accent : theme.foreground, theme.background);
        canvas.draw_text(Point{rect.x, rect.y + static_cast<double>(row)}, text, style);
    }
}

}  // namespace termchart::widget
