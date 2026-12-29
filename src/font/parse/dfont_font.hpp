// dfont_font.hpp —— Mac dfont（资源叉容器，P4 批 5）：只做容器解包
//
// dfont 不是轮廓格式，而是 Mac 资源叉文件：16 字节头（数据区/映射区偏移与
// 长度）+ 资源映射（type list → reference list → 资源数据偏移/长度）。本层
// 只负责把映射里类型为 'sfnt'/'CFF ' 的资源字节流按资源 id 升序取出来，再
// 委托 font_loader 的内嵌字体分支（sfnt_reader / cff_font）得到真实 face；
// 本文件不重新解析任何字体表。
//
// 错误语义：
//   - 头部/映射/引用表/资源长度越界或截断 → ParseError
//   - face_index 超出字体资源数量 → OutOfRange
//   - 没有任何 'sfnt'/'CFF ' 资源（只是带图标的资源叉）→ Unsupported
#ifndef TERMCHART_FONT_PARSE_DFONT_FONT_HPP
#define TERMCHART_FONT_PARSE_DFONT_FONT_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::font::parse::detail {

/// 结构嗅探：16 字节头 + 资源映射头 + type list 首项可读，且 type list 中
/// 至少含一个 'sfnt'/'CFF ' 字体资源类型。只做边界检查，不解引用资源数据。
[[nodiscard]] bool looks_like_dfont(const std::uint8_t* data, std::size_t size) noexcept;

/// 提取 face_index 对应的内嵌字体字节流。
/// 资源按资源 id 升序编号（同 id 时 'sfnt' 排在 'CFF ' 之前）。
/// 返回字节流副本（调用方持有所有权）。
[[nodiscard]] Result<std::vector<std::uint8_t>> extract_dfont_font(
    const std::uint8_t* data, std::size_t size, std::uint32_t face_index) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_DFONT_FONT_HPP
