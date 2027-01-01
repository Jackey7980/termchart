// zlib_compress.hpp —— 零依赖 zlib（RFC 1950）压缩：固定 Huffman + LZ77（WOFF 写侧用）
#ifndef TERMCHART_FONT_TRANSFORM_ZLIB_COMPRESS_HPP
#define TERMCHART_FONT_TRANSFORM_ZLIB_COMPRESS_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::font::transform::detail {

/// 将原始字节压成合法 zlib 流（2 字节头 + 单个 BFINAL 固定 Huffman deflate 块 + Adler-32）。
[[nodiscard]] std::vector<std::uint8_t> zlib_compress(const std::uint8_t* data,
                                                      std::size_t size);

}  // namespace termchart::font::transform::detail

#endif  // TERMCHART_FONT_TRANSFORM_ZLIB_COMPRESS_HPP
