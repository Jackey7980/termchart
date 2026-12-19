// color_font.hpp —— COLR/CPAL 彩色字形后端（包装已有轮廓后端）
#ifndef TERMCHART_FONT_PARSE_COLOR_FONT_HPP
#define TERMCHART_FONT_PARSE_COLOR_FONT_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/font/parse/font_backend.hpp"
#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {

/// 把 COLR/CPAL 图层合成叠加到内层后端的灰度位图上；无 COLR 时原样透传。
class ColorBackend final : public FontBackend {
public:
    ColorBackend(FontBackendPtr inner, const SfntReader& reader) noexcept;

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
    [[nodiscard]] std::string format_name() const noexcept override {
        return has_color_ ? "colr" : (inner_ ? inner_->format_name() : "unknown");
    }

private:
    using Color = std::array<std::uint8_t, 4>;
    FontBackendPtr inner_{};
    bool has_color_ = false;
    std::unordered_map<std::uint16_t, std::vector<std::pair<std::uint16_t, Color>>> layers_{};
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_COLOR_FONT_HPP
