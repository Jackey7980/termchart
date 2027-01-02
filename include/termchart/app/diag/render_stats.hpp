// @concept C-12 —— 本文件落地：渲染统计（统计绘制的原语数）
// render_stats.hpp —— 渲染统计
//   调用：RenderStats::count()/get()/total()（累计一个原语）；读取某类原语计数。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_RENDER_STATS_HPP
#define TERMCHART_APP_DIAG_RENDER_STATS_HPP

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

// 渲染统计：按原语类型计数。
class RenderStats {
public:
    // 累计一个原语。
    void count(std::string_view kind, std::size_t n = 1) { stats_[std::string(kind)] += n; }
    // 读取某类原语计数。
    std::size_t get(std::string_view kind) const {
        auto it = stats_.find(std::string(kind));
        return it == stats_.end() ? 0 : it->second;
    }
    // 总原语数。
    std::size_t total() const noexcept { std::size_t n = 0; for (auto& s : stats_) n += s.second; return n; }
private:
    std::unordered_map<std::string, std::size_t> stats_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_RENDER_STATS_HPP
