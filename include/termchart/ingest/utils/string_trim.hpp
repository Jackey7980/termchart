// ingest/utils/string_trim.hpp —— 零拷贝 trim（L3，纯头）
//
// 防雷（文档 4.7）：只挪首尾指针，绝不 new std::string。千万行 CSV 里，
// 一次 trim 一次拷贝 = 千万次分配，这是硬性能门槛。
#ifndef TERMCHART_INGEST_UTILS_STRING_TRIM_HPP
#define TERMCHART_INGEST_UTILS_STRING_TRIM_HPP

#include <cstddef>
#include <string_view>

namespace termchart::ingest {

constexpr bool is_ascii_space(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

[[nodiscard]] constexpr std::string_view trim_left(std::string_view text) noexcept {
    std::size_t i = 0;
    while (i < text.size() && is_ascii_space(text[i])) ++i;
    return text.substr(i);
}

[[nodiscard]] constexpr std::string_view trim_right(std::string_view text) noexcept {
    std::size_t n = text.size();
    while (n > 0 && is_ascii_space(text[n - 1])) --n;
    return text.substr(0, n);
}

[[nodiscard]] constexpr std::string_view trim(std::string_view text) noexcept {
    return trim_right(trim_left(text));
}

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_UTILS_STRING_TRIM_HPP
