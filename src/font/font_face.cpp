// font_face.cpp —— 字体门面实现（薄包装，解析全部落在 font/parse/ttf_font）
#include "termchart/font/font_face.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>
#include <vector>

namespace termchart::font {

Result<FontFace> FontFace::from_memory(const std::uint8_t* data, std::size_t size) noexcept {
    if (data == nullptr || size == 0) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    auto face = parse::TtfFont::load(data, size);
    if (!face) {
        return Unexpected<ErrorCode>(face.error());
    }
    FontFace out;
    out.ttf_ = std::move(face.value());
    return out;
}

Result<FontFace> FontFace::load_file(std::string_view path) {
    if (path.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    // char8_t 路径：Windows 上无 BOM 的窄字符路径按本地码页解码，含中文时
    // 直接 ifstream(std::string) 会打不开，必须走 filesystem::path。
    const std::u8string u8(path.begin(), path.end());
    const std::filesystem::path p(u8);

    std::error_code ec;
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
    return from_memory(bytes.data(), bytes.size());
}

bool FontFace::valid() const noexcept { return ttf_.valid(); }

std::uint64_t FontFace::identity() const noexcept { return ttf_.identity(); }

double FontFace::units_per_em() const noexcept { return ttf_.units_per_em(); }

std::uint16_t FontFace::glyph_count() const noexcept { return ttf_.glyph_count(); }

std::uint16_t FontFace::glyph_index(char32_t codepoint) const noexcept {
    return ttf_.glyph_index(codepoint);
}

std::uint16_t FontFace::advance_units(std::uint16_t glyph) const noexcept {
    return ttf_.advance_units(glyph);
}

bool FontFace::has_glyph(char32_t codepoint) const noexcept {
    return ttf_.valid() && glyph_index(codepoint) != 0;
}

double FontFace::advance_px(char32_t codepoint, double pixel_size) const noexcept {
    return ttf_.valid() ? ttf_.advance(codepoint, pixel_size) : 0.0;
}

parse::TtfMetrics FontFace::metrics_px(double pixel_size) const noexcept {
    if (!ttf_.valid()) {
        return parse::TtfMetrics{};
    }
    return ttf_.metrics(pixel_size);
}

const parse::TtfFont& FontFace::ttf() const noexcept { return ttf_; }

const std::string& FontFace::name() const noexcept { return name_; }

void FontFace::set_name(std::string name) { name_ = std::move(name); }

}  // namespace termchart::font
