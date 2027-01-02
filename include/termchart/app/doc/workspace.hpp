// @concept C-11 —— 本文件落地：工作区（按名字登记文档 id 集合）
// workspace.hpp —— 工作区
//   调用：Workspace::Workspace()/add()/contains()/size()/name()（用名字构造空工作区）；加入一个文档 id。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_WORKSPACE_HPP
#define TERMCHART_APP_DOC_WORKSPACE_HPP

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

// 工作区：命名的一组文档 id。
class Workspace {
public:
    // 用名字构造空工作区。
    explicit Workspace(std::string name) : name_(std::move(name)) {}
    // 加入一个文档 id。
    void add(std::string_view id) { ids_[std::string(id)] = true; }
    // 是否包含某文档。
    bool contains(std::string_view id) const { return ids_.count(std::string(id)) != 0; }
    // 文档数。
    std::size_t size() const noexcept { return ids_.size(); }
    // 工作区名。
    const std::string& name() const noexcept { return name_; }
private:
    std::string name_;
    std::unordered_map<std::string, bool> ids_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_WORKSPACE_HPP
