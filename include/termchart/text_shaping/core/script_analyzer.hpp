// script_analyzer.hpp —— 段落 → run 切分（方向 + 脚本）
//
// 这是"整形前的分段器"，不是完整 UBA（Unicode Bidirectional Algorithm）。
// 实现的规则足以让中英混排、中英 + 数字、简单阿语/希语段落得到正确顺序：
//
//   * 强 LTR 字（拉丁/希腊/西里尔/亚美尼亚/格鲁吉亚…）→ LTR；
//   * 强 RTL 字（希伯来/阿拉伯/叙利亚/塔纳/曼达）→ RTL；
//   * 中性（Common/Inherited/Unknown）取**两侧最近强方向**：都是 RTL 才归 RTL；
//   * 数字（Common 子集）保持 LTR——这是实务里最常见的"阿语里的 123"；
//   * run 内再按 script 细分，Common/Inherited 跟随前一个非 Common 脚本。
//
// 明确不做：嵌套括号的镜像、EN/AN 优先级、显式嵌入控制符（RLE/LRE/PDF）。
// 这些都是完整 UBA 才需要的，终端里的实际收益远小于复杂度；真要支持，
// 换一个 ITextShaper/分析器插件即可。
#ifndef TERMCHART_TEXT_SHAPING_SCRIPT_ANALYZER_HPP
#define TERMCHART_TEXT_SHAPING_SCRIPT_ANALYZER_HPP

#include <cstddef>
#include <span>
#include <vector>

#include "termchart/export.hpp"
#include "termchart/text_shaping/types.hpp"

namespace termchart::text_shaping {

// 一个 run：码点下标半开区间 [begin, end)，方向与脚本已确定。
struct TextRun {
    std::size_t begin = 0;
    std::size_t end = 0;
    Script script = Script::Common;
    Direction direction = Direction::LeftToRight;

    [[nodiscard]] std::size_t length() const noexcept { return end - begin; }
};

// 任何输入都能切（不返回 Result）：空文本 → 空 run 列表。
TERMCHART_API std::vector<TextRun> analyze_runs(std::span<const char32_t> text);

// 段落基础方向：首个强方向字符的方向；无强字符 → LTR。
TERMCHART_API Direction paragraph_direction(std::span<const char32_t> text);

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_SCRIPT_ANALYZER_HPP
