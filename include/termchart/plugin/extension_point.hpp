// @concept C-07 —— 本文件落地：扩展点（按扩展点名登记提供者）
// extension_point.hpp —— 扩展点
//   调用：ExtensionPoint::register_at()/provider()（登记一个提供者）；查询提供者；未登记返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_EXTENSION_POINT_HPP
#define TERMCHART_PLUGIN_EXTENSION_POINT_HPP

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

// 扩展点：扩展点名到提供者。
class ExtensionPoint {
public:
    // 登记一个提供者。
    void register_at(std::string_view point, std::string_view provider) { providers_[std::string(point)] = provider; }
    // 查询提供者；未登记返回空串。
    std::string_view provider(std::string_view point) const {
        auto it = providers_.find(std::string(point));
        return it == providers_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> providers_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_EXTENSION_POINT_HPP
