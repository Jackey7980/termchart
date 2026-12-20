// @concept C-07
// conformance.hpp.hpp —— 一致性检查
// 手工填实：按名字记录能力是否通过一致性检查。
#ifndef TERMCHART_PLUGIN_CONFORMANCE_HPP
#define TERMCHART_PLUGIN_CONFORMANCE_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::kit::plugin {

// 一致性检查：按名字记录通过状态。
class Conformance {
public:
    // 记录一个检查结果。
    void set(std::string_view name, bool ok) { results_[std::string(name)] = ok; }
    // 查询是否通过；未登记默认失败。
    bool passed(std::string_view name) const {
        auto it = results_.find(std::string(name));
        return it != results_.end() && it->second;
    }
private:
    std::unordered_map<std::string, bool> results_;
};

}  // namespace termchart::kit::plugin

#endif  // TERMCHART_PLUGIN_CONFORMANCE_HPP
