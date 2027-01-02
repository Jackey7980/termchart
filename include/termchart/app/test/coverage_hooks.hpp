// @concept C-12 —— 本文件落地：覆盖率钩子（记录已执行的代码块 id）
// coverage_hooks.hpp —— 覆盖率钩子
//   调用：CoverageHooks::hit()/covered()/size()（标记一个块已执行）；是否已覆盖。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_COVERAGE_HOOKS_HPP
#define TERMCHART_APP_TEST_COVERAGE_HOOKS_HPP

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

// 覆盖率钩子：记录已覆盖的块 id。
class CoverageHooks {
public:
    // 标记一个块已执行。
    void hit(std::uint64_t id) { hits_[id] = true; }
    // 是否已覆盖。
    bool covered(std::uint64_t id) const { return hits_.count(id) != 0; }
    // 覆盖块数。
    std::size_t size() const noexcept { return hits_.size(); }
private:
    std::unordered_map<std::uint64_t, bool> hits_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_COVERAGE_HOOKS_HPP
