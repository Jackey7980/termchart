// script.hpp —— 码点 → 脚本 / 方向判定（constexpr，零数据表依赖）
//
// 用紧凑区间判断而不是查 detail/unicode 表：这里只需要"能区分方向与断行策略"
// 的粗粒度分类，逐区段 if 比 256KB 区间表更快（无 cache miss）也更小。
// 判错的代价：某个冷门文字被判成 Unknown → 走默认 LTR + 通用断行，不会崩。
#ifndef TERMCHART_TEXT_SHAPING_SCRIPT_HPP
#define TERMCHART_TEXT_SHAPING_SCRIPT_HPP

#include <cstdint>
#include <string_view>

#include "termchart/text_shaping/types.hpp"

namespace termchart::text_shaping {

constexpr Script script_of(char32_t cp) noexcept {
    // ASCII 快速路径：绝大多数文本走这里。
    if (cp < 0x80) {
        const bool letter = (cp >= U'A' && cp <= U'Z') || (cp >= U'a' && cp <= U'z');
        return letter ? Script::Latin : Script::Common;
    }
    if (cp >= 0x0300 && cp <= 0x036F) {
        return Script::Inherited;
    }
    if (cp <= 0x02AF || (cp >= 0x1E00 && cp <= 0x1EFF) || (cp >= 0x2C60 && cp <= 0x2C7F) ||
        (cp >= 0xA720 && cp <= 0xA7FF) || (cp >= 0xAB30 && cp <= 0xAB6F)) {
        return Script::Latin;
    }
    if ((cp >= 0x0370 && cp <= 0x03FF) || (cp >= 0x1F00 && cp <= 0x1FFF)) {
        return Script::Greek;
    }
    if ((cp >= 0x0400 && cp <= 0x052F) || (cp >= 0x2DE0 && cp <= 0x2DFF) ||
        (cp >= 0xA640 && cp <= 0xA69F)) {
        return Script::Cyrillic;
    }
    if (cp >= 0x0530 && cp <= 0x058F) {
        return Script::Armenian;
    }
    if (cp >= 0x0590 && cp <= 0x05FF) {
        return Script::Hebrew;
    }
    if ((cp >= 0x0600 && cp <= 0x06FF) || (cp >= 0x0750 && cp <= 0x077F) ||
        (cp >= 0x08A0 && cp <= 0x08FF) || (cp >= 0xFB50 && cp <= 0xFDFF) ||
        (cp >= 0xFE70 && cp <= 0xFEFF)) {
        return Script::Arabic;
    }
    if (cp >= 0x0700 && cp <= 0x074F) {
        return Script::Syriac;
    }
    if (cp >= 0x0780 && cp <= 0x07BF) {
        return Script::Thaana;
    }
    if (cp >= 0x07C0 && cp <= 0x07FF) {
        return Script::Nko;
    }
    if (cp >= 0x0800 && cp <= 0x083F) {
        return Script::Samaritan;
    }
    if (cp >= 0x0840 && cp <= 0x085F) {
        return Script::Mandaic;
    }
    if (cp >= 0x0900 && cp <= 0x097F) {
        return Script::Devanagari;
    }
    if (cp >= 0x0980 && cp <= 0x09FF) {
        return Script::Bengali;
    }
    if (cp >= 0x0A00 && cp <= 0x0A7F) {
        return Script::Gurmukhi;
    }
    if (cp >= 0x0A80 && cp <= 0x0AFF) {
        return Script::Gujarati;
    }
    if (cp >= 0x0B00 && cp <= 0x0B7F) {
        return Script::Oriya;
    }
    if (cp >= 0x0B80 && cp <= 0x0BFF) {
        return Script::Tamil;
    }
    if (cp >= 0x0C00 && cp <= 0x0C7F) {
        return Script::Telugu;
    }
    if (cp >= 0x0C80 && cp <= 0x0CFF) {
        return Script::Kannada;
    }
    if (cp >= 0x0D00 && cp <= 0x0D7F) {
        return Script::Malayalam;
    }
    if (cp >= 0x0D80 && cp <= 0x0DFF) {
        return Script::Sinhala;
    }
    if (cp >= 0x0E00 && cp <= 0x0E7F) {
        return Script::Thai;
    }
    if (cp >= 0x0E80 && cp <= 0x0EFF) {
        return Script::Lao;
    }
    if (cp >= 0x0F00 && cp <= 0x0FFF) {
        return Script::Tibetan;
    }
    if ((cp >= 0x1000 && cp <= 0x109F) || (cp >= 0xA9E0 && cp <= 0xA9FF) ||
        (cp >= 0xAA60 && cp <= 0xAA7F)) {
        return Script::Myanmar;
    }
    if ((cp >= 0x10A0 && cp <= 0x10FF) || (cp >= 0x1C90 && cp <= 0x1CBF) ||
        (cp >= 0x2D00 && cp <= 0x2D2F)) {
        return Script::Georgian;
    }
    if ((cp >= 0x1100 && cp <= 0x11FF) || (cp >= 0x3130 && cp <= 0x318F) ||
        (cp >= 0xA960 && cp <= 0xA97F) || (cp >= 0xAC00 && cp <= 0xD7FF)) {
        return Script::Hangul;
    }
    if ((cp >= 0x1200 && cp <= 0x139F) || (cp >= 0x2D80 && cp <= 0x2DDF) ||
        (cp >= 0xAB00 && cp <= 0xAB2F)) {
        return Script::Ethiopic;
    }
    if ((cp >= 0x13A0 && cp <= 0x13FF) || (cp >= 0xAB70 && cp <= 0xABBF)) {
        return Script::Cherokee;
    }
    if ((cp >= 0x1400 && cp <= 0x167F) || (cp >= 0x18B0 && cp <= 0x18FF)) {
        return Script::CanadianAboriginal;
    }
    if ((cp >= 0x1780 && cp <= 0x17FF) || (cp >= 0x19E0 && cp <= 0x19FF)) {
        return Script::Khmer;
    }
    if ((cp >= 0x1800 && cp <= 0x18AF) || (cp >= 0x11660 && cp <= 0x1167F)) {
        return Script::Mongolian;
    }
    if (cp >= 0x1A00 && cp <= 0x1A1F) {
        return Script::Buginese;
    }
    if (cp >= 0x1A20 && cp <= 0x1AAF) {
        return Script::TaiTham;
    }
    if (cp >= 0x1B00 && cp <= 0x1B7F) {
        return Script::Balinese;
    }
    if ((cp >= 0x1B80 && cp <= 0x1BBF) || (cp >= 0x1CC0 && cp <= 0x1CCF)) {
        return Script::Sundanese;
    }
    if (cp >= 0x1BC0 && cp <= 0x1BFF) {
        return Script::Batak;
    }
    if (cp >= 0x1CD0 && cp <= 0x1CFF) {
        return Script::Inherited;
    }
    if (cp >= 0x2800 && cp <= 0x28FF) {
        return Script::Braille;
    }
    if (cp >= 0x2E80 && cp <= 0x2FDF) {
        return Script::Han;  // 部首
    }
    if (cp >= 0x3000 && cp <= 0x303F) {
        return Script::Common;  // CJK 标点
    }
    if (cp >= 0x3040 && cp <= 0x309F) {
        return Script::Hiragana;
    }
    if ((cp >= 0x30A0 && cp <= 0x30FF) || (cp >= 0x31F0 && cp <= 0x31FF)) {
        return Script::Katakana;
    }
    if ((cp >= 0x3100 && cp <= 0x312F) || (cp >= 0x31A0 && cp <= 0x31BF)) {
        return Script::Bopomofo;
    }
    if ((cp >= 0x3400 && cp <= 0x4DBF) || (cp >= 0x4E00 && cp <= 0x9FFF) ||
        (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0x20000 && cp <= 0x3FFFF)) {
        return Script::Han;
    }
    if (cp >= 0xA000 && cp <= 0xA4CF) {
        return Script::Yi;
    }
    if ((cp >= 0xA4D0 && cp <= 0xA4FF)) {
        return Script::Lisu;
    }
    if (cp >= 0xA500 && cp <= 0xA63F) {
        return Script::Vai;
    }
    if (cp >= 0xA980 && cp <= 0xA9DF) {
        return Script::Javanese;
    }
    if (cp >= 0xAA80 && cp <= 0xAADF) {
        return Script::TaiViet;
    }
    if (cp >= 0xAA00 && cp <= 0xAA5F) {
        return Script::Cham;
    }
    // 通用符号 / 标点 / 数字 / 表情：归 Common，避免被误判成某种文字的 run。
    if ((cp >= 0x2000 && cp <= 0x27FF) || (cp >= 0x2900 && cp <= 0x2BFF) ||
        (cp >= 0xFF00 && cp <= 0xFF65) || (cp >= 0x1F000 && cp <= 0x1FAFF)) {
        return Script::Common;
    }
    return Script::Unknown;
}

constexpr bool is_rtl(Script script) noexcept {
    switch (script) {
        case Script::Hebrew:
        case Script::Arabic:
        case Script::Syriac:
        case Script::Thaana:
        case Script::Nko:
        case Script::Samaritan:
        case Script::Mandaic:
            return true;
        default:
            return false;
    }
}

// 脚本位：给 ITextShaper::coverage() 做 O(1) 判定。Script 数量必须 < 64。
constexpr std::uint64_t script_bit(Script script) noexcept {
    return 1ull << static_cast<unsigned>(script);
}

inline constexpr std::uint64_t kAllScriptsCovered = ~0ull;

constexpr std::string_view script_name(Script script) noexcept {
    switch (script) {
        case Script::Common: return "Common";
        case Script::Inherited: return "Inherited";
        case Script::Latin: return "Latin";
        case Script::Greek: return "Greek";
        case Script::Cyrillic: return "Cyrillic";
        case Script::Armenian: return "Armenian";
        case Script::Hebrew: return "Hebrew";
        case Script::Arabic: return "Arabic";
        case Script::Syriac: return "Syriac";
        case Script::Thaana: return "Thaana";
        case Script::Nko: return "Nko";
        case Script::Samaritan: return "Samaritan";
        case Script::Mandaic: return "Mandaic";
        case Script::Devanagari: return "Devanagari";
        case Script::Bengali: return "Bengali";
        case Script::Gurmukhi: return "Gurmukhi";
        case Script::Gujarati: return "Gujarati";
        case Script::Oriya: return "Oriya";
        case Script::Tamil: return "Tamil";
        case Script::Telugu: return "Telugu";
        case Script::Kannada: return "Kannada";
        case Script::Malayalam: return "Malayalam";
        case Script::Sinhala: return "Sinhala";
        case Script::Thai: return "Thai";
        case Script::Lao: return "Lao";
        case Script::Tibetan: return "Tibetan";
        case Script::Myanmar: return "Myanmar";
        case Script::Georgian: return "Georgian";
        case Script::Hangul: return "Hangul";
        case Script::Ethiopic: return "Ethiopic";
        case Script::Cherokee: return "Cherokee";
        case Script::CanadianAboriginal: return "CanadianAboriginal";
        case Script::Khmer: return "Khmer";
        case Script::Mongolian: return "Mongolian";
        case Script::Hiragana: return "Hiragana";
        case Script::Katakana: return "Katakana";
        case Script::Bopomofo: return "Bopomofo";
        case Script::Han: return "Han";
        case Script::Yi: return "Yi";
        case Script::Braille: return "Braille";
        case Script::Buginese: return "Buginese";
        case Script::Balinese: return "Balinese";
        case Script::Javanese: return "Javanese";
        case Script::Sundanese: return "Sundanese";
        case Script::Batak: return "Batak";
        case Script::Cham: return "Cham";
        case Script::TaiTham: return "TaiTham";
        case Script::TaiViet: return "TaiViet";
        case Script::Lisu: return "Lisu";
        case Script::Vai: return "Vai";
        case Script::Unknown: break;
    }
    return "Unknown";
}

// 每个 Script 必须能放进 64 位 coverage。
static_assert(static_cast<unsigned>(Script::Unknown) < 64,
              "Script 数量超过 64，coverage 位图会溢出——请改用 span<Script>");

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_SCRIPT_HPP
