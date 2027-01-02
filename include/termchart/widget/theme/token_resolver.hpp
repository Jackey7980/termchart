// @concept C-06 —— 本文件落地：令牌解析（按名字解析令牌值）
// token_resolver.hpp —— 令牌解析
//   调用：TokenResolver::bind()/resolve()（登记一个令牌值）；解析令牌；未登记返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_THEME_TOKEN_RESOLVER_HPP
#define TERMCHART_WIDGET_THEME_TOKEN_RESOLVER_HPP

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

// 令牌解析：名字到值。
class TokenResolver {
public:
    // 登记一个令牌值。
    void bind(std::string_view name, std::string value) { tokens_[std::string(name)] = std::move(value); }
    // 解析令牌；未登记返回空串。
    std::string_view resolve(std::string_view name) const {
        auto it = tokens_.find(std::string(name));
        return it == tokens_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> tokens_;
};

}  // namespace termchart::widget::theme

#endif  // TERMCHART_WIDGET_THEME_TOKEN_RESOLVER_HPP
