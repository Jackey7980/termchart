// ttx.hpp —— L06 字体写侧：TTX 式 XML dump / compile 往返（P6）
//
// 对标 FontTools ttx 的双向流：dump 把 sfnt/TTC face 变成 TTX 风格 XML 文本，
// compile 把 XML 编译回独立 sfnt。XML 结构对标 TTX（根元素 <ttFont>、每表一个
// 同名子元素），但不承诺与 fontTools 输出字节级兼容——目标是本层自洽往返：
//   * dump → compile 重建等价字体（结构化清单之外的表逐字节原样回写）；
//   * compile → dump 幂等（同字体两次 dump 文本一致）。
// 规程（docs/design/font_layer.md §6.13.1）：结构化表 = head/hhea/maxp/hmtx/cmap
// (format 4/12)/name/loca/glyf/post(v3.0)，其余表 <raw><hexdata> 原样往返。
// 解析复用 font/parse 唯一真源，打包复用 sfnt_writer；错误一律显式返回，不静默修复。
#ifndef TERMCHART_FONT_TRANSFORM_TTX_HPP
#define TERMCHART_FONT_TRANSFORM_TTX_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::font::transform {

/// TTX dump 选项。
struct TtxDumpOptions {
    /// 集合字体（TTC/OTC）中选择的 face 索引，默认 0。
    std::uint32_t face_index = 0;
};

/// dump 报告：结构化表 / 原样表清单与字形数。
struct TtxReport {
    /// 走结构化（逐字段）编码的表 tag（按 dump 输出顺序）。
    std::vector<std::uint32_t> structured_tables{};
    /// 以 raw hex 原样往返的表 tag（按 dump 输出顺序）。
    std::vector<std::uint32_t> raw_tables{};
    /// glyf 字形数（无 glyf 时为 0）。
    std::size_t glyph_count = 0;
};

/// 将字体字节流（sfnt/TTC 按 face_index）dump 为 TTX 式 XML 文本。
///
/// 失败语义：数据过短或不是可识别字体 → Unsupported；容器/表损坏或结构化表
/// 字段非法 → ParseError；face_index 越界 → OutOfRange。report 非空时写回
/// 结构化/原样表清单（即使失败也可能已部分填写）。
[[nodiscard]] TERMCHART_API Result<std::string> dump_ttx(
    const std::uint8_t* data, std::size_t size, const TtxDumpOptions& options = {},
    TtxReport* report = nullptr) noexcept;

/// 将 TTX 式 XML 文本编译为独立 sfnt 字节流。
///
/// 校验和与 head.checkSumAdjustment 按规范重算。<glyf> 元素存在时 loca 由编译
/// 结果重建；显式 <loca> 与编译结果不一致 → ParseError。
/// 失败语义：XML 语法/结构非法、hex 载荷非法、字段越界、表元素重复、未知子元素
/// → ParseError；root 非 <ttFont> 或零表 → ParseError / InvalidArgument；
/// 输出表数 > 4096 或 XML 嵌套深度 > 64 → OutOfRange。
[[nodiscard]] TERMCHART_API Result<std::vector<std::uint8_t>> compile_ttx(
    std::string_view xml) noexcept;

}  // namespace termchart::font::transform

#endif  // TERMCHART_FONT_TRANSFORM_TTX_HPP
