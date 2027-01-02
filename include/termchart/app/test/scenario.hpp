// @concept C-12 —— 本文件落地：测试场景（按步骤名序列描述场景）
// scenario.hpp —— 测试场景
//   调用：Scenario::step()/size()/at()（追加一步）；步骤数。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_SCENARIO_HPP
#define TERMCHART_APP_TEST_SCENARIO_HPP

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

// 测试场景：有序步骤名。
class Scenario {
public:
    // 追加一步。
    void step(std::string_view name) { steps_.emplace_back(name); }
    // 步骤数。
    std::size_t size() const noexcept { return steps_.size(); }
    // 第 i 步名称。
    std::string_view at(std::size_t i) const { return i < steps_.size() ? std::string_view(steps_[i]) : std::string_view{}; }
private:
    std::vector<std::string> steps_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_SCENARIO_HPP
