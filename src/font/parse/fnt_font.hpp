// fnt_font.hpp —— Windows FNT / FON(NE) 位图字体后端（font/parse 内部）
#ifndef TERMCHART_FONT_PARSE_FNT_FONT_HPP
#define TERMCHART_FONT_PARSE_FNT_FONT_HPP

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/font/parse/font_backend.hpp"

namespace termchart::font::parse::detail {

/// Windows FNT 位图字体；FON（NE 资源容器）先解出 FNT 资源再解析。
class FntBackend final : public FontBackend {
public:
    explicit FntBackend(std::vector<std::uint8_t> bytes) noexcept;

    [[nodiscard]] bool valid() const noexcept override { return valid_; }
    [[nodiscard]] std::uint64_t identity() const noexcept override { return identity_; }
    [[nodiscard]] double units_per_em() const noexcept override { return units_per_em_; }
    [[nodiscard]] std::uint16_t glyph_count() const noexcept override {
        return static_cast<std::uint16_t>(glyphs_.size());
    }
    [[nodiscard]] std::uint16_t glyph_index(char32_t cp) const noexcept override;
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t glyph) const noexcept override;
    [[nodiscard]] TtfMetrics metrics(double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph(char32_t cp, double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph_id(std::uint16_t gid, double pixel_size) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t, double) const noexcept override {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    [[nodiscard]] std::string format_name() const noexcept override {
        return fon_ ? "fon" : "fnt";
    }

private:
    struct Glyph {
        char32_t codepoint = 0xFFFFFFFFu;
        std::uint16_t width = 0;
        std::uint16_t advance = 0;
        std::uint32_t offset = 0;  // 相对位图数据起点
    };
    bool parse_fnt(const std::uint8_t* p, std::size_t size) noexcept;

    bool valid_ = false;
    bool fon_ = false;
    std::uint64_t identity_ = 0;
    double units_per_em_ = 16.0;
    double ascent_ = 12.0;
    double descent_ = -4.0;
    std::uint16_t pix_height_ = 0;
    std::uint16_t width_bytes_ = 0;
    std::vector<std::uint8_t> data_{};
    std::size_t bits_start_ = 0;
    std::size_t bits_size_ = 0;
    std::vector<Glyph> glyphs_{};
    std::unordered_map<char32_t, std::uint16_t> cmap_{};
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_FNT_FONT_HPP
