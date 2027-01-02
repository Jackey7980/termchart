// @concept C-12 —— 本文件落地：指标计数（按名字累计整数指标）
// metrics.hpp —— 指标计数
//   调用：Metrics::inc()/get()/size()（增加某指标）；读取指标；不存在返回 0。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_METRICS_HPP
#define TERMCHART_APP_DIAG_METRICS_HPP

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

// 指标表：按名字累计计数。
class Metrics {
public:
    // 增加某指标。
    void inc(std::string_view name, std::int64_t delta = 1) { values_[std::string(name)] += delta; }
    // 读取指标；不存在返回 0。
    std::int64_t get(std::string_view name) const {
        auto it = values_.find(std::string(name));
        return it == values_.end() ? 0 : it->second;
    }
    // 指标数。
    std::size_t size() const noexcept { return values_.size(); }
private:
    std::unordered_map<std::string, std::int64_t> values_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_METRICS_HPP
