// @concept C-07 —— 本文件落地：插件沙箱（按插件名记录沙箱启用状态）
// sandbox.hpp —— 插件沙箱
//   调用：Sandbox::enable()/disable()/enabled()（启用一个插件的沙箱）；禁用一个插件的沙箱。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_SANDBOX_HPP
#define TERMCHART_PLUGIN_SANDBOX_HPP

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

// 插件沙箱：按名字记录是否启用。
class Sandbox {
public:
    // 启用一个插件的沙箱。
    void enable(std::string_view name) { states_[std::string(name)] = true; }
    // 禁用一个插件的沙箱。
    void disable(std::string_view name) { states_[std::string(name)] = false; }
    // 是否启用。
    bool enabled(std::string_view name) const {
        auto it = states_.find(std::string(name));
        return it != states_.end() && it->second;
    }
private:
    std::unordered_map<std::string, bool> states_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_SANDBOX_HPP
