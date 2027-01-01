// font_convert.hpp —— L06 字体写侧：跨格式转换（P5）
//
// 转换只做「轮廓格式」层面的事：
//   * TrueType（glyf/loca 二次贝塞尔）↔ OpenType-CFF（CFF 三次贝塞尔）；
//   * CFF2 → CFF1（落在 CFF 写侧）；
//   * UFO 目录 → 独立 sfnt（默认 TrueType 轮廓）；
//   * sfnt/TTC/WOFF/WOFF2 → UFO 目录（写回，保留二次/三次轮廓曲线）；
//   * WOFF/WOFF2/TTC/OTC → 独立 sfnt 无损解包（Auto 目标保持原轮廓格式）。
// 规程（docs/design/font_layer.md §6.7）：转换是有损的，不承诺位级还原；
// 轮廓格式转换时 hinting（fpgm/prep/cvt /hintmask 指令）、可变字体表与 DSIG
// 会被丢弃并在 ConvertReport::dropped_tables 中列出；Auto 透传仅解包并丢弃
// DSIG。解析一律复用 font/parse 的唯一真源。
#ifndef TERMCHART_FONT_TRANSFORM_FONT_CONVERT_HPP
#define TERMCHART_FONT_TRANSFORM_FONT_CONVERT_HPP

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::font::transform {

/// 目标轮廓格式。
enum class OutlineFormat : std::uint8_t {
    /// 自动：解包容器为独立 sfnt，保持源轮廓格式不变（无损透传）。
    Auto = 0,
    /// glyf/loca 二次贝塞尔轮廓（sfnt 版本 0x00010000）。
    TrueType = 1,
    /// CFF 三次贝塞尔轮廓（sfnt 版本 'OTTO'）。
    Cff = 2,
};

/// 字体转换选项。
struct ConvertRequest {
    /// 集合字体（TTC/OTC）中选择的 face 索引，默认 0。
    std::uint32_t face_index = 0;
    /// 目标轮廓格式。
    OutlineFormat target = OutlineFormat::Auto;
    /// 三次→二次贝塞尔近似时允许的最大误差（字体单位，默认 0.5）。
    double cubic_tolerance = 0.5;
};

/// 转换报告：格式识别与丢失项统计。
struct ConvertReport {
    /// 输入识别出的格式：TrueType / OpenType-CFF / WOFF / WOFF2 / TTC / UFO。
    std::string source_format{};
    /// 输出格式：TrueType / OpenType-CFF。
    std::string target_format{};
    /// 转换中丢弃的源表 tag（用 font_tag 编码，按源表顺序）。
    std::vector<std::uint32_t> dropped_tables{};
    /// 因三次→二次近似产生的近似字形数（误差超出阈值时按段细分，计数近似字形）。
    std::uint32_t approximated_glyphs = 0;
};

/// 将字体字节流（sfnt/TTC/WOFF/WOFF2）转换为指定轮廓格式的独立 sfnt。
///
/// report 非空时写回格式识别与丢弃表统计（即使转换失败，source_format 可能已填）。
/// 失败语义：数据过短或不是可识别字体 → Unsupported；容器/表损坏 → ParseError；
/// face_index 越界 → OutOfRange；请求的转换不受支持（如既无 glyf 也无 CFF/CFF2
/// 轮廓的 sfnt）→ Unsupported。CFF2 源在 Auto 下原样透传，target=Cff 时按默认
/// 实例重建为 CFF1。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> convert_font(
    const std::uint8_t* data, std::size_t size, const ConvertRequest& request = {},
    ConvertReport* report = nullptr) noexcept;

/// 将 UFO 目录转换为一套独立 sfnt 字节流（默认 TrueType 轮廓）。
///
/// 目标为 OutlineFormat::Cff 时生成 OpenType-CFF（三次曲线按原样保留）。
/// 失败语义：目录不存在/不可读 → IoError；不是 UFO → Unsupported；UFO 内容损坏 →
/// ParseError。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> convert_ufo_to_sfnt(
    const std::filesystem::path& directory, const ConvertRequest& request = {},
    ConvertReport* report = nullptr) noexcept;

/// 将字体字节流（sfnt/TTC/WOFF/WOFF2）写出为 UFO v3 目录。
///
/// 轮廓曲线原样保留（TrueType 二次曲线 / CFF·CFF2 三次曲线，不近似不展平），
/// 同时写出：upem / ascender / descender（hhea 或 head 的单位化度量换算回字体
/// 单位）、familyName（name 表 nameID 1，缺失用 "Converted"）、字形名（post
/// format 2 自定义名优先，其次首个码点 uniXXXX / uXXXXX，再次 glyphNNNNN）、
/// 码点（cmap 反向映射，支持多码点）与步进宽度（hmtx）。UFO 不承载 hinting、
/// layout、位图等表，这些不会写入 UFO，也不计入 dropped_tables。
///
/// request 仅使用 face_index；target / cubic_tolerance 忽略。
/// 失败语义：数据过短或不是可识别字体 → Unsupported；容器/表损坏/无可用轮廓 →
/// ParseError·Unsupported；目录创建或写入失败 → IoError。
[[nodiscard]] TERMCHART_API Status convert_font_to_ufo(
    const std::uint8_t* data, std::size_t size, const std::filesystem::path& directory,
    const ConvertRequest& request = {}, ConvertReport* report = nullptr) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_FONT_CONVERT_HPP
