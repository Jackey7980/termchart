// @concept C-12 —— 本文件落地：匿名化（把 id 映射为匿名编号）
// anonymize.hpp —— 匿名化
//   调用：Anonymize::anonymize()（匿名化一个 id；新 id 分配递增编号）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TELEMETRY_ANONYMIZE_HPP
#define TERMCHART_APP_TELEMETRY_ANONYMIZE_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::telemetry {

// 匿名化：把原始 id 映射为稳定的匿名编号。
class Anonymize {
public:
    // 匿名化一个 id；新 id 分配递增编号。
    std::uint64_t anonymize(std::string_view id) {
        auto it = ids_.find(std::string(id));
        if (it != ids_.end()) return it->second;
        std::uint64_t next = ids_.size() + 1;
        ids_[std::string(id)] = next;
        return next;
    }
private:
    std::unordered_map<std::string, std::uint64_t> ids_;
};

}  // namespace termchart::app::telemetry

#endif  // TERMCHART_APP_TELEMETRY_ANONYMIZE_HPP
