// i_text_shaper.hpp —— 整形器插件契约
//
// 一个 shaper 只负责"给定一个 run（方向/脚本已定）→ 字形序列"。
// 它**不**负责：切 run（ScriptAnalyzer）、缓存（ShapeCache）、回退字体选择
// （FontSet::resolve）。这三件事在管道里各有一处，插件不能越界。
//
// 为什么返回 Result 而不是裸 ShapeOutput：整形失败是真实可发生的（字体为空、
// 内存耗尽）。文档的裸返回值会让失败退化成"空 glyphs"，调用方分不清"空文本"
// 和"整形炸了"。fail-loud 取向见 docs/design/registry.md。
#ifndef TERMCHART_TEXT_SHAPING_I_TEXT_SHAPER_HPP
#define TERMCHART_TEXT_SHAPING_I_TEXT_SHAPER_HPP

#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/text_shaping/glyph_allocator.hpp"
#include "termchart/text_shaping/core/script.hpp"
#include "termchart/text_shaping/types.hpp"

namespace termchart::text_shaping {

class TERMCHART_API ITextShaper {
public:
    virtual ~ITextShaper();

    ITextShaper(const ITextShaper&) = delete;
    ITextShaper& operator=(const ITextShaper&) = delete;

    [[nodiscard]] virtual std::string_view name() const noexcept = 0;

    // 支持的脚本位图（script_bit 的或）。~0ull = 兜底，什么都能接。
    [[nodiscard]] virtual std::uint64_t coverage() const noexcept = 0;

    // 整形一个 run。glyphs 必须由 alloc 分配（FrameArena / pmr pool）。
    // 前置条件：input.fonts 非空且至少有一个有效字体。
    [[nodiscard]] virtual Result<ShapeOutput> shape(const ShapeInput& input,
                                                   GlyphResource* alloc) = 0;

    [[nodiscard]] bool supports(Script script) const noexcept {
        return (coverage() & script_bit(script)) != 0;
    }

protected:
    ITextShaper() = default;
};

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_I_TEXT_SHAPER_HPP
