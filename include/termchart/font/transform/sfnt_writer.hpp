// sfnt_writer.hpp —— L06 字体写侧：sfnt / TTC / OTC 打包（P5）
//
// 写侧统一入口：只吃表集合（tag → 原始表字节），不内置任何解析逻辑；
// 所有解析（cmap/glyf/CFF/…) 仍在 font/parse 唯一归口完成。
// 规程（docs/design/font_layer.md §6.7）：
//   * 表按 tag 升序写入目录，表体 4 字节对齐补零；
//   * 重算 searchRange / entrySelector / rangeShift；
//   * 每张表按大端 UInt32 累加校验和（末尾不足 4 字节按 0 补齐）；
//   * head.checkSumAdjustment：先置 0 算全字体校验和，再回填 0xB1B0AFBA − 和；
//   * 默认丢弃 DSIG（表集合变化后旧签名必然失效，不在本层重新签名）。
// 未知或损坏结构一律显式报错，不做静默修复。
#ifndef TERMCHART_FONT_TRANSFORM_SFNT_WRITER_HPP
#define TERMCHART_FONT_TRANSFORM_SFNT_WRITER_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::font::transform {

/// 由四个字符构造 4 字节大端表 tag（如 font_tag('h','e','a','d')）。
[[nodiscard]] constexpr std::uint32_t font_tag(char a, char b, char c, char d) noexcept {
    return (static_cast<std::uint32_t>(static_cast<unsigned char>(a)) << 24) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(b)) << 16) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(c)) << 8) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(d));
}

/// 由 4 字符字面量构造表 tag（长度不是 4 时返回 0）。
[[nodiscard]] constexpr std::uint32_t font_tag(const char* tag) noexcept {
    if (tag == nullptr || tag[0] == '\0' || tag[1] == '\0' || tag[2] == '\0' || tag[3] == '\0') {
        return 0;
    }
    return font_tag(tag[0], tag[1], tag[2], tag[3]);
}

/// 一张待写入的表：4 字节 tag + 原始字节。
struct SfntTable {
    /// 4 字节大端表标识（用 font_tag 构造）。
    std::uint32_t tag = 0;
    /// 原始表字节（不含对齐填充）。
    std::vector<std::uint8_t> data{};
};

/// 一个待打包的 face：sfnt 版本 + 表集合。
struct SfntFace {
    /// sfnt 版本（0x00010000 为 TrueType，'OTTO' 为 OpenType CFF）。
    std::uint32_t flavor = 0x00010000u;
    /// 表集合（tag 不允许重复）。
    std::vector<SfntTable> tables{};
};

/// sfnt 写出选项。
struct SfntWriteOptions {
    /// 丢弃 DSIG 表（默认 true）；置 false 时原样保留，调用方自行负责重签。
    bool drop_dsig = true;
    /// 打包 TTC/OTC 时按（tag + 内容）去重共享表体（head 永不共享），默认 true。
    bool share_tables = true;
};

/// 将表集合写成独立 sfnt（TTF/OTF）字节流。
///
/// 失败语义：缺 head 表或 tag 重复 → InvalidArgument；表数 > 65535 或总长越界 →
/// OutOfRange。校验和与 head.checkSumAdjustment 按规范重算。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> write_sfnt(
    std::uint32_t flavor, const std::vector<SfntTable>& tables,
    const SfntWriteOptions& options = {}) noexcept;

/// 将多个 face 打包为 TTC/OTC 字节流（'ttcf' 1.0 头）。
///
/// 每个 face 的 head.checkSumAdjustment 按"该 face 自身目录 + 其引用的全部表"
/// 独立计算；缺 head / tag 重复 / faces 为空 → InvalidArgument。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> write_ttc(
    const std::vector<SfntFace>& faces, const SfntWriteOptions& options = {}) noexcept;

/// 从 sfnt/TTC 字节流按 face 读出全部表（复用 font/parse 的 SfntReader，唯一解析真源）。
///
/// flavor_out 非空时写回该 face 的 sfnt 版本；输入损坏/目录重复 tag → ParseError。
[[nodiscard]] TERMCHART_API Result<std::vector<SfntTable>> read_tables(
    const std::uint8_t* data, std::size_t size, std::uint32_t face_index = 0,
    std::uint32_t* flavor_out = nullptr) noexcept;

/// 将独立 sfnt（或指定 face 的表集合）规范化重写：重排目录并重算校验和。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> normalize_sfnt(
    const std::uint8_t* data, std::size_t size, std::uint32_t face_index = 0,
    const SfntWriteOptions& options = {}) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_SFNT_WRITER_HPP
