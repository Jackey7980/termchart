// table_edit.hpp —— L06 字体写侧：表级编辑（P6）
//
// TTX"打开文件改一张表再存回"工作流的程序化等价物：读出表集合 → 调用方
// 增/删/换表 → 重打包。是 sfnt_writer 表集合 API 之上的薄封装，不引入第二套
// 解析；解析复用 font/parse 唯一真源，打包复用 sfnt_writer。
// 规程（docs/design/font_layer.md §6.13.4）：产物必须是 font_validate 无 Error
// 级诊断的合法 sfnt；TTC 输入按 face_index 取单 face，产物一律独立 sfnt。
#ifndef TERMCHART_FONT_TRANSFORM_TABLE_EDIT_HPP
#define TERMCHART_FONT_TRANSFORM_TABLE_EDIT_HPP

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"

namespace termchart::font::transform {

/// 从字体字节流（sfnt/TTC）按 face_index 读出表集合。
///
/// 失败语义：数据过短或不是可识别字体 → Unsupported；容器/目录损坏或 tag 重复
/// → ParseError；face_index 越界 → OutOfRange。
[[nodiscard]] TERMCHART_API Result<SfntFace> load_face(
    const std::uint8_t* data, std::size_t size, std::uint32_t face_index = 0) noexcept;

/// 将表集合重新打包为独立 sfnt（校验和与 head.checkSumAdjustment 重算）。
///
/// 失败语义：缺 head 表或 tag 重复 → InvalidArgument；表数 > 65535 或总长越界
/// → OutOfRange（透传 sfnt_writer）。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> save_face(
    const SfntFace& face, const SfntWriteOptions& options = {}) noexcept;

/// 按 tag 查表；缺失返回 nullptr。
[[nodiscard]] TERMCHART_API const SfntTable* find_table(const SfntFace& face,
                                                        std::uint32_t tag) noexcept;

/// 替换或追加一张表：tag 已存在则原地替换字节，不存在则追加。
///
/// 失败语义：tag 为 0 或 bytes 为空 → InvalidArgument；face 中已有重复 tag 条目
/// → ParseError（防御损坏集合，不猜测改哪一份）。
[[nodiscard]] TERMCHART_API Status replace_table(SfntFace& face, std::uint32_t tag,
                                                 std::vector<std::uint8_t> bytes) noexcept;

/// 删除一张表。
///
/// 失败语义：tag 不存在 → InvalidArgument。
[[nodiscard]] TERMCHART_API Status remove_table(SfntFace& face, std::uint32_t tag) noexcept;

/// 解析 name 表并把家族相关记录改为 family。
///
/// nameID 1（family）/16（typographic family）替换为 family；nameID 4（full name）
/// 与 6（PostScript 名）按 family + 现有 subfamily（nameID 2/17，缺省 "Regular"）
/// 重算——PostScript 名另行安全化（非 ASCII/空白字符 → '-'，截断至 63 字符）；
/// 其余记录原样保留（记录元数据与文本都不动）。platform 0/3 记录写 UTF-16BE，
/// platform 1 记录写 ASCII（family 非 ASCII 字符以 '?' 记入）。记录按
/// (platformID, platEncID, langID, nameID) 稳定排序、stringOffset 重排。
/// 无 name 表时新建最小 name 表（Windows (3,1) 与 Mac (1,0) 各一组 nameID 1/4/6）。
///
/// 失败语义：name 表格式非 0、记录截断、stringOffset/length 越界 → ParseError；
/// family 为空或含非法 UTF-8 序列 → InvalidArgument。
[[nodiscard]] TERMCHART_API Status rename_family(SfntFace& face, std::string_view family) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_TABLE_EDIT_HPP
