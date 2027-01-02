// @concept C-12 —— 本文件落地：无障碍树导出（把节点名与角色拼成文本树）
// a11y_tree_export.hpp —— 无障碍树导出
//   调用：A11yTreeExport::add()/text()/size()（追加一个节点）；导出文本。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_A11Y_A11Y_TREE_EXPORT_HPP
#define TERMCHART_WIDGET_A11Y_A11Y_TREE_EXPORT_HPP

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

// 无障碍树导出：把节点名与角色拼成文本。
class A11yTreeExport {
public:
    // 追加一个节点。
    void add(std::string_view role, std::string_view name) { lines_.push_back(std::string(role) + ":" + std::string(name)); }
    // 导出文本。
    std::string text() const {
        std::string out;
        for (const auto& line : lines_) out.append(line).push_back('\n');
        return out;
    }
    // 节点数。
    std::size_t size() const noexcept { return lines_.size(); }
private:
    std::vector<std::string> lines_;
};

}  // namespace termchart::widget::a11y

#endif  // TERMCHART_WIDGET_A11Y_A11Y_TREE_EXPORT_HPP
