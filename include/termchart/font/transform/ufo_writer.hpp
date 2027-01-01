// ufo_writer.hpp —— L06 字体写侧：UFO 目录写回（P5）
//
// 与 font/parse 的 UFO 只读后端互为逆过程：把保留曲线的字形轮廓（字体单位、
// y 向上）、步进宽度、码点与基础度量写出为合法 UFO 目录，目录结构：
//   metainfo.plist          creator + formatVersion（1 / 2 / 3）
//   fontinfo.plist          familyName / unitsPerEm / ascender / descender
//   glyphs/contents.plist   字形名 → .glif 文件名
//   glyphs/*.glif           GLIF format 1（UFO 1）或 format 2（UFO 2/3）
//
// 轮廓曲线原样保留：Quadratic 写成 offcurve + qcurve 点，Cubic 写成两个
// offcurve + curve 点，不展平、不近似。component 在写回时展开为轮廓。
// 规程见 docs/design/font_layer.md §6.12（UFO 写回）。
#ifndef TERMCHART_FONT_TRANSFORM_UFO_WRITER_HPP
#define TERMCHART_FONT_TRANSFORM_UFO_WRITER_HPP

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/font/parse/glyph_curve.hpp"

namespace termchart::font::transform {

/// 写回 UFO 的字体级元数据（fontinfo.plist + metainfo.plist）。
struct UfoFontInfo {
    /// 每 em 字体单位数（必须为有限正数）。
    double units_per_em = 1000.0;
    /// 上伸部（字体单位，y 向上）。
    double ascender = 800.0;
    /// 下伸部（字体单位，通常为负）。
    double descender = -200.0;
    /// 字族名（缺失时调用方填占位名）。
    std::string family_name = "Untitled";
    /// UFO 格式版本：1 / 2 / 3；决定 GLIF 采用 format 1 还是 format 2 写法。
    std::uint32_t format_version = 3;
};

/// 单个字形的写回数据。
struct UfoGlyphData {
    /// 字形名；空字符串时按位置自动命名（gid 0 为 `.notdef`，其余 `glyphNNNNN`）。
    std::string name{};
    /// 字形对应的全部码点（写为多个 `<unicode hex="..."/>`）。
    std::vector<char32_t> unicodes{};
    /// 步进宽度（字体单位，非负有限值）。
    double advance = 0.0;
    /// 保留曲线的轮廓（字体单位、y 向上；每个轮廓以 Move 开头）。
    parse::GlyphCurve outline{};
};

/// 把一组字形写出为 UFO 目录（metainfo.plist / fontinfo.plist /
/// glyphs/contents.plist / glyphs/*.glif）。
///
/// 目录不存在时递归创建；已存在时覆盖同名文件（contents.plist 中未列出的
/// 旧 .glif 不会被删除）。文件名由字形名安全化并保证唯一，不安全的字符
/// 替换为 `_`；XML 文本与属性一律转义。
///
/// 失败语义：目录不可创建或文件写入失败 → IoError；元数据非法
/// （format_version 不在 1..3、units_per_em 非正、asc/desc 非有限、步进为负、
/// 坐标非有限、码点超出 Unicode 范围或落在代理区）→ InvalidArgument；
/// 字形数超过 65535 → OutOfRange；显式给出的字形名重复 → InvalidArgument。
[[nodiscard]] TERMCHART_API Status write_ufo(const std::filesystem::path& directory,
                                            const UfoFontInfo& font_info,
                                            const std::vector<UfoGlyphData>& glyphs) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_UFO_WRITER_HPP
