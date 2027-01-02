// @concept C-12 —— 本文件落地：布局统计（统计测量与排列次数）
// layout_stats.hpp —— 布局统计
//   调用：LayoutStats::measured()/arranged()/measures()/arranges()（记录一次测量）；记录一次排列。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_LAYOUT_STATS_HPP
#define TERMCHART_APP_DIAG_LAYOUT_STATS_HPP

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

// 布局统计：measure/arrange 调用计数。
class LayoutStats {
public:
    // 记录一次测量。
    void measured() noexcept { ++measures_; }
    // 记录一次排列。
    void arranged() noexcept { ++arranges_; }
    // 测量次数。
    std::size_t measures() const noexcept { return measures_; }
    // 排列次数。
    std::size_t arranges() const noexcept { return arranges_; }
private:
    std::size_t measures_ = 0, arranges_ = 0;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_LAYOUT_STATS_HPP
