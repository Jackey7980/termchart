// shape_pipeline.hpp —— 整形唯一执行入口（run 内整形 / 整段整形）
//
// 文档把入口定成"传入纯净 run → 吐 GlyphInfo"。真正被上层（L11 排版、L10 画布、
// L12 图表）调用的却是**整段文本**：没人愿意先自己切 Bidi、再为每个 run 造
// ShapeInput。所以这里给两个入口，职责不重叠：
//
//   shape_run  ：一个 run（方向/脚本已定）→ 选 shaper → 查缓存 → 整形 → 回写缓存；
//   shape_text ：整段文本 → analyze_runs 切 run → 逐 run 走 shape_run → 归并。
//
// 归并规则（也是本文件唯一有"算法"的地方）：
//   * cluster 统一抬成**整段码点下标**（run 内 cluster 是 run 局部，加 begin 偏移）；
//   * 基础方向为 RTL 时**倒序拼接 run**（一级重排），run 内字形顺序由 shaper 负责；
//   * missing_glyphs 逐 run 或累积。
//
// 不做的事：不选字体（FontSet 覆盖解析）、不算像素（输出是 UPEM 单位）、不换行
// （L11 的 ILineBreakPolicy）。越过这三条，整形层就会开始依赖上层策略。
#ifndef TERMCHART_TEXT_SHAPING_SHAPE_PIPELINE_HPP
#define TERMCHART_TEXT_SHAPING_SHAPE_PIPELINE_HPP

#include <cstdint>
#include <span>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/font/font_set.hpp"
#include "termchart/text_shaping/glyph_allocator.hpp"
#include "termchart/text_shaping/core/shape_cache.hpp"
#include "termchart/text_shaping/types.hpp"

namespace termchart::text_shaping {

// 单个 run 整形。
//   cache 可为 nullptr（不做缓存）；arena 可为 nullptr（用默认 pmr 资源）。
// 空文本 → 成功的空输出（不是错误）；fonts 为空/未设 → InvalidArgument。
// shaper 返回的错误原样上抛：插件失败是 bug，不用"退回 basic"掩盖。
[[nodiscard]] TERMCHART_API Result<ShapeOutput> shape_run(const ShapeInput& input,
                                                          ShapeCache* cache = nullptr,
                                                          GlyphResource* arena = nullptr);

// 整段文本整形（一次调用出全部字形，按视觉顺序）。
//   features 透传给每个 run；clusters 语义由 shaper 负责（这里恒为 1 码点 1 cluster）。
[[nodiscard]] TERMCHART_API Result<ShapeOutput> shape_text(std::span<const char32_t> text,
                                                           const font::FontSet& fonts,
                                                           ShapeCache* cache = nullptr,
                                                           GlyphResource* arena = nullptr,
                                                           std::uint32_t features = 0);

// 字形序列的总步进（UPEM 单位，含 advance_x 之和）。排版层算行宽用。
[[nodiscard]] TERMCHART_API std::int64_t total_advance_units(const ShapeOutput& output) noexcept;

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_SHAPE_PIPELINE_HPP
