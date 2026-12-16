// font_loader.cpp —— 格式嗅探与 TtfBackend（P0 底座）
#include "src/font/parse/font_loader.hpp"

#include <memory>
#include <utility>

#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {
namespace {

class TtfBackend final : public FontBackend {
public:
    explicit TtfBackend(TtfFont font) noexcept : font_(std::move(font)) {}

    [[nodiscard]] bool valid() const noexcept override { return font_.valid(); }
    [[nodiscard]] std::uint64_t identity() const noexcept override { return font_.identity(); }
    [[nodiscard]] double units_per_em() const noexcept override { return font_.units_per_em(); }
    [[nodiscard]] std::uint16_t glyph_count() const noexcept override { return font_.glyph_count(); }
    [[nodiscard]] std::uint16_t glyph_index(char32_t cp) const noexcept override {
        return font_.glyph_index(cp);
    }
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t glyph) const noexcept override {
        return font_.advance_units(glyph);
    }
    [[nodiscard]] TtfMetrics metrics(double pixel_size) const noexcept override {
        return font_.valid() ? font_.metrics(pixel_size) : TtfMetrics{};
    }
    [[nodiscard]] Result<TtfGlyph> glyph(char32_t cp, double pixel_size) const noexcept override {
        return font_.valid() ? font_.glyph(cp, pixel_size)
                             : Result<TtfGlyph>(TtfGlyph{});
    }
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t cp,
                                                     double pixel_size) const noexcept override {
        return font_.valid() ? font_.glyph_outline(cp, pixel_size)
                             : Result<GlyphOutline>(GlyphOutline{});
    }
    [[nodiscard]] std::string format_name() const noexcept override { return "ttf"; }

private:
    mutable TtfFont font_;
};

}  // namespace

Result<FontLoadResult> load_font(const std::uint8_t* data, std::size_t size,
                                 const LoadOptions& options) noexcept {
    if (data == nullptr || size == 0) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    const std::uint32_t magic = be32(data);
    const bool collection = magic == 0x74746366u /* ttcf */;
    const bool true_type = magic == 0x00010000u || magic == 0x74727565u /* true */;
    if (collection || true_type) {
        auto font = TtfFont::load(data, size, options.face_index);
        if (!font) {
            return Unexpected<ErrorCode>(font.error());
        }
        FontLoadResult out;
        out.backend = std::make_shared<TtfBackend>(font.value());
        out.ttf = font.value();
        out.has_ttf = true;
        return out;
    }
    return Unexpected<ErrorCode>(ErrorCode::Unsupported);
}

}  // namespace termchart::font::parse::detail
