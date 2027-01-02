// @concept C-12 —— 本文件落地：排序规则（按区域比较字符串）
// collation.hpp —— 排序规则
//   调用：Collation::compare()（比较两串：a<b 返回负、相等 0、a>b 正）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_COLLATION_HPP
#define TERMCHART_APP_I18N_COLLATION_HPP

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

// 排序规则：默认按字节序比较。
class Collation {
public:
    // 比较两串：a<b 返回负、相等 0、a>b 正。
    static int compare(std::string_view a, std::string_view b) {
        if (a < b) return -1;
        if (a > b) return 1;
        return 0;
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_COLLATION_HPP
