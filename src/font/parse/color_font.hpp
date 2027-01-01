// color_font.hpp —— COLR/CPAL 彩色字形后端（包装已有轮廓后端）
#ifndef TERMCHART_FONT_PARSE_COLOR_FONT_HPP
#define TERMCHART_FONT_PARSE_COLOR_FONT_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/font/parse/font_backend.hpp"
#include "src/font/parse/colr_v1.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/svg_glyph.hpp"

namespace termchart::font::parse::detail {

/// 把 COLR/CPAL 图层合成叠加到内层后端的灰度位图上；无 COLR 时原样透传。
class ColorBackend final : public FontBackend {
public:
    ColorBackend(FontBackendPtr inner, const SfntReader& reader) noexcept;
    [[nodiscard]] Result<TtfGlyph> colr_v1_glyph(std::uint16_t gid, double px) const noexcept;
    [[nodiscard]] Result<TtfGlyph> svg_glyph(std::uint16_t gid, double px) const noexcept;

    [[nodiscard]] bool valid() const noexcept override { return inner_ && inner_->valid(); }
    [[nodiscard]] std::uint64_t identity() const noexcept override {
        return inner_ ? inner_->identity() : 0;
    }
    [[nodiscard]] double units_per_em() const noexcept override {
        return inner_ ? inner_->units_per_em() : 0.0;
    }
    [[nodiscard]] std::uint16_t glyph_count() const noexcept override {
        return inner_ ? inner_->glyph_count() : 0;
    }
    [[nodiscard]] std::uint16_t glyph_index(char32_t cp) const noexcept override {
        return inner_ ? inner_->glyph_index(cp) : 0;
    }
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t g) const noexcept override {
        return inner_ ? inner_->advance_units(g) : 0;
    }
    [[nodiscard]] TtfMetrics metrics(double px) const noexcept override {
        return inner_ ? inner_->metrics(px) : TtfMetrics{};
    }
    [[nodiscard]] Result<TtfGlyph> glyph(char32_t cp, double px) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph_id(std::uint16_t gid, double px) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t cp, double px) const noexcept override {
        return inner_ ? inner_->glyph_outline(cp, px)
                      : Result<GlyphOutline>(GlyphOutline{});
    }
    [[nodiscard]] Result<GlyphOutline> glyph_outline_id(std::uint16_t gid,
                                                        double px) const noexcept override {
        return inner_ ? inner_->glyph_outline_id(gid, px)
                      : Result<GlyphOutline>(GlyphOutline{});
    }
    [[nodiscard]] std::string format_name() const noexcept override {
        if (has_colr_v1_) return "colr-v1";
        if (has_color_) return "colr";
        if (has_sbix_) return "sbix";
        if (has_cbdt_) return "cbdt";
        if (has_svg_) return "svg";
        return inner_ ? inner_->format_name() : "unknown";
    }

private:
    [[nodiscard]] Result<TtfGlyph> sbix_glyph(std::uint16_t gid, double px) const noexcept;
    [[nodiscard]] Result<TtfGlyph> cbdt_glyph(std::uint16_t gid, double px) const noexcept;

    using Color = std::array<std::uint8_t, 4>;
    struct SbixStrike {
        std::uint16_t ppem = 0;
        std::uint16_t ppi = 0;
        std::vector<std::uint32_t> offsets{};  // 相对 strike 起点，长度 numGlyphs+1
    };
    struct CbdtStrike {
        std::uint16_t first = 0;
        std::uint16_t last = 0;
        std::uint16_t ppem = 0;
        std::uint16_t image_format = 0;
        std::uint32_t image_data_offset = 0;
        std::uint8_t bit_depth = 0;
        bool is_ebdt = false;
        std::vector<std::uint32_t> offsets{};
    };
    FontBackendPtr inner_{};
    bool has_color_ = false;
    bool has_colr_v1_ = false;
    ColrV1 colr_v1_{};
    bool has_sbix_ = false;
    bool has_cbdt_ = false;
    bool has_svg_ = false;
    SvgGlyphs svg_{};
    std::vector<std::uint8_t> sbix_bytes_{};
    std::vector<SbixStrike> strikes_{};
    std::vector<std::uint8_t> cblc_bytes_{};
    std::vector<std::uint8_t> cbdt_bytes_{};
    std::vector<std::uint8_t> eblc_bytes_{};
    std::vector<std::uint8_t> ebdt_bytes_{};
    std::vector<CbdtStrike> cbdt_strikes_{};
    std::unordered_map<std::uint16_t, std::vector<std::pair<std::uint16_t, Color>>> layers_{};
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_COLOR_FONT_HPP
