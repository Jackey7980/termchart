// @concept C-06 —— 本文件落地：令牌继承（记录令牌是否继承父级）
// token_inheritance.hpp —— 令牌继承
//   调用：TokenInheritance::set()/inherits()（设置继承标志）；是否继承；未登记默认不继承。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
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
