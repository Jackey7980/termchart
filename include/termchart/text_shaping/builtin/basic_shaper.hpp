// basic_shaper.hpp —— 零依赖兜底整形器（cmap + hmtx，一比一映射）
//
// 能力边界（诚实声明）：
//   * 一个码点 → 一个字形，cluster 保持原码点下标；
//   * 只用 cmap 与 hmtx：没有 GSUB（连写/形态）、没有 GPOS（mark 定位/字距）；
//   * 组合附加符输出为**独立字形**，advance 通常为 0，靠渲染侧的"零宽叠放"
//     落到前一格上——不是完美排版，但不会吞字；
//   * RTL run 输出前整体反转（视觉顺序），cluster 保留逻辑下标。
//
// coverage = 全脚本兜底：任何插件都缺席时它必须能接住，否则终端里连
// "把字原样显示出来"都做不到。要做真的阿语连写，注册一个 coverage 覆盖
// Arabic 的插件即可（registry 按 coverage 优先级选择，兜底永远排最后）。
#ifndef TERMCHART_TEXT_SHAPING_BASIC_SHAPER_HPP
#define TERMCHART_TEXT_SHAPING_BASIC_SHAPER_HPP

#include <string_view>

#include "termchart/export.hpp"
#include "termchart/text_shaping/i_text_shaper.hpp"

namespace termchart::text_shaping {

class TERMCHART_API BasicShaper final : public ITextShaper {
public:
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] std::uint64_t coverage() const noexcept override;
    [[nodiscard]] Result<ShapeOutput> shape(const ShapeInput& input,
                                            GlyphResource* alloc) override;
};

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_BASIC_SHAPER_HPP
