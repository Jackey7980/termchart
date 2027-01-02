// @concept C-07 —— 本文件落地：插件权限（按插件名记录权限位）
// permissions.hpp —— 插件权限
//   调用：Permissions::grant()/revoke()/of()（授予权限位）；撤销权限位。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_PERMISSIONS_HPP
#define TERMCHART_PLUGIN_PERMISSIONS_HPP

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

// 插件权限：按名字记录权限掩码。
class Permissions {
public:
    // 授予权限位。
    void grant(std::string_view name, std::uint8_t bits) { perms_[std::string(name)] |= bits; }
    // 撤销权限位。
    void revoke(std::string_view name, std::uint8_t bits) { perms_[std::string(name)] &= static_cast<std::uint8_t>(~bits); }
    // 查询权限掩码。
    std::uint8_t of(std::string_view name) const {
        auto it = perms_.find(std::string(name));
        return it == perms_.end() ? 0 : it->second;
    }
private:
    std::unordered_map<std::string, std::uint8_t> perms_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_PERMISSIONS_HPP
