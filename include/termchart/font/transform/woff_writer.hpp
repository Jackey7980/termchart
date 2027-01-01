// woff_writer.hpp —— L06 字体写侧：WOFF 1.0 / WOFF2 编码（P5）
//
// * WOFF 1.0：每表 zlib 压缩，压缩后不更小时按规范存原文（compLength == origLength）。
// * WOFF2：glyf/loca 优先写成变换版（transformVersion 0：卸出简单/复合字形坐标与
//   指令流的 §5.1/§5.2 变换，loca 的 transformLength 固定为 0）；缺头表或结构
//   不可无损编码时自动回退 null transform（glyf/loca flags 0xCA/0xCB，hmtx flag
//   0x03，其余表 (0<<6)|index，未知 tag 走 index 63 转义）。brotli 流由自研编码器
//   真正压缩（LZ77 哈希链匹配 + 规范 Huffman 前缀码，逐块压缩/未压缩择优；严格
//   RFC 7932 合法，见 docs/design/font_layer.md §6.6.3）。
// 输入统一先经 sfnt_writer::write_sfnt 规范化（表排序、校验和、head 调整、DSIG 丢弃），
// 返回字节流可被 parse 层 woff/woff2 解包回等价 sfnt。
#ifndef TERMCHART_FONT_TRANSFORM_WOFF_WRITER_HPP
#define TERMCHART_FONT_TRANSFORM_WOFF_WRITER_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/export.hpp"

namespace termchart::font::transform {

/// 将表集合编码为 WOFF 1.0 字节流（单字体）。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> write_woff(
    std::uint32_t flavor, const std::vector<SfntTable>& tables,
    const SfntWriteOptions& options = {}) noexcept;

/// 将表集合编码为 WOFF 2.0 字节流（单字体；glyf/loca 变换版，不可编码时回退 null transform）。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> write_woff2(
    std::uint32_t flavor, const std::vector<SfntTable>& tables,
    const SfntWriteOptions& options = {}) noexcept;

/// 将多个 face 打包为 WOFF2 集合（ttcf flavor；glyf/loca 变换版，跨 face 共享表体去重）。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> write_woff2_collection(
    const std::vector<SfntFace>& faces, const SfntWriteOptions& options = {}) noexcept;

/// 将 sfnt/TTC 字节流指定 face 转为 WOFF 1.0。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> to_woff(
    const std::uint8_t* data, std::size_t size, std::uint32_t face_index = 0,
    const SfntWriteOptions& options = {}) noexcept;

/// 将 sfnt/TTC 字节流指定 face 转为 WOFF 2.0。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> to_woff2(
    const std::uint8_t* data, std::size_t size, std::uint32_t face_index = 0,
    const SfntWriteOptions& options = {}) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_WOFF_WRITER_HPP
