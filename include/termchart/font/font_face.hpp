// font_face.hpp —— L06 字体门面：全库唯一的「字体句柄」
//
// 为什么需要这一层：字体解析（sfnt/cmap/loca/glyf/hmtx）已经在 L06 的
// font/parse/ttf_font 里做完了。整形层（L08）与排版层（L11）真正需要的
// 不是"一个 TTF 解析器"，而是三样东西：
//
//   1. **字体单位（UPEM）语义**。整形必须在 UPEM 空间完成，不能掺像素——
//      否则换个字号就得重新整形，字形缓存与输出尺寸耦合（文档 5.2 的核心论点）。
//   2. **稳定的 identity()**。字形缓存的键必须能区分字体实例，字体一换旧缓存
//      就得自然失效；靠裸指针当地址用，会在释放后被复用地址骗到。
//   3. **可回退的字体链**（见 font_set.hpp）。终端里 CJK 与拉丁常来自不同字体，
//      "一个 run 一个字体"是错的。
//
// 所以本层只做包装：不重复解析、不缓存位图、不碰像素尺寸以外的任何东西。
// 公开头里不做平台分支，加载的路径差异全部落在 .cpp。
#ifndef TERMCHART_FONT_FONT_FACE_HPP
#define TERMCHART_FONT_FONT_FACE_HPP

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "termchart/font/parse/ttf_font.hpp"

namespace termchart::font {

// 一个已解析、不可变、可共享的字体。
//
// 线程安全：构造完成后所有查询都是只读，可跨线程并发调用。
// 空对象（默认构造）是合法的"没有字体"，不是错误——查询全部返回 0/false。
class TERMCHART_API FontFace {
public:
    FontFace() noexcept = default;

    // 失败语义：内存不足/表缺失/越界 → ParseError；参数非法 → InvalidArgument；
    // 文件打不开/读失败 → IoError。
    static Result<FontFace> from_memory(const std::uint8_t* data, std::size_t size) noexcept;
    static Result<FontFace> load_file(std::string_view path);

    [[nodiscard]] bool valid() const noexcept;
    // 进程内唯一（每次成功 load 递增）；空字体返回 0。缓存键用它。
    [[nodiscard]] std::uint64_t identity() const noexcept;

    /// 带选项装载（集合 face 索引、可变字体实例坐标）；默认选项等价于旧重载。
    static Result<FontFace> from_memory(const std::uint8_t* data, std::size_t size,
                                        const parse::LoadOptions& options) noexcept;
    /// 带选项从文件装载；默认选项等价于旧重载。
    static Result<FontFace> load_file(std::string_view path, const parse::LoadOptions& options);
    /// 实际后端格式标识（诊断用，如 "ttf" / "cff" / "woff2"）。
    [[nodiscard]] std::string format_name() const noexcept;

    // ── 格式无关出口（新代码优先使用，旧 ttf() 旁路保持不变）──────────
    /// 码点对应位图；与旧 ttf().glyph() 同源，非 glyf 字体由对应后端产出。
    [[nodiscard]] Result<parse::GlyphBitmap> glyph(char32_t codepoint, double pixel_size) const noexcept;
    /// 码点对应矢量轮廓；位图字体返回 Unsupported。
    [[nodiscard]] Result<parse::GlyphOutline> glyph_outline(char32_t codepoint,
                                                            double pixel_size) const noexcept;
    /// 行高度量（像素）；等价于旧 metrics_px。
    [[nodiscard]] parse::TtfMetrics metrics(double pixel_size) const noexcept;

    // ── UPEM 级裸度量（整形层只用这些）──────────────────────────────────
    [[nodiscard]] double units_per_em() const noexcept;
    [[nodiscard]] std::uint16_t glyph_count() const noexcept;
    // 0 表示 .notdef（该码点在字体里没有对应字形）。
    [[nodiscard]] std::uint16_t glyph_index(char32_t codepoint) const noexcept;
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t glyph) const noexcept;
    [[nodiscard]] bool has_glyph(char32_t codepoint) const noexcept;

    // ── 像素级（排版层换算列宽/行高用，不参与整形）───────────────────────
    [[nodiscard]] double advance_px(char32_t codepoint, double pixel_size) const noexcept;
    [[nodiscard]] parse::TtfMetrics metrics_px(double pixel_size) const noexcept;

    // 底层解析器：只给需要轮廓/位图的渲染侧（raster / gui）用。
    // 整形层**不得**调用它——那正是本层要挡住的东西。
    [[nodiscard]] const parse::TtfFont& ttf() const noexcept;

    // 家族名仅用于展示与诊断；由 FontDatabase 在加载时填入。
    [[nodiscard]] const std::string& name() const noexcept;
    void set_name(std::string name);

private:
    std::shared_ptr<const parse::FontBackend> backend_{};
    // glyph() 内部写字形缓存（memoization），逻辑上不改变字体内容；const API
    // 需要能调用它，否则 format 无关出口在 const FontFace 上无法光栅化。
    mutable parse::TtfFont ttf_{};
    std::string name_{};
};

}  // namespace termchart::font

#endif  // TERMCHART_FONT_FONT_FACE_HPP
