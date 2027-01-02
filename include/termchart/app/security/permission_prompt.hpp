// @concept C-08 —— 本文件落地：权限询问（记录权限询问的结果）
// permission_prompt.hpp —— 权限询问
//   调用：PermissionPrompt::answer()/result()（记录一个权限结果）；查询权限；未询问默认拒绝。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SECURITY_PERMISSION_PROMPT_HPP
#define TERMCHART_APP_SECURITY_PERMISSION_PROMPT_HPP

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

// 权限询问结果：授权或拒绝。
enum class Permission : std::uint8_t { Denied, Granted };

// 权限询问记录：按权限名保存结果。
class PermissionPrompt {
public:
    // 记录一个权限结果。
    void answer(std::string_view name, Permission p) { answers_[std::string(name)] = p; }
    // 查询权限；未询问默认拒绝。
    Permission result(std::string_view name) const {
        auto it = answers_.find(std::string(name));
        return it == answers_.end() ? Permission::Denied : it->second;
    }
private:
    std::unordered_map<std::string, Permission> answers_;
};

}  // namespace termchart::app::security

#endif  // TERMCHART_APP_SECURITY_PERMISSION_PROMPT_HPP
