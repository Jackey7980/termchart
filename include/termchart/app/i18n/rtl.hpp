// @concept C-12 —— 本文件落地：RTL 方向判定（按语言码判断是否为从右到左）
// rtl.hpp —— RTL 方向判定
//   调用：Rtl::is_rtl()（语言是否从右到左）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_RTL_HPP
#define TERMCHART_APP_I18N_RTL_HPP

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

// RTL 方向判定：按语言码。
class Rtl {
public:
    // 语言是否从右到左。
    static bool is_rtl(std::string_view language) {
        return language == "ar" || language == "he" || language == "fa" || language == "ur";
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_RTL_HPP
