// @concept C-12 —— 本文件落地：健康检查（汇总多项健康状态）
// health_check.hpp —— 健康检查
//   调用：HealthCheck::set()/healthy()/size()（登记一项检查结果）；是否全部健康。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_HEALTH_CHECK_HPP
#define TERMCHART_APP_DIAG_HEALTH_CHECK_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 健康检查：按名字记录健康状态。
class HealthCheck {
public:
    // 登记一项检查结果。
    void set(std::string_view name, bool ok) { checks_[std::string(name)] = ok; }
    // 是否全部健康。
    bool healthy() const noexcept { for (auto& c : checks_) if (!c.second) return false; return true; }
    // 检查项数。
    std::size_t size() const noexcept { return checks_.size(); }
private:
    std::unordered_map<std::string, bool> checks_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_HEALTH_CHECK_HPP
