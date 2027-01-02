// @concept C-07 —— 本文件落地：插件宿主（登记插件描述符并按名字查询）
// plugin_host.hpp —— 插件宿主
//   调用：PluginHost::load()/unload()/loaded()/count()（登记一个插件；同名返回 false）；卸载一个插件；不存在返回 false。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_PLUGIN_HOST_HPP
#define TERMCHART_APP_RUNTIME_PLUGIN_HOST_HPP

#include <algorithm>
#include <unordered_map>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::app::runtime {

// 插件宿主：记录已加载插件名。
class PluginHost {
public:
    // 登记一个插件；同名返回 false。
    bool load(std::string_view name) { return names_.emplace(std::string(name), true).second; }
    // 卸载一个插件；不存在返回 false。
    bool unload(std::string_view name) { return names_.erase(std::string(name)) != 0; }
    // 查询是否已加载。
    bool loaded(std::string_view name) const { return names_.count(std::string(name)) != 0; }
    // 已加载数。
    std::size_t count() const noexcept { return names_.size(); }
private:
    std::unordered_map<std::string, bool> names_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_PLUGIN_HOST_HPP
