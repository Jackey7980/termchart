// @concept C-07 —— 本文件落地：热重载（记录模块文件的版本戳）
// hot_reload.hpp —— 热重载
//   调用：HotReload::observe()/stamp()（更新一个模块的版本戳）；查询版本戳；未登记返回 0。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_HOT_RELOAD_HPP
#define TERMCHART_PLUGIN_HOT_RELOAD_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::plugin {

// 热重载：按模块名记录版本戳。
class HotReload {
public:
    // 更新一个模块的版本戳。
    void observe(std::string_view module, std::uint64_t stamp) { stamps_[std::string(module)] = stamp; }
    // 查询版本戳；未登记返回 0。
    std::uint64_t stamp(std::string_view module) const {
        auto it = stamps_.find(std::string(module));
        return it == stamps_.end() ? 0 : it->second;
    }
private:
    std::unordered_map<std::string, std::uint64_t> stamps_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_HOT_RELOAD_HPP
