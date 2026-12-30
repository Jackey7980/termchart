// brotli_encode.hpp —— 零依赖 brotli 流写出（RFC 7932，uncompressed meta-block；WOFF2 写侧用）
#ifndef TERMCHART_FONT_TRANSFORM_BROTLI_ENCODE_HPP
#define TERMCHART_FONT_TRANSFORM_BROTLI_ENCODE_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::font::transform::detail {

/// 将原始字节编码为合法 brotli 流（WBITS=16，若干未压缩 meta-block + 终止空块）。
/// 体积不优但严格符合 RFC 7932 与 brotli_decode 解码校验。
[[nodiscard]] std::vector<std::uint8_t> brotli_encode_uncompressed(const std::uint8_t* data,
                                                                   std::size_t size);

}  // namespace termchart::font::transform::detail

#endif  // TERMCHART_FONT_TRANSFORM_BROTLI_ENCODE_HPP
