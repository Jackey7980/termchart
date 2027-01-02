// @concept C-08 —— 本文件落地：沙箱策略（按能力名记录允许/拒绝）
// sandbox_policy.hpp —— 沙箱策略
//   调用：SandboxPolicy::allow()/deny()/allows()（允许一个能力）；拒绝一个能力。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SECURITY_SANDBOX_POLICY_HPP
#define TERMCHART_APP_SECURITY_SANDBOX_POLICY_HPP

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

// 沙箱策略：能力名到是否允许。
class SandboxPolicy {
public:
    // 允许一个能力。
    void allow(std::string_view cap) { caps_[std::string(cap)] = true; }
    // 拒绝一个能力。
    void deny(std::string_view cap) { caps_[std::string(cap)] = false; }
    // 查询能力是否允许；未登记默认拒绝。
    bool allows(std::string_view cap) const {
        auto it = caps_.find(std::string(cap));
        return it != caps_.end() && it->second;
    }
private:
    std::unordered_map<std::string, bool> caps_;
};

}  // namespace termchart::app::security

#endif  // TERMCHART_APP_SECURITY_SANDBOX_POLICY_HPP
