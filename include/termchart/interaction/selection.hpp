// selection.hpp —— 终端格矩形文本选区 + OSC52 复制
//
// Textual 的拖选/双击选词在 C++ 侧翻译为"格坐标矩形选区"：按下起点、拖拽
// 更新终点、松手定稿；提取按行拼接（含空格、跳过宽字符续接格 U'\0'）。
// 复制只生成 OSC52 序列（term::clipboard 已有写/读原语），是否生效由终端决定。
#ifndef TERMCHART_INTERACTION_SELECTION_HPP
#define TERMCHART_INTERACTION_SELECTION_HPP

#include <cstdint>
#include <string>

#include "termchart/canvas/canvas.hpp"
#include "termchart/core/point.hpp"
#include "termchart/export.hpp"
#include "termchart/term/clipboard.hpp"

namespace termchart::interaction {

struct TextSelection {
    std::uint32_t x0 = 0;
    std::uint32_t y0 = 0;
    std::uint32_t x1 = 0;
    std::uint32_t y1 = 0;
    bool active = false;

    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::uint32_t left() const noexcept;
    [[nodiscard]] std::uint32_t right() const noexcept;
    [[nodiscard]] std::uint32_t top() const noexcept;
    [[nodiscard]] std::uint32_t bottom() const noexcept;
    [[nodiscard]] bool contains(std::uint32_t x, std::uint32_t y) const noexcept;
};

void begin_selection(TextSelection& selection, Point at) noexcept;
void update_selection(TextSelection& selection, Point at) noexcept;
void end_selection(TextSelection& selection) noexcept;

// 从画布提取选区文本（UTF-8，逐行 '\n' 分隔；越界部分裁剪）。
[[nodiscard]] TERMCHART_API std::string extract_text(const canvas::Canvas& canvas,
                                                      const TextSelection& selection);

// 生成把选区文本写入剪贴板的 OSC52 序列；空选区返回空串。
[[nodiscard]] TERMCHART_API std::string copy_selection(
    const canvas::Canvas& canvas, const TextSelection& selection,
    term::ClipboardTarget target = term::ClipboardTarget::Selection);

}  // namespace termchart::interaction

#endif  // TERMCHART_INTERACTION_SELECTION_HPP
