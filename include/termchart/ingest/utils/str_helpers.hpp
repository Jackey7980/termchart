// ingest/utils/str_helpers.hpp —— ingest 内部字符串辅助（L3，纯头，不对外暴露）
//
// 缺失值匹配用的 FNV-1a 64 位 hash 在这里：missing_detect 用它把内置标记预散列成
// 常量集合，匹配时 O(1)，不拿源字符串逐个 ==（文档 4.4 防雷）。
#ifndef TERMCHART_INGEST_UTILS_STR_HELPERS_HPP
#define TERMCHART_INGEST_UTILS_STR_HELPERS_HPP

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace termchart::ingest {
namespace detail {

[[nodiscard]] constexpr std::uint64_t fnv1a64(std::string_view text) noexcept {
    std::uint64_t hash = 14695981039346656037ULL;
    for (const char c : text) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 1099511628211ULL;
    }
    return hash;
}

// 缺失值标记大小写不敏感：预散列与查询都必须先折叠大小写，
// 否则内置表存 "na" 的 hash，查询 "NA" 永远命中不了。
[[nodiscard]] constexpr std::uint64_t fnv1a64_lower(std::string_view text) noexcept {
    std::uint64_t hash = 14695981039346656037ULL;
    for (const char c : text) {
        const char lowered = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        hash ^= static_cast<unsigned char>(lowered);
        hash *= 1099511628211ULL;
    }
    return hash;
}

}  // namespace detail

[[nodiscard]] constexpr char ascii_lower(char c) noexcept {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

[[nodiscard]] constexpr bool equals_ignore_case(std::string_view a,
                                                std::string_view b) noexcept {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (ascii_lower(a[i]) != ascii_lower(b[i])) return false;
    }
    return true;
}

[[nodiscard]] constexpr bool is_ascii_digit(char c) noexcept { return c >= '0' && c <= '9'; }

[[nodiscard]] constexpr int digit_value(char c) noexcept {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_UTILS_STR_HELPERS_HPP
