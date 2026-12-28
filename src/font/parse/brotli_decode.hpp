// brotli_decode.hpp —— 自研 Brotli（RFC 7932）解码器（font/parse 内部）
//
// 仅解码、不编码；输出上限由调用方传入，超限返回 OutOfRange（解压炸弹防护）。
// 不引入第三方 brotli 依赖。
#ifndef TERMCHART_FONT_PARSE_BROTLI_DECODE_HPP
#define TERMCHART_FONT_PARSE_BROTLI_DECODE_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::font::parse::detail {

/// 解压一段 Brotli 流；输出不得超过 max_output。
[[nodiscard]] Result<std::vector<std::uint8_t>> brotli_decode(const std::uint8_t* data,
                                                              std::size_t size,
                                                              std::size_t max_output) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_BROTLI_DECODE_HPP
