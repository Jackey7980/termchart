// @concept C-12 —— 本文件落地：区域设置（保存语言与地区字符串）
// locale.hpp.hpp —— 区域设置
// 本文件：保存语言与地区字符串。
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
