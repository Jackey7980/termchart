// @concept C-07 —— 本文件落地：崩溃防护（记录未捕获异常信息供退出前落盘）
// crash_guard.hpp —— 崩溃防护
//   调用：CrashGuard::record()/armed()/message()/where()/count()（记录一次异常）；是否有待上报异常。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_CRASH_GUARD_HPP
#define TERMCHART_APP_RUNTIME_CRASH_GUARD_HPP

#include <algorithm>
#include <unordered_map>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::app::runtime {

// 崩溃防护：保存最后一次异常消息与位置。
class CrashGuard {
public:
    // 记录一次异常。
    void record(std::string_view message, std::string_view where) {
        message_ = message;
        where_ = where;
        ++count_;
    }
    // 是否有待上报异常。
    bool armed() const noexcept { return count_ != 0; }
    // 读取最后异常消息。
    const std::string& message() const noexcept { return message_; }
    // 读取最后异常位置。
    const std::string& where() const noexcept { return where_; }
    // 累计异常次数。
    std::size_t count() const noexcept { return count_; }
private:
    std::string message_;
    std::string where_;
    std::size_t count_ = 0;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_CRASH_GUARD_HPP
