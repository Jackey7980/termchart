// @concept C-12 —— 本文件落地：翻译器（按区域与目录翻译消息）
// translator.hpp —— 翻译器
//   调用：Translator::Translator()/translate()/locale()（构造时指定区域）；翻译消息（此处原样返回，目录查询由调用方组合）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_TRANSLATOR_HPP
#define TERMCHART_APP_I18N_TRANSLATOR_HPP

#include "termchart/app/i18n/locale.hpp"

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


// 翻译器：持有区域与目录引用。
class Translator {
public:
    // 构造时指定区域。
    explicit Translator(Locale locale) : locale_(std::move(locale)) {}
    // 翻译消息（此处原样返回，目录查询由调用方组合）。
    std::string_view translate(std::string_view msgid) const { return msgid; }
    // 当前区域。
    const Locale& locale() const noexcept { return locale_; }
private:
    Locale locale_;
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_TRANSLATOR_HPP
