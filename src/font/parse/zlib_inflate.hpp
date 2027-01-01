// zlib_inflate.hpp —— font/parse 内部零依赖 DEFLATE/zlib 解压（WOFF / PCF.GZ）
//
// 只做解压，不压缩。输出上限由调用方给定，超限返回 OutOfRange；坏 zlib 头、
// 坏 Huffman、Adler-32 不符均返回 ParseError。不抛异常、不分配超大缓冲。
#ifndef TERMCHART_FONT_PARSE_ZLIB_INFLATE_HPP
#define TERMCHART_FONT_PARSE_ZLIB_INFLATE_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::font::parse::detail {

/// 解压 zlib 流（RFC 1950 + RFC 1951）；max_output 为解码后字节数上限。
[[nodiscard]] Result<std::vector<std::uint8_t>> zlib_inflate(const std::uint8_t* data,
                                                             std::size_t size,
                                                             std::size_t max_output) noexcept;

/// 解压 gzip 流（RFC 1952，供 PCF.GZ 使用）；输出上限语义同 zlib_inflate。
[[nodiscard]] Result<std::vector<std::uint8_t>> gzip_inflate(const std::uint8_t* data,
                                                             std::size_t size,
                                                             std::size_t max_output) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_ZLIB_INFLATE_HPP
