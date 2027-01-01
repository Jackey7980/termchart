// brotli_encode.hpp —— 零依赖 brotli 流写出（RFC 7932，压缩 meta-block；WOFF2 写侧用）
//
// 压缩路径实现完整的 LZ77（64KB 窗口、哈希链匹配）+ 规范 Huffman 前缀码
// （literal / insert&copy / distance 三棵树，复杂前缀码 + 单符号简单前缀码），
// 按 64KB meta-block 分块；若某块压缩后不比未压缩小，则该块退回未压缩
// meta-block，保证输出绝不膨胀且逐块严格符合 RFC 7932。
#ifndef TERMCHART_FONT_TRANSFORM_BROTLI_ENCODE_HPP
#define TERMCHART_FONT_TRANSFORM_BROTLI_ENCODE_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::font::transform::detail {

/// 将原始字节压缩编码为合法 brotli 流（WBITS=16，逐 meta-block 选压缩/未压缩，
/// 尾部终止空块，末字节补零）。与 font/parse/brotli_decode 互为往返。
[[nodiscard]] std::vector<std::uint8_t> brotli_encode(const std::uint8_t* data,
                                                      std::size_t size);

/// 将原始字节编码为合法 brotli 流（WBITS=16，全部未压缩 meta-block + 终止空块）。
/// 无匹配/不可压缩场景的兜底编码。
[[nodiscard]] std::vector<std::uint8_t> brotli_encode_uncompressed(const std::uint8_t* data,
                                                                   std::size_t size);

}  // namespace termchart::font::transform::detail

#endif  // TERMCHART_FONT_TRANSFORM_BROTLI_ENCODE_HPP
