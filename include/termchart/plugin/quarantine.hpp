// @concept C-07 —— 本文件落地：隔离区（记录被拉黑的插件名及原因）
// quarantine.hpp —— 隔离区
//   调用：Quarantine::block()/unblock()/blocked()/reason()（拉黑一个插件）；解除拉黑。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_PLUGIN_QUARANTINE_HPP
#define TERMCHART_PLUGIN_QUARANTINE_HPP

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

// 隔离区：拉黑插件名到原因。
class Quarantine {
public:
    // 拉黑一个插件。
    void block(std::string_view name, std::string_view reason) { blocked_[std::string(name)] = reason; }
    // 解除拉黑。
    void unblock(std::string_view name) { blocked_.erase(std::string(name)); }
    // 是否被拉黑。
    bool blocked(std::string_view name) const { return blocked_.count(std::string(name)) != 0; }
    // 拉黑原因。
    std::string_view reason(std::string_view name) const {
        auto it = blocked_.find(std::string(name));
        return it == blocked_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> blocked_;
};

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_QUARANTINE_HPP
