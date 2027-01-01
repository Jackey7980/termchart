// ufo_font.hpp —— UFO（Unified Font Object 目录结构）字体后端（P4 批 6）
//
// UFO 不是单文件字节流，而是目录：metainfo.plist（格式版本）+ fontinfo.plist
// （upem/升降部/家族名）+ glyphs/contents.plist（字形名→.glif 文件映射）。
// 本后端在构造时一次性读入并解析全部 .glif（轮廓点序列、advance、unicode、
// component），按 GLIF 语义（move/line/curve/qcurve/offcurve）展平成折线，
// 递归展开 component 变换，最终以「y 向下、字体单位」存轮廓（与 Type1/ttf
// 后端同一坐标约定），查询时再按 pixel_size 缩放。
//
// 复用边界：
//   * XML/plist 解析走 L2 公共的 termchart/io/xml.hpp（不在此另写扫描器）；
//   * 轮廓→coverage 位图走 font/parse 共享的 glyph_rasterizer。
//
// 错误语义：
//   * 目录不存在/不可读 → IoError
//   * 目录存在但无 metainfo.plist（不是 UFO）→ Unsupported
//   * XML/plist 结构非法、glif 点序列非法、component 悬空/成环 → ParseError
//   * formatVersion 非 1/2/3 → Unsupported
//   * 字形/unicode 超出 uint16 可表达范围 → OutOfRange
#ifndef TERMCHART_FONT_PARSE_UFO_FONT_HPP
#define TERMCHART_FONT_PARSE_UFO_FONT_HPP

#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/core/point.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "termchart/font/parse/glyph_curve.hpp"

namespace termchart::font::parse::detail {

class UfoBackend final : public FontBackend {
public:
    /// 扫描并解析 UFO 目录；失败不抛异常，错误记录在 last_error()、valid()=false。
    /// LoadOptions 对 UFO 无效（目录本身即单个字体）。
    explicit UfoBackend(const std::filesystem::path& directory) noexcept;

    [[nodiscard]] bool valid() const noexcept override { return valid_; }
    [[nodiscard]] std::uint64_t identity() const noexcept override { return identity_; }
    [[nodiscard]] double units_per_em() const noexcept override { return upem_; }
    [[nodiscard]] std::uint16_t glyph_count() const noexcept override {
        return static_cast<std::uint16_t>(glyphs_.size());
    }
    [[nodiscard]] std::uint16_t glyph_index(char32_t codepoint) const noexcept override;
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t glyph) const noexcept override;
    [[nodiscard]] TtfMetrics metrics(double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph(char32_t codepoint, double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph_id(std::uint16_t gid, double pixel_size) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t codepoint,
                                                      double pixel_size) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline_id(std::uint16_t gid,
                                                        double pixel_size) const noexcept override;
    [[nodiscard]] std::string family_name() const noexcept override { return family_; }
    [[nodiscard]] std::string format_name() const noexcept override { return "ufo"; }

    /// 构造失败时的错误码（Ok 表示成功）。
    [[nodiscard]] ErrorCode last_error() const noexcept { return error_; }

    /// 取保留贝塞尔曲线的轮廓（字体单位、y 向上），component 已展开变换。
    [[nodiscard]] Result<GlyphCurve> outline_curve(std::uint16_t gid) const noexcept;
    /// 码点 → 字形 ID 映射（UFO 的 cmap）。
    [[nodiscard]] const std::unordered_map<char32_t, std::uint16_t>& cmap_map() const noexcept {
        return cmap_;
    }
    /// fontinfo 的 ascender（字体单位）。
    [[nodiscard]] double ascender_units() const noexcept { return ascender_; }
    /// fontinfo 的 descender（字体单位，通常为负）。
    [[nodiscard]] double descender_units() const noexcept { return descender_; }

private:
    struct GlyphData {
        std::vector<std::vector<Point>> contours{};  // y 向下、字体单位
        GlyphCurve curve{};                          // y 向上、保留曲线
        std::uint16_t advance = 0;
    };

    void build(const std::filesystem::path& directory) noexcept;

    std::vector<GlyphData> glyphs_;
    std::unordered_map<char32_t, std::uint16_t> cmap_;
    double upem_ = 1000.0;
    double ascender_ = 800.0;
    double descender_ = -200.0;
    std::string family_;
    bool valid_ = false;
    ErrorCode error_ = ErrorCode::Ok;
    std::uint64_t identity_ = 0;
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_UFO_FONT_HPP
