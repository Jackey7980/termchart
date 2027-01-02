// @concept C-08 —— 本文件落地：路径守卫（检查路径是否在允许前缀内）
// path_guard.hpp —— 路径守卫
//   调用：PathGuard::PathGuard()/allows()（用允许前缀构造）；路径是否被允许。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SECURITY_PATH_GUARD_HPP
#define TERMCHART_APP_SECURITY_PATH_GUARD_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::security {

// 路径守卫：只允许指定前缀下的路径。
class PathGuard {
public:
    // 用允许前缀构造。
    explicit PathGuard(std::string prefix) : prefix_(std::move(prefix)) {}
    // 路径是否被允许。
    bool allows(std::string_view path) const { return path.size() >= prefix_.size() && path.substr(0, prefix_.size()) == prefix_; }
private:
    std::string prefix_;
};

}  // namespace termchart::app::security

#endif  // TERMCHART_APP_SECURITY_PATH_GUARD_HPP
