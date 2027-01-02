// @concept C-12 —— 本文件落地：断言记录（记录断言结果与位置）
// assertion.hpp —— 断言记录
//   调用：Assertion::check()/failures()/size()（记录一次断言）；失败数。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_ASSERTION_HPP
#define TERMCHART_APP_DIAG_ASSERTION_HPP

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

// 一条断言结果。
struct AssertionRecord { bool passed = false; std::string expression; std::string where; };

// 断言记录器：保存断言结果供测试汇总。
class Assertion {
public:
    // 记录一次断言。
    void check(bool passed, std::string_view expr, std::string_view where) { records_.push_back({passed, std::string(expr), std::string(where)}); }
    // 失败数。
    std::size_t failures() const noexcept { std::size_t n = 0; for (auto& r : records_) if (!r.passed) ++n; return n; }
    // 总断言数。
    std::size_t size() const noexcept { return records_.size(); }
private:
    std::vector<AssertionRecord> records_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_ASSERTION_HPP
