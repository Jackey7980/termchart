// @concept C-12 —— 本文件落地：国际化检查（检查模板占位符编号是否连续）
// i18n_lint.hpp —— 国际化检查
//   调用：I18nLint::check()（检查模板的 {N} 是否从 0 连续且无重复；合法返回空串）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_I18N_LINT_HPP
#define TERMCHART_APP_I18N_I18N_LINT_HPP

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

// 国际化检查：校验占位符从 0 连续。
class I18nLint {
public:
    // 检查模板的 {N} 是否从 0 连续且无重复；合法返回空串。
    static std::string check(std::string_view tmpl) {
        bool seen[16] = {};
        std::size_t max_idx = 0;
        for (std::size_t i = 0; i + 2 < tmpl.size(); ++i) {
            if (tmpl[i]=='{' && tmpl[i+1]>='0' && tmpl[i+1]<='9' && tmpl[i+2]=='}') {
                std::size_t idx = static_cast<std::size_t>(tmpl[i+1]-'0');
                if (idx >= 16 || seen[idx]) return "duplicate-or-out-of-range";
                seen[idx] = true; if (idx > max_idx) max_idx = idx;
            }
        }
        for (std::size_t i = 0; i <= max_idx; ++i) if (!seen[i]) return "gap";
        return {};
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_I18N_LINT_HPP
