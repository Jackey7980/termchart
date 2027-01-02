// @concept C-08 —— 本文件落地：审计日志（记录安全相关动作）
// audit_log.hpp —— 审计日志
//   调用：AuditLog::record()/size()/at()（记录一个动作）；条目数。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SECURITY_AUDIT_LOG_HPP
#define TERMCHART_APP_SECURITY_AUDIT_LOG_HPP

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

// 审计日志：带动作与目标。
struct AuditEntry { std::string action; std::string target; };

// 审计记录器：保存审计条目。
class AuditLog {
public:
    // 记录一个动作。
    void record(std::string_view action, std::string_view target) { entries_.push_back({std::string(action), std::string(target)}); }
    // 条目数。
    std::size_t size() const noexcept { return entries_.size(); }
    // 读取第 i 条。
    const AuditEntry* at(std::size_t i) const { return i < entries_.size() ? &entries_[i] : nullptr; }
private:
    std::vector<AuditEntry> entries_;
};

}  // namespace termchart::app::security

#endif  // TERMCHART_APP_SECURITY_AUDIT_LOG_HPP
