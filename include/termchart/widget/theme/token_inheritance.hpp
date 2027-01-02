// @concept C-06 —— 本文件落地：令牌继承（记录令牌是否继承父级）
// token_inheritance.hpp.hpp —— 令牌继承
// 本文件：记录令牌是否继承父级。
#ifndef TERMCHART_WIDGET_THEME_TOKEN_INHERITANCE_HPP
#define TERMCHART_WIDGET_THEME_TOKEN_INHERITANCE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::theme {

// 令牌继承：名字到是否继承。
class TokenInheritance {
public:
    // 设置继承标志。
    void set(std::string_view name, bool inherit) { flags_[std::string(name)] = inherit; }
    // 是否继承；未登记默认不继承。
    bool inherits(std::string_view name) const {
        auto it = flags_.find(std::string(name));
        return it != flags_.end() && it->second;
    }
private:
    std::unordered_map<std::string, bool> flags_;
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_TOKEN_INHERITANCE_HPP
