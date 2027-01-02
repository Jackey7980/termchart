// @concept C-01 —— 本文件落地：快捷键作用域（按作用域登记快捷键）
// hotkey_scope.hpp —— 快捷键作用域
//   调用：HotkeyScope::add()/contains()（在作用域内登记一个快捷键）；是否包含某快捷键。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_CORE_HOTKEY_SCOPE_HPP
#define TERMCHART_WIDGET_CORE_HOTKEY_SCOPE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 快捷键作用域：作用域名到快捷键集合。
class HotkeyScope {
public:
    // 在作用域内登记一个快捷键。
    void add(std::string_view scope, std::string_view key) { scopes_[std::string(scope)][std::string(key)] = true; }
    // 是否包含某快捷键。
    bool contains(std::string_view scope, std::string_view key) const {
        auto it = scopes_.find(std::string(scope));
        return it != scopes_.end() && it->second.count(std::string(key)) != 0;
    }
private:
    std::unordered_map<std::string, std::unordered_map<std::string, bool>> scopes_;
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_HOTKEY_SCOPE_HPP
