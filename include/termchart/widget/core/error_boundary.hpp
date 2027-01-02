// @concept C-01 —— 本文件落地：错误边界（记录捕获的错误信息）
// error_boundary.hpp —— 错误边界
//   调用：ErrorBoundary::capture()/reset()/has_error()/message()/count()（捕获一个错误）；清除错误。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_ERROR_BOUNDARY_HPP
#define TERMCHART_WIDGET_CORE_ERROR_BOUNDARY_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 错误边界：记录最近一次错误。
class ErrorBoundary {
public:
    // 捕获一个错误。
    void capture(std::string_view message) { message_ = message; ++count_; }
    // 清除错误。
    void reset() noexcept { message_.clear(); }
    // 是否有错误。
    bool has_error() const noexcept { return !message_.empty(); }
    // 错误消息。
    std::string_view message() const noexcept { return message_; }
    // 捕获次数。
    std::size_t count() const noexcept { return count_; }
private:
    std::string message_;
    std::size_t count_ = 0;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_ERROR_BOUNDARY_HPP
