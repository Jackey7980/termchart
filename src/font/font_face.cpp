// font_face.cpp —— 字体门面实现（解析全部落在 font/parse/，按格式自动分发）
#include "termchart/font/font_face.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>

#include "src/font/parse/font_loader.hpp"
#include "src/font/parse/ufo_font.hpp"

namespace termchart::font {

Result<FontFace> FontFace::from_memory(const std::uint8_t* data, std::size_t size) noexcept {
    return from_memory(data, size, parse::LoadOptions{});
}

Result<FontFace> FontFace::from_memory(const std::uint8_t* data, std::size_t size,
                                       const parse::LoadOptions& options) noexcept {
    auto loaded = parse::detail::load_font(data, size, options);
    if (!loaded) {
        return Unexpected<ErrorCode>(loaded.error());
    }
    FontFace out;
    out.backend_ = loaded.value().backend;
    if (loaded.value().has_ttf) {
        out.ttf_ = loaded.value().ttf;
    }
    return out;
}

Result<FontFace> FontFace::load_file(std::string_view path) {
    return load_file(path, parse::LoadOptions{});
}

Result<FontFace> FontFace::load_file(std::string_view path, const parse::LoadOptions& options) {
    if (path.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    // char8_t 路径：Windows 上无 BOM 的窄字符路径按本地码页解码，含中文时
    // 直接 ifstream(std::string) 会打不开，必须走 filesystem::path。
    const std::u8string u8(path.begin(), path.end());
    const std::filesystem::path p(u8);

    std::error_code ec;
    if (std::filesystem::is_directory(p, ec) && !ec) {
        // UFO 是目录结构而非单文件字节流：直接交给 UFO 后端扫描目录。
        auto backend = std::make_shared<parse::detail::UfoBackend>(p);
        if (!backend->valid()) {
            return Unexpected<ErrorCode>(backend->last_error());
        }
        FontFace out;
        out.backend_ = std::move(backend);
        return out;
    }
    if (!std::filesystem::is_regular_file(p, ec)) {
        return Unexpected<ErrorCode>(ErrorCode::IoError);
    }
    std::ifstream in(p, std::ios::binary);
    if (!in) {
        return Unexpected<ErrorCode>(ErrorCode::IoError);
    }
    std::vector<std::uint8_t> bytes;
    in.seekg(0, std::ios::end);
    const auto end = in.tellg();
    if (end <= 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    bytes.resize(static_cast<std::size_t>(end));
    in.seekg(0, std::ios::beg);
    in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!in) {
        return Unexpected<ErrorCode>(ErrorCode::IoError);
    }
    return from_memory(bytes.data(), bytes.size(), options);
}

bool FontFace::valid() const noexcept {
    return backend_ ? backend_->valid() : ttf_.valid();
}

std::uint64_t FontFace::identity() const noexcept {
    return backend_ ? backend_->identity() : ttf_.identity();
}

double FontFace::units_per_em() const noexcept {
    return backend_ ? backend_->units_per_em() : ttf_.units_per_em();
}

std::uint16_t FontFace::glyph_count() const noexcept {
    return backend_ ? backend_->glyph_count() : ttf_.glyph_count();
}

std::uint16_t FontFace::glyph_index(char32_t codepoint) const noexcept {
    return backend_ ? backend_->glyph_index(codepoint) : ttf_.glyph_index(codepoint);
}

std::uint16_t FontFace::advance_units(std::uint16_t glyph) const noexcept {
    return backend_ ? backend_->advance_units(glyph) : ttf_.advance_units(glyph);
}

bool FontFace::has_glyph(char32_t codepoint) const noexcept {
    return valid() && glyph_index(codepoint) != 0;
}

double FontFace::advance_px(char32_t codepoint, double pixel_size) const noexcept {
    if (!valid()) {
        return 0.0;
    }
    return advance_units(glyph_index(codepoint)) * pixel_size / units_per_em();
}

parse::TtfMetrics FontFace::metrics_px(double pixel_size) const noexcept {
    return metrics(pixel_size);
}

parse::TtfMetrics FontFace::metrics(double pixel_size) const noexcept {
    return backend_ ? backend_->metrics(pixel_size)
                    : (ttf_.valid() ? ttf_.metrics(pixel_size) : parse::TtfMetrics{});
}

Result<parse::GlyphBitmap> FontFace::glyph(char32_t codepoint, double pixel_size) const noexcept {
    return backend_ ? backend_->glyph(codepoint, pixel_size)
                    : (ttf_.valid() ? ttf_.glyph(codepoint, pixel_size)
                                    : Result<parse::GlyphBitmap>(parse::GlyphBitmap{}));
}

Result<parse::GlyphOutline> FontFace::glyph_outline(char32_t codepoint,
                                                    double pixel_size) const noexcept {
    return backend_ ? backend_->glyph_outline(codepoint, pixel_size)
                    : (ttf_.valid() ? ttf_.glyph_outline(codepoint, pixel_size)
                                    : Result<parse::GlyphOutline>(parse::GlyphOutline{}));
}

std::string FontFace::format_name() const noexcept {
    return backend_ ? backend_->format_name() : std::string{};
}

const parse::TtfFont& FontFace::ttf() const noexcept {
    static const parse::TtfFont empty{};
    return ttf_.valid() ? ttf_ : empty;
}

const std::string& FontFace::name() const noexcept { return name_; }

void FontFace::set_name(std::string name) { name_ = std::move(name); }

}  // namespace termchart::font
