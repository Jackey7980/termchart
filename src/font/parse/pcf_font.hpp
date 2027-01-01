// pcf_font.hpp —— X11 PCF 二进制点阵字体后端（font/parse 内部）
#ifndef TERMCHART_FONT_PARSE_PCF_FONT_HPP
#define TERMCHART_FONT_PARSE_PCF_FONT_HPP

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/font/parse/font_backend.hpp"

namespace termchart::font::parse::detail {

/// PCF（Portable Compiled Format）点阵字体；支持未压缩/压缩度量与 gzip 包装。
class PcfBackend final : public FontBackend {
public:
    explicit PcfBackend(std::vector<std::uint8_t> bytes) noexcept;

    [[nodiscard]] bool valid() const noexcept override { return valid_; }
    [[nodiscard]] std::uint64_t identity() const noexcept override { return identity_; }
    [[nodiscard]] double units_per_em() const noexcept override { return units_per_em_; }
    [[nodiscard]] std::uint16_t glyph_count() const noexcept override {
        return static_cast<std::uint16_t>(metrics_.size());
    }
    [[nodiscard]] std::uint16_t glyph_index(char32_t cp) const noexcept override;
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t glyph) const noexcept override;
    [[nodiscard]] TtfMetrics metrics(double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph(char32_t cp, double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph_id(std::uint16_t gid, double pixel_size) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t, double) const noexcept override {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    [[nodiscard]] std::string format_name() const noexcept override { return "pcf"; }

private:
    struct Metric {
        std::int16_t lsb = 0;
        std::int16_t rsb = 0;
        std::int16_t width = 0;
        std::int16_t ascent = 0;
        std::int16_t descent = 0;
    };
    struct BitmapInfo {
        std::uint32_t offset = 0;
        std::uint32_t length = 0;
    };

    bool valid_ = false;
    std::uint64_t identity_ = 0;
    double units_per_em_ = 16.0;
    double ascent_ = 12.0;
    double descent_ = -4.0;
    std::vector<std::uint8_t> data_{};
    std::vector<Metric> metrics_{};
    std::vector<BitmapInfo> bitmaps_{};
    std::unordered_map<char32_t, std::uint16_t> cmap_{};
    std::uint8_t glyph_pad_ = 0;
    bool msb_first_ = true;
    std::size_t bitmap_data_off_ = 0;
    std::size_t bitmap_data_size_ = 0;
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_PCF_FONT_HPP
