// @concept C-07 —— 本文件落地：插件发现（按路径登记发现的插件描述）
// discovery.hpp —— 插件发现
//   调用：Discovery::add()/name_of()/size()（登记一个发现路径）；查询路径对应插件名；未发现返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_DISCOVERY_HPP
#define TERMCHART_PLUGIN_DISCOVERY_HPP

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

// 插件发现：路径到插件名。
class Discovery {
public:
    // 登记一个发现路径。
    void add(std::string_view path, std::string_view name) { found_[std::string(path)] = name; }
    // 查询路径对应插件名；未发现返回空串。
    std::string_view name_of(std::string_view path) const {
        auto it = found_.find(std::string(path));
        return it == found_.end() ? std::string_view{} : std::string_view(it->second);
    }
    // 发现数。
    std::size_t size() const noexcept { return found_.size(); }
private:
    std::unordered_map<std::string, std::string> found_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_DISCOVERY_HPP
