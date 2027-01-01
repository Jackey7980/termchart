// font_merge.hpp —— L06 字体写侧：glyf 字体合并（P6）
//
// 对标 FontTools merge 的安全子集：把 ≥2 个 glyf 轮廓 TrueType 合成一个字体——
// 字形号顺序拼接、码点重映射、复合字形分量重定基；不重缩放、不合并整形表。
// 规程（docs/design/font_layer.md §6.13.3）：输入必须全部是 glyf 轮廓 sfnt 且
// unitsPerEm 一致；简单字形原始字节原样拷贝（点结构零改动），复合字形逐分量
// 重定基（child_index += base）；cmap 重建带碰撞策略；引用字形号的表（kern/
// GSUB/GPOS/彩色/位图/可变等）一律丢弃并入报告；解析复用 font/parse 唯一真源，
// 打包复用 sfnt_writer。
#ifndef TERMCHART_FONT_TRANSFORM_FONT_MERGE_HPP
#define TERMCHART_FONT_TRANSFORM_FONT_MERGE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::font::transform {

/// 一个待合并的输入字体。
struct MergeInput {
    /// 字体字节流（不允许 nullptr + 非零长度）。
    const std::uint8_t* data = nullptr;
    /// 字节长度。
    std::size_t size = 0;
    /// 集合字体（TTC/OTC）中选择的 face 索引，默认 0。
    std::uint32_t face_index = 0;
};

/// 合并选项。
struct MergeOptions {
    /// cmap 码点碰撞处理策略。
    enum class CollisionPolicy : std::uint8_t {
        /// 先输入赢：冲突码点保留最先出现的映射，计数进报告。
        FirstWins = 0,
        /// 冲突即失败：存在碰撞码点 → InvalidArgument。
        Error = 1,
    };
    /// cmap 碰撞策略，默认 FirstWins。
    CollisionPolicy cmap_collisions = CollisionPolicy::FirstWins;
    /// 非空时以该家族名重建 name 表；空则保留首输入的 name 表。
    std::string family_name{};
};

/// 合并报告。
struct MergeReport {
    /// 实际参与合并的输入 face 数。
    std::size_t input_faces = 0;
    /// 每个输入贡献的字形数（按输入顺序）。
    std::vector<std::uint16_t> glyph_counts{};
    /// FirstWins 策略下被跳过的碰撞码点数（Error 策略恒 0）。
    std::uint32_t codepoint_conflicts = 0;
    /// 合并中丢弃的表 tag（去重升序；引用字形号/可变/hinting/DSIG 等）。
    std::vector<std::uint32_t> dropped_tables{};
    /// 合并产物字形总数（含 .notdef）。
    std::uint16_t num_glyphs = 0;
};

/// 将多个 glyf TrueType 合并为一个独立 sfnt 字节流。
///
/// 产物：glyf/loca（长 loca）、head（bbox 并集）、maxp、hmtx（全量重建）、
/// cmap（format 12，BMP 范围另产 format 4）、hhea（首输入行高 + numberOfHMetrics
/// 改写）、post v3.0（重定基后 v2 字形名失效）、OS/2/name 保留首输入（name 受
/// family_name 控制）。
///
/// 失败语义：输入 < 2 / 空输入指针 / family_name 非 UTF-8 → InvalidArgument；
/// CFF/位图等非 glyf 输入 → Unsupported；unitsPerEm 不一致、碰撞策略 Error 且
/// 真有碰撞 → InvalidArgument；合并后 numGlyphs > 65535 或分量重定基越界 →
/// OutOfRange；输入容器损坏 → ParseError。输入 face 数 > 64 → OutOfRange。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> merge_fonts(
    const std::vector<MergeInput>& inputs, const MergeOptions& options = {},
    MergeReport* report = nullptr) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_FONT_MERGE_HPP
