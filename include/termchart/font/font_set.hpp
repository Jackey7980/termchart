// font_set.hpp —— 覆盖优先的字体链（主字体 + 后备字体）
//
// 终端里"一个 run 一个字体"是错的：同一行中文常来自字体 B、拉丁来自字体 A。
// 所以整形层拿到的不是一个 FontFace，而是一个按覆盖关系解析的链：
// 码点 c 归属「第一个声明覆盖 c 的字体」，都没覆盖才退回 primary 画 .notdef。
//
// 顺序即优先级，本类不做任何"更优字体"打分——那是 FontDatabase 的家族选择，
// 不该混进覆盖解析（否则同一个码点在不同上下文落到不同字体，缓存全废）。
#ifndef TERMCHART_FONT_FONT_SET_HPP
#define TERMCHART_FONT_FONT_SET_HPP

#include <cstddef>
#include <cstdint>
#include <vector>

#include "termchart/export.hpp"
#include "termchart/font/font_face.hpp"

namespace termchart::font {

class TERMCHART_API FontSet {
public:
    FontSet() = default;

    // 设定主字体（无效字体被忽略，链不变）。
    void set_primary(FontFace face);
    // 追加后备字体（无效字体被忽略）。
    void add_fallback(FontFace face);

    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] const FontFace& at(std::size_t index) const noexcept;
    [[nodiscard]] const FontFace& primary() const noexcept;

    // 第一个覆盖该码点的字体；都不覆盖返回 nullptr（调用方决定 .notdef 策略）。
    [[nodiscard]] const FontFace* resolve(char32_t codepoint) const noexcept;
    // 覆盖解析失败时退回 primary：整形层要的是一个"能画 .notdef 的字体"。
    [[nodiscard]] const FontFace* resolve_or_primary(char32_t codepoint) const noexcept;

    // 链的指纹（identity 序列的 FNV-1a）。字形缓存键用它，字体换/顺序变即失效。
    [[nodiscard]] std::uint64_t fingerprint() const noexcept;

    void clear() noexcept;

private:
    std::vector<FontFace> faces_{};
};

}  // namespace termchart::font

#endif  // TERMCHART_FONT_FONT_SET_HPP
