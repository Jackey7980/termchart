// font_backend.hpp —— 格式无关的字体后端接口与加载选项
//
// 本接口是 font/parse/ 多格式扩容的公共缝：FontFace 只持有 FontBackend，
// 不关心字节来自 glyf / CFF / 位图 / 容器；每种格式在 font/parse/ 下提供
// 一个实现。所有查询构造后只读，错误走 Result/Unexpected，不抛异常。
//
// 这里刻意使用运行时多态：后端由字节流嗅探后在运行时选择，且 FontFace 跨
// 格式统一持有；它不是 S8 之后 scene/widget 那种"无虚表 Node 树"，那些树
// 的遍历是编译期已知的组合。静态 concept 无法在单一 FontFace 句柄里承载
// 异构后端，故保留这条有边界的虚接口。
#ifndef TERMCHART_FONT_PARSE_FONT_BACKEND_HPP
#define TERMCHART_FONT_PARSE_FONT_BACKEND_HPP

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/font/parse/ttf_font.hpp"

namespace termchart::font::parse {

/// 可变字体轴坐标：键为 4 字节轴 tag，值为用户坐标（加载时钳到 fvar 轴范围）。
using VariationCoords = std::vector<std::pair<std::uint32_t, double>>;

/// 字体加载选项；默认等价于旧行为（face 0、默认实例）。
struct LoadOptions {
    /// 字体集合内的面序号；非集合字体只能为 0。
    std::uint32_t face_index = 0;
    /// 可变字体实例坐标；空表示默认实例。
    VariationCoords variations{};
};

/// 所有字体格式共用的后端接口（构造完成后不可变、可并发查询）。
class FontBackend {
public:
    /// 虚析构：后端经 shared_ptr 持有（实现单元提供 vtable 锚点）。
    virtual ~FontBackend();

    /// 是否成功解析出可用字体。
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    /// 进程内唯一标识；上层字形缓存键。
    [[nodiscard]] virtual std::uint64_t identity() const noexcept = 0;
    /// 每 em 的字体单位数；位图字体取最近 strike 的 PIXEL_SIZE。
    [[nodiscard]] virtual double units_per_em() const noexcept = 0;
    /// 字形数量（含 .notdef）。
    [[nodiscard]] virtual std::uint16_t glyph_count() const noexcept = 0;
    /// 码点 → 字形号；缺失返回 0（.notdef）。
    [[nodiscard]] virtual std::uint16_t glyph_index(char32_t codepoint) const noexcept = 0;
    /// 字体单位步进宽。
    [[nodiscard]] virtual std::uint16_t advance_units(std::uint16_t glyph) const noexcept = 0;
    /// 行高度量（像素，按 pixel_size 缩放）。
    [[nodiscard]] virtual TtfMetrics metrics(double pixel_size) const noexcept = 0;
    /// 码点对应位图（带缓存；缺失回退 .notdef，再不行空白位图）。
    [[nodiscard]] virtual Result<TtfGlyph> glyph(char32_t codepoint, double pixel_size) const noexcept = 0;
    /// 按字形 ID 取位图（COLR 图层等需要直接引用 glyph ID）；默认不支持。
    [[nodiscard]] virtual Result<TtfGlyph> glyph_id(std::uint16_t, double) const noexcept {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    /// 码点对应轮廓（像素空间折线；位图字体返回 Unsupported）。
    [[nodiscard]] virtual Result<GlyphOutline> glyph_outline(char32_t codepoint,
                                                             double pixel_size) const noexcept = 0;
    /// 按字形 ID 取轮廓（COLR v1 PaintGlyph 需要）；默认不支持。
    [[nodiscard]] virtual Result<GlyphOutline> glyph_outline_id(std::uint16_t,
                                                                double) const noexcept {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    /// 家族名（从 name/fontinfo 读取；缺失返回空串）。
    [[nodiscard]] virtual std::string family_name() const noexcept { return {}; }
    /// 格式标识（诊断用，如 "ttf" / "cff" / "woff2"）。
    [[nodiscard]] virtual std::string format_name() const noexcept { return "unknown"; }
};

/// 后端共享指针；FontFace 用它跨格式统一持有字体。
using FontBackendPtr = std::shared_ptr<const FontBackend>;

}  // namespace termchart::font::parse

#endif  // TERMCHART_FONT_PARSE_FONT_BACKEND_HPP
