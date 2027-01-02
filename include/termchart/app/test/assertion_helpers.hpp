// @concept C-12 —— 本文件落地：断言辅助（提供相等断言并计数）
// assertion_helpers.hpp —— 断言辅助
//   调用：AssertionHelpers::equal_int()/count()/failures()（断言两整数相等）；断言总数。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_ASSERTION_HELPERS_HPP
#define TERMCHART_APP_TEST_ASSERTION_HELPERS_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::test {

// 断言辅助：记录断言次数与失败数。
class AssertionHelpers {
public:
    // 断言两整数相等。
    bool equal_int(std::int64_t a, std::int64_t b) { ++count_; if (a != b) { ++failures_; return false; } return true; }
    // 断言总数。
    std::size_t count() const noexcept { return count_; }
    // 失败数。
    std::size_t failures() const noexcept { return failures_; }
private:
    std::size_t count_ = 0, failures_ = 0;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_ASSERTION_HELPERS_HPP
