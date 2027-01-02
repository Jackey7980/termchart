// @concept C-07 —— 本文件落地：静态加载器（登记静态注册的插件名）
// loader_static.hpp —— 静态加载器
//   调用：LoaderStatic::add()/has()/size()（登记一个静态插件）；是否已登记。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_LOADER_STATIC_HPP
#define TERMCHART_PLUGIN_LOADER_STATIC_HPP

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

// 静态加载器：静态注册的插件名集合。
class LoaderStatic {
public:
    // 登记一个静态插件。
    void add(std::string_view name) { names_[std::string(name)] = true; }
    // 是否已登记。
    bool has(std::string_view name) const { return names_.count(std::string(name)) != 0; }
    // 插件数。
    std::size_t size() const noexcept { return names_.size(); }
private:
    std::unordered_map<std::string, bool> names_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_LOADER_STATIC_HPP
