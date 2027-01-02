// @concept C-12 —— 本文件落地：复数规则（按数量选择单数或复数形式）
// plural_rules.hpp —— 复数规则
//   调用：PluralRules::select()（选择形式：数量为 1 用单数，其余用复数）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_PLURAL_RULES_HPP
#define TERMCHART_APP_I18N_PLURAL_RULES_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::i18n {

// 复数规则：按数量返回单/复数。
class PluralRules {
public:
    // 选择形式：数量为 1 用单数，其余用复数。
    static std::string_view select(std::size_t count, std::string_view one, std::string_view many) {
        return count == 1 ? one : many;
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_PLURAL_RULES_HPP
