// @concept C-12 —— 本文件落地：区域设置（保存语言与地区字符串）
// locale.hpp —— 区域设置
//   调用：Locale::公开符号见正文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_LOCALE_HPP
#define TERMCHART_APP_I18N_LOCALE_HPP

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

// 区域设置：语言与地区。
struct Locale {
    std::string language = "en";  // 语言码
    std::string region;           // 地区码（可空）
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_LOCALE_HPP
