// font_loader.hpp —— font/parse 内部格式嗅探与后端装载
//
// FontFace 只调用这里：按字节结构选择后端，返回格式无关句柄。新增格式时
// 只需在本文件登记嗅探分支并提供对应后端实现。
#ifndef TERMCHART_FONT_PARSE_FONT_LOADER_HPP
#define TERMCHART_FONT_PARSE_FONT_LOADER_HPP

#include <cstddef>
#include <cstdint>

#include "termchart/core/expected.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "termchart/font/parse/ttf_font.hpp"

namespace termchart::font::parse::detail {

/// 装载结果：backend 必填；glyf 路径同时回传 TtfFont 供旧 ttf() 旁路使用。
struct FontLoadResult {
    FontBackendPtr backend{};
    TtfFont ttf{};
    bool has_ttf = false;
};

/// 嗅探字节流并装载对应格式后端。
[[nodiscard]] Result<FontLoadResult> load_font(const std::uint8_t* data, std::size_t size,
                                               const LoadOptions& options) noexcept;

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_FONT_LOADER_HPP
