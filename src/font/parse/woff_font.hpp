// woff_font.hpp —— WOFF 1.0 容器解包（font/parse 内部）
//
// 只读解包 + 重建 sfnt，再委托既有 sfnt 后端；不引入第三方 zlib。
#ifndef TERMCHART_FONT_PARSE_WOFF_FONT_HPP
#define TERMCHART_FONT_PARSE_WOFF_FONT_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::font::parse::detail {

/// 解包 WOFF 字节流为独立 sfnt 字节流（表按 tag 升序、4 字节对齐）。
[[nodiscard]] Result<std::vector<std::uint8_t>> unwoff(const std::uint8_t* data,
                                                       std::size_t size) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_WOFF_FONT_HPP
