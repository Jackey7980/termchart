// @concept C-07 —— 本文件落地：共享库加载器（按路径登记已加载的共享库句柄）
// loader_shared.hpp —— 共享库加载器
//   调用：LoaderShared::load()/handle()/unload()（登记一个加载的库）；查询句柄；未加载返回 0。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_LOADER_SHARED_HPP
#define TERMCHART_PLUGIN_LOADER_SHARED_HPP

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

// 共享库加载器：路径到句柄（用整数表示）。
class LoaderShared {
public:
    // 登记一个加载的库。
    bool load(std::string_view path, std::uint64_t handle) { return libs_.emplace(std::string(path), handle).second; }
    // 查询句柄；未加载返回 0。
    std::uint64_t handle(std::string_view path) const {
        auto it = libs_.find(std::string(path));
        return it == libs_.end() ? 0 : it->second;
    }
    // 卸载一个库。
    bool unload(std::string_view path) { return libs_.erase(std::string(path)) != 0; }
private:
    std::unordered_map<std::string, std::uint64_t> libs_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_LOADER_SHARED_HPP
