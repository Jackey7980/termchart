// @concept C-12 —— 本文件落地：矩阵运行器（按参数组合运行测试函数）
// matrix_runner.hpp —— 矩阵运行器
//   调用：MatrixRunner::axis()/run()/combo()/rec()（登记一维参数）；运行所有组合；回调接收参数索引向量。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_MATRIX_RUNNER_HPP
#define TERMCHART_APP_TEST_MATRIX_RUNNER_HPP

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

// 矩阵运行器：对参数组合逐一执行回调。
class MatrixRunner {
public:
    // 登记一维参数。
    void axis(std::vector<int> values) { axes_.push_back(std::move(values)); }
    // 运行所有组合；回调接收参数索引向量。
    std::size_t run(std::function<void(const std::vector<int>&)> fn) const {
        std::size_t count = 0;
        std::vector<int> combo(axes_.size());
        std::function<void(std::size_t)> rec = [&](std::size_t depth) {
            if (depth == axes_.size()) { if (fn) fn(combo); ++count; return; }
            for (int v : axes_[depth]) { combo[depth] = v; rec(depth + 1); }
        };
        rec(0);
        return count;
    }
private:
    std::vector<std::vector<int>> axes_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_MATRIX_RUNNER_HPP
