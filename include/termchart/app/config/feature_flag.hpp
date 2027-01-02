// @concept C-02 —— 本文件落地：特性开关（登记并查询布尔特性开关）
// feature_flag.hpp —— 特性开关
//   调用：FeatureFlag::enable()/disable()/enabled()/count()（打开一个开关）；关闭一个开关。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_FEATURE_FLAG_HPP
#define TERMCHART_APP_CONFIG_FEATURE_FLAG_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::config {

// 特性开关：默认关闭，可显式打开。
class FeatureFlag {
public:
    // 打开一个开关。
    void enable(std::string_view name) { flags_[std::string(name)] = true; }
    // 关闭一个开关。
    void disable(std::string_view name) { flags_[std::string(name)] = false; }
    // 查询是否打开；未登记返回 false。
    bool enabled(std::string_view name) const {
        auto it = flags_.find(std::string(name));
        return it != flags_.end() && it->second;
    }
    // 已登记开关数。
    std::size_t count() const noexcept { return flags_.size(); }
private:
    std::unordered_map<std::string, bool> flags_;
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_FEATURE_FLAG_HPP
