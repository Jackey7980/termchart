// woff2_font.hpp —— WOFF 2.0（wOF2）解包为 sfnt / TTC 字节流（内部）
//
// 覆盖 W3C WOFF2 规范：表目录（UIntBase128 / 255UInt16 / 已知 tag 索引）、
// Brotli 压缩流、glyf/loca 变换重建（简单/复合字形、bbox 流、指令流、
// overlapSimpleBitmap）、hmtx 变换重建、TTC 集合目录（collection directory）。
// 不使用 brotli 侧库：解压走本仓库自研 brotli_decode。
#ifndef TERMCHART_FONT_PARSE_WOFF2_FONT_HPP
#define TERMCHART_FONT_PARSE_WOFF2_FONT_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::font::parse::detail {

/// 将 WOFF2 字节流解包为可直接交给 SfntReader/TtfFont 的 sfnt（或 TTC）字节流。
/// 失败返回 ParseError / OutOfRange；输出字节自持。
[[nodiscard]] Result<std::vector<std::uint8_t>> unwoff2(const std::uint8_t* data,
                                                        std::size_t size) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_WOFF2_FONT_HPP
