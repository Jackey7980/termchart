// @concept C-12 —— 本文件落地：模糊比较（按容差比较两个浮点数）
// fuzzy_compare.hpp.hpp —— 模糊比较
// 本文件：按容差比较两个浮点数。
#ifndef TERMCHART_APP_TEST_FUZZY_COMPARE_HPP
#define TERMCHART_APP_TEST_FUZZY_COMPARE_HPP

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

// 模糊比较：按绝对容差比较浮点。
class FuzzyCompare {
public:
    // 用容差构造。
    explicit FuzzyCompare(double epsilon) noexcept : epsilon_(epsilon) {}
    // 两值是否近似相等。
    bool equal(double a, double b) const noexcept {
        double d = a > b ? a - b : b - a;
        return d <= epsilon_;
    }
private:
    double epsilon_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_FUZZY_COMPARE_HPP
