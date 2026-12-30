// subset.hpp —— L06 字体写侧：字体子集化（P5）
//
// 输入必须是 sfnt（TTF/OTF）；TTC 需用 face_index 指定 face。输出为规范 sfnt 字节流。
// 支持：
//   * TrueType 轮廓：简单/复合字形闭包、重新编号（glyph 0 固定保留）、glyf/loca 重建、
//     hmtx/hhea/maxp/head 更新、cmap format 4/12 重建、post format 2 字形名重映射、
//     COLR v0 闭包与重映射、SVG 表字形区间重映射；
//   * CFF（OTTO）轮廓：CharStrings INDEX 过滤、charset 重建（保留 SID/字形名）、
//     自定义 Encoding 重映射、FDArray/FDSelect/Private 与 local Subrs 原样保留；
//   * 布局表（GSUB/GPOS/GDEF/JSTF/MATH/kern）默认丢弃并记录，keep_layout_tables=true
//     时若存在则返回 Unsupported（不做整形等价子集）；
//   * 变体表（fvar/gvar/avar/HVAR/VVAR/MVAR/cvar）默认丢弃并记录，keep_variation=true
//     时若存在则返回 Unsupported（无法安全重编号）；
//   * 位图表（EBDT/EBLC/CBDT/CBLC/sbix）、hdmx/LTSH/VDMX、DSIG 一律丢弃并记录。
// 未知结构不静默修复：无法安全重写的表返回 Unsupported 而不是猜测。
#ifndef TERMCHART_FONT_TRANSFORM_SUBSET_HPP
#define TERMCHART_FONT_TRANSFORM_SUBSET_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::font::transform {

/// 子集请求。
struct SubsetRequest {
    /// 集合字体 face 索引；非集合为 0。
    std::uint32_t face_index = 0;
    /// 按码点保留（经 cmap 映射到字形号；未映射码点忽略）。
    std::vector<char32_t> codepoints{};
    /// 额外按原字形号保留（越界返回 OutOfRange）。
    std::vector<std::uint16_t> glyphs{};
    /// 是否保留布局表；默认丢弃。
    bool drop_layout_tables = true;
    /// 是否保留变体表；默认丢弃。
    bool drop_variation_tables = true;
    /// 是否处理 COLR/SVG 等彩色字形表（默认开启；COLR v1 暂不支持返回 Unsupported）。
    bool keep_color_tables = true;
};

/// 子集结果诊断。
struct SubsetReport {
    /// 原字体字形数。
    std::uint32_t original_glyph_count = 0;
    /// 子集后字形数。
    std::uint32_t glyph_count = 0;
    /// 被丢弃的表 tag 列表（按丢弃顺序）。
    std::vector<std::uint32_t> dropped_tables{};
    /// 输出轮廓格式是否 CFF。
    bool cff_outline = false;
};

/// 对 sfnt 字节流执行子集化。不抛异常；失败返回错误码。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> subset_font(
    const std::uint8_t* data, std::size_t size, const SubsetRequest& request,
    SubsetReport* report = nullptr) noexcept;

/// 仅按码点建子集的便捷重载。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> subset_font_by_codepoints(
    const std::uint8_t* data, std::size_t size, const std::vector<char32_t>& codepoints,
    std::uint32_t face_index = 0, SubsetReport* report = nullptr) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_SUBSET_HPP
