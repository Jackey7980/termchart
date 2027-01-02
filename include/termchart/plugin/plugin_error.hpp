// @concept C-07 —— 本文件落地：插件错误（按插件名记录错误码）
// plugin_error.hpp —— 插件错误
//   调用：PluginErrors::set()/get()（记录一个错误）；查询错误；未登记返回 None。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_PLUGIN_ERROR_HPP
#define TERMCHART_PLUGIN_PLUGIN_ERROR_HPP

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

// 插件错误码。
enum class PluginError : std::uint8_t { None, NotFound, AbiMismatch, LoadFailed, MissingDependency };

// 插件错误记录：按插件名保存错误码。
class PluginErrors {
public:
    // 记录一个错误。
    void set(std::string_view name, PluginError err) { errors_[std::string(name)] = err; }
    // 查询错误；未登记返回 None。
    PluginError get(std::string_view name) const {
        auto it = errors_.find(std::string(name));
        return it == errors_.end() ? PluginError::None : it->second;
    }
private:
    std::unordered_map<std::string, PluginError> errors_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_PLUGIN_ERROR_HPP
