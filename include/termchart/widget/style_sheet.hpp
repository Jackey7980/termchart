// style_sheet.hpp —— 类名 → WidgetStyle 映射 + CSS 子集规则表（header-only，无全局状态）
//
// 旧接口（add_class/find/style_of/merge_into）保持精确类名匹配，既有调用方零改动。
// 新接口（add_rule/style_for）按选择器特异性 + 声明顺序层叠：高优先级整条覆盖
// 低优先级（粒度是 WidgetStyle 五态槽，逐字段合并留给未来的主题引擎）。
// 与 CSS 文本的桥接：dsl::CssSheet 由上层解析后把声明转成 WidgetStyle 再 add_rule。
#ifndef TERMCHART_WIDGET_STYLE_SHEET_HPP
#define TERMCHART_WIDGET_STYLE_SHEET_HPP

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "termchart/widget/styles.hpp"

namespace termchart::widget {

struct StyleSelector {
    std::string type;
    std::string id;
    std::string class_name;
    std::string pseudo;
    std::vector<std::string> ancestors;

    [[nodiscard]] std::size_t specificity() const noexcept {
        return (id.empty() ? 0u : 100u) + (class_name.empty() ? 0u : 10u) +
               (pseudo.empty() ? 0u : 10u) + ancestors.size() + (type.empty() ? 0u : 1u);
    }
};

struct StyleRule {
    StyleSelector selector;
    WidgetStyle style;
    std::size_t order = 0;
};

class StyleSheet {
public:
    // 旧接口：注册/覆盖一个类样式。
    void add_class(std::string name, WidgetStyle style) {
        classes_.insert_or_assign(std::move(name), std::move(style));
    }

    // 旧接口：查表；找不到返回 nullptr（调用方据此回落默认样式）。
    [[nodiscard]] const WidgetStyle* find(std::string_view name) const noexcept {
        auto it = classes_.find(std::string(name));
        return it == classes_.end() ? nullptr : &it->second;
    }

    // 旧接口：取样式；找不到返回 fallback（默认空样式）。
    [[nodiscard]] WidgetStyle style_of(std::string_view name,
                                       const WidgetStyle& fallback = {}) const {
        auto it = classes_.find(std::string(name));
        return it == classes_.end() ? fallback : it->second;
    }

    // 旧接口：把某类样式整体赋给 into（覆盖）。
    void merge_into(std::string_view name, WidgetStyle& into) const {
        if (const WidgetStyle* p = find(name)) {
            into = *p;
        }
    }

    // 新接口：规则表；同选择器重复添加时后添加者优先。
    void add_rule(StyleSelector selector, WidgetStyle style) {
        rules_.push_back(StyleRule{std::move(selector), std::move(style), rules_.size()});
    }

    // 按 specificity 再按声明顺序层叠；返回优先级最高的匹配项。
    // 空 selector 字段是通配符；ancestors 只参与优先级计算，不做真实树遍历。
    [[nodiscard]] WidgetStyle style_for(std::string_view type, std::string_view id,
                                        std::string_view class_name,
                                        std::string_view pseudo) const {
        const StyleRule* best = nullptr;
        for (const StyleRule& rule : rules_) {
            if (!rule.selector.type.empty() && rule.selector.type != type) {
                continue;
            }
            if (!rule.selector.id.empty() && rule.selector.id != id) {
                continue;
            }
            if (!rule.selector.class_name.empty() && rule.selector.class_name != class_name) {
                continue;
            }
            if (!rule.selector.pseudo.empty() && rule.selector.pseudo != pseudo) {
                continue;
            }
            if (!best || higher(rule, *best)) {
                best = &rule;
            }
        }
        if (best) {
            return best->style;
        }
        return class_name.empty() ? WidgetStyle{} : style_of(class_name);
    }

    [[nodiscard]] std::size_t rule_count() const noexcept { return rules_.size(); }
    [[nodiscard]] bool empty() const noexcept { return classes_.empty() && rules_.empty(); }

private:
    static bool higher(const StyleRule& a, const StyleRule& b) noexcept {
        const std::size_t sa = a.selector.specificity();
        const std::size_t sb = b.selector.specificity();
        return sa > sb || (sa == sb && a.order > b.order);
    }

    std::unordered_map<std::string, WidgetStyle> classes_;
    std::vector<StyleRule> rules_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_STYLE_SHEET_HPP
