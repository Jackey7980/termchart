// io/char_predicate.hpp —— ASCII 字符判定（L2，header-only）
//
// 为什么不用 std::isdigit / std::isspace：
//   * 它们受 locale 影响（"C" 之外的 locale 会把别的字符判成数字/空白）；
//   * 它们要求参数是 unsigned char 或 EOF，传负值 char 是 UB；
//   * 它们是函数调用（某些实现走 locale 表指针），无法被内联成 SIMD 比较。
// 这里全部是 constexpr 的纯范围比较，编译器可直接向量化，且与 locale 无关。
//
// 只覆盖 ASCII 0x00–0x7F：非 ASCII 字节在 UTF-8 里是多字节序列的一部分，
// 「是不是数字」这类判断必须先解码（util/utf8.hpp），不能按字节猜。
#ifndef TERMCHART_IO_CHAR_PREDICATE_HPP
#define TERMCHART_IO_CHAR_PREDICATE_HPP

namespace termchart::io {

constexpr bool is_digit(char c) noexcept { return c >= '0' && c <= '9'; }

constexpr bool is_upper(char c) noexcept { return c >= 'A' && c <= 'Z'; }

constexpr bool is_lower(char c) noexcept { return c >= 'a' && c <= 'z'; }

constexpr bool is_alpha(char c) noexcept { return is_upper(c) || is_lower(c); }

constexpr bool is_alnum(char c) noexcept { return is_alpha(c) || is_digit(c); }

constexpr bool is_hex_digit(char c) noexcept {
    return is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

// JSON/CSV 口径的空白：空格、\t、\r、\n（外加 \v、\f，与 strtod 的跳过集一致）。
constexpr bool is_space(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}

constexpr bool is_line_break(char c) noexcept { return c == '\n' || c == '\r'; }

// 十六进制值（调用方须先过 is_hex_digit；非法输入返回 0）。
constexpr int hex_value(char c) noexcept {
    if (is_digit(c)) return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

constexpr char to_lower(char c) noexcept { return is_upper(c) ? static_cast<char>(c - 'A' + 'a') : c; }

constexpr char to_upper(char c) noexcept { return is_lower(c) ? static_cast<char>(c - 'a' + 'A') : c; }

// 大小写不敏感比较（只折 ASCII；非 ASCII 字节原样比较）。
constexpr bool equals_ignore_case(const char* a, const char* b, unsigned long n) noexcept {
    for (unsigned long i = 0; i < n; ++i) {
        if (to_lower(a[i]) != to_lower(b[i])) return false;
    }
    return true;
}

}  // namespace termchart::io

#endif  // TERMCHART_IO_CHAR_PREDICATE_HPP
