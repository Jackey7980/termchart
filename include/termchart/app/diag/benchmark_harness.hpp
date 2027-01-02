// @concept C-12 —— 本文件落地：基准测试骨架（记录多次运行的耗时样本）
// benchmark_harness.hpp —— 基准测试骨架
//   调用：BenchmarkHarness::sample()/fastest()/slowest()/size()（记录一次耗时）；最快耗时；无样本返回 0。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_BENCHMARK_HARNESS_HPP
#define TERMCHART_APP_DIAG_BENCHMARK_HARNESS_HPP

#include <functional>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 基准测试骨架：保存耗时样本并求最小/最大值。
class BenchmarkHarness {
public:
    // 记录一次耗时。
    void sample(double ms) { samples_.push_back(ms); }
    // 最快耗时；无样本返回 0。
    double fastest() const noexcept { return samples_.empty() ? 0.0 : *std::min_element(samples_.begin(), samples_.end()); }
    // 最慢耗时；无样本返回 0。
    double slowest() const noexcept { return samples_.empty() ? 0.0 : *std::max_element(samples_.begin(), samples_.end()); }
    // 样本数。
    std::size_t size() const noexcept { return samples_.size(); }
private:
    std::vector<double> samples_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_BENCHMARK_HARNESS_HPP
