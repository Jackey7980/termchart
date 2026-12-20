// @concept C-01
// hotkey_scope.hpp.hpp —— 快捷键作用域
// 手工填实：按作用域登记快捷键。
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

namespace termchart::kit::widget::core {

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

}  // namespace termchart::kit::widget::core

#endif  // TERMCHART_WIDGET_CORE_HOTKEY_SCOPE_HPP
