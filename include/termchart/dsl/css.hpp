// css.hpp —— CSS 子集解析（L17）
//
// 支持范围（明确列出）：类型选择器、`#id`、`.class`、`:focus`/`:hover`/
// `:active`/`:disabled`、后代选择器（仅记录祖先名，匹配由上层按语义做）、
// `--var: value` 变量与 `$var` 引用、层叠顺序（后出现者优先级更高）。
// 不支持：@media、伪元素、属性选择器、calc()、嵌套规则、CSS Grid 语法。
#ifndef TERMCHART_DSL_CSS_HPP
#define TERMCHART_DSL_CSS_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "termchart/export.hpp"

namespace termchart::dsl {

struct CssSelector {
    std::string type;
    std::string id;
    std::string class_name;
    std::string pseudo;
    std::vector<std::string> ancestors;  // 祖先类型/#id/.class（按出现顺序）

    [[nodiscard]] std::size_t specificity() const noexcept;
};

struct CssDeclaration {
    std::string property;
    std::string value;
};

struct CssRule {
    CssSelector selector;
    std::vector<CssDeclaration> declarations;
    std::size_t order = 0;
};

struct CssSheet {
    std::vector<CssRule> rules;
    std::unordered_map<std::string, std::string> variables;
};

[[nodiscard]] TERMCHART_API CssSheet parse_css(std::string_view source);

// 解析 $var 引用（只展开一层，避免环）；未定义变量返回原串。
[[nodiscard]] TERMCHART_API std::string resolve_css_var(std::string_view value,
                                                         const CssSheet& sheet);

}  // namespace termchart::dsl

#endif  // TERMCHART_DSL_CSS_HPP
