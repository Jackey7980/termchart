// @concept C-11 —— 本文件落地：文件后端（把路径映射为可用状态）
// backend_file.hpp —— 文件后端
//   调用：BackendFile::BackendFile()/path()/writable()/set_writable()（用根目录构造）；拼出完整路径。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_BACKEND_FILE_HPP
#define TERMCHART_APP_DOC_BACKEND_FILE_HPP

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

// 文件后端：记录根目录与是否可写。
class BackendFile {
public:
    // 用根目录构造。
    explicit BackendFile(std::string root) : root_(std::move(root)) {}
    // 拼出完整路径。
    std::string path(std::string_view name) const { return root_ + "/" + std::string(name); }
    // 是否可写。
    bool writable() const noexcept { return writable_; }
    // 设置可写标志。
    void set_writable(bool v) noexcept { writable_ = v; }
private:
    std::string root_;
    bool writable_ = true;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_BACKEND_FILE_HPP
