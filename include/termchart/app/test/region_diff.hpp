// @concept C-12 —— 本文件落地：区域差异（逐格比较两个文本区域）
// region_diff.hpp —— 区域差异
//   调用：RegionDiff::first_diff()（比较两文本，返回首个不同位置；相同返回 npos）。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_REGION_DIFF_HPP
#define TERMCHART_APP_TEST_REGION_DIFF_HPP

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

// 区域差异：返回不同字符的位置。
class RegionDiff {
public:
    // 比较两文本，返回首个不同位置；相同返回 npos。
    static std::size_t first_diff(std::string_view a, std::string_view b) {
        std::size_t n = a.size() < b.size() ? a.size() : b.size();
        for (std::size_t i = 0; i < n; ++i) if (a[i] != b[i]) return i;
        return a.size() == b.size() ? static_cast<std::size_t>(-1) : n;
    }
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_REGION_DIFF_HPP
