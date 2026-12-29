// font_loader.cpp —— 格式嗅探与 TtfBackend（P0 底座）
#include "src/font/parse/font_loader.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <utility>

#include "src/font/parse/bdf_font.hpp"
#include "src/font/parse/cff_font.hpp"
#include "src/font/parse/dfont_font.hpp"
#include "src/font/parse/fnt_font.hpp"
#include "src/font/parse/pcf_font.hpp"
#include "src/font/parse/pfr_font.hpp"
#include "src/font/parse/color_font.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/type1_font.hpp"
#include "src/font/parse/woff_font.hpp"
#include "src/font/parse/woff2_font.hpp"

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
    [[nodiscard]] Result<TtfGlyph> glyph_id(std::uint16_t gid, double pixel_size) const noexcept override {
        return font_.valid() ? font_.glyph_by_id(gid, pixel_size)
                             : Result<TtfGlyph>(TtfGlyph{});
    }
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t cp,
                                                     double pixel_size) const noexcept override {
        return font_.valid() ? font_.glyph_outline(cp, pixel_size)
                             : Result<GlyphOutline>(GlyphOutline{});
    }
    [[nodiscard]] Result<GlyphOutline> glyph_outline_id(std::uint16_t gid,
                                                        double pixel_size) const noexcept override {
        return font_.valid() ? font_.glyph_outline_by_id(gid, pixel_size)
                             : Result<GlyphOutline>(GlyphOutline{});
    }
    [[nodiscard]] std::string format_name() const noexcept override { return "ttf"; }

private:
    mutable TtfFont font_;
};

class AliasBackend final : public FontBackend {
public:
    AliasBackend(FontBackendPtr inner, std::string name) noexcept
        : inner_(std::move(inner)), name_(std::move(name)) {}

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
    [[nodiscard]] Result<TtfGlyph> glyph(char32_t cp, double px) const noexcept override {
        return inner_ ? inner_->glyph(cp, px) : Result<TtfGlyph>(TtfGlyph{});
    }
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t cp, double px) const noexcept override {
        return inner_ ? inner_->glyph_outline(cp, px) : Result<GlyphOutline>(GlyphOutline{});
    }
    [[nodiscard]] std::string format_name() const noexcept override { return name_; }

private:
    FontBackendPtr inner_;
    std::string name_;
};

FontBackendPtr wrap_color(const std::uint8_t* data, std::size_t size,
                          const LoadOptions& options, FontBackendPtr inner) noexcept {
    if (!inner || inner->format_name() == "colr") {
        return inner;
    }
    auto reader = SfntReader::open(data, size, options.face_index);
    if (!reader) {
        return inner;
    }
    const bool colored = reader->has(0x434F4C52u /* COLR */) &&
                         reader->has(0x4350414Cu /* CPAL */);
    const bool sbix = reader->has(0x73626978u /* sbix */);
    const bool cbdt = reader->has(0x43424C43u /* CBLC */) &&
                      reader->has(0x43424454u /* CBDT */);
    const bool ebdt = reader->has(0x45424C43u /* EBLC */) &&
                      reader->has(0x45424454u /* EBDT */);
    const bool svg = reader->has(0x53564720u /* SVG  */);
    if (!colored && !sbix && !cbdt && !ebdt && !svg) {
        return inner;
    }
    return std::make_shared<ColorBackend>(inner, *reader);
}

}  // namespace

Result<FontLoadResult> load_font(const std::uint8_t* data, std::size_t size,
                                 const LoadOptions& options) noexcept {
    if (data == nullptr || size == 0) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    // 不足一个 sfnt offset table：与既有 FontFace 契约一致，按坏字体而非未知格式处理。
    if (size < 12) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    if (size >= 9 && std::memcmp(data, "STARTFONT", 9) == 0) {
        auto backend = std::make_shared<BdfBackend>(std::vector<std::uint8_t>(data, data + size));
        if (!backend->valid()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        FontLoadResult out;
        out.backend = std::move(backend);
        return out;
    }
    const bool pcf_magic = size >= 8 &&
        ((data[0] == 0x01 && data[1] == 'f' && data[2] == 'c' && data[3] == 'p') ||
         (data[0] == 'p' && data[1] == 'c' && data[2] == 'f' && data[3] == 0x01));
    if (pcf_magic) {
        auto backend = std::make_shared<PcfBackend>(std::vector<std::uint8_t>(data, data + size));
        if (!backend->valid()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        FontLoadResult out;
        out.backend = std::move(backend);
        return out;
    }
    const bool fnt_magic = size >= 118 && data[0] == 0x00 &&
                           (data[1] == 0x02 || data[1] == 0x03);
    if (fnt_magic) {
        auto backend = std::make_shared<FntBackend>(std::vector<std::uint8_t>(data, data + size));
        if (!backend->valid()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        FontLoadResult out;
        out.backend = std::move(backend);
        return out;
    }
    if (size >= 0x40 && data[0] == 'M' && data[1] == 'Z') {
        auto backend = std::make_shared<FntBackend>(std::vector<std::uint8_t>(data, data + size));
        if (backend->valid()) {
            FontLoadResult out;
            out.backend = std::move(backend);
            return out;
        }
    }
    // PFR（Portable Font Resource，Bitstream PFR0）
    if (size >= 4 && data[0] == 'P' && data[1] == 'F' && data[2] == 'R' && data[3] == '0') {
        auto backend = std::make_shared<PfrBackend>(data, size);
        if (!backend->valid()) {
            return Unexpected<ErrorCode>(backend->last_error());
        }
        FontLoadResult out;
        out.backend = std::move(backend);
        return out;
    }
    // Mac dfont（资源叉容器）：取出第 face_index 个 'sfnt'/'CFF ' 资源字节流，
    // 委托下面已有的格式分支解析内嵌字体（dfont 自身不解析字体表）。
    if (looks_like_dfont(data, size)) {
        auto resource = extract_dfont_font(data, size, options.face_index);
        if (!resource) {
            return Unexpected<ErrorCode>(resource.error());
        }
        LoadOptions inner_options = options;
        inner_options.face_index = 0;
        auto inner = load_font(resource->data(), resource->size(), inner_options);
        if (!inner) {
            return inner;
        }
        FontLoadResult out;
        out.backend = std::make_shared<AliasBackend>(inner->backend, "dfont");
        out.ttf = inner->ttf;
        out.has_ttf = inner->has_ttf;
        return out;
    }
    const std::uint32_t magic = be32(data);
    const bool collection = magic == 0x74746366u /* ttcf */;
    const bool true_type = magic == 0x00010000u || magic == 0x74727565u /* true */;
    if (magic == 0x774F4646u /* wOFF */) {
        auto sfnt = unwoff(data, size);
        if (!sfnt) {
            return Unexpected<ErrorCode>(sfnt.error());
        }
        auto inner = load_font(sfnt->data(), sfnt->size(), options);
        if (!inner) {
            return inner;
        }
        FontLoadResult out;
        out.backend = std::make_shared<AliasBackend>(inner->backend, "woff");
        out.ttf = inner->ttf;
        out.has_ttf = inner->has_ttf;
        return out;
    }
    if (magic == 0x774F4632u /* wOF2 */) {
        auto sfnt = unwoff2(data, size);
        if (!sfnt) {
            return Unexpected<ErrorCode>(sfnt.error());
        }
        auto inner = load_font(sfnt->data(), sfnt->size(), options);
        if (!inner) {
            return inner;
        }
        FontLoadResult out;
        out.backend = std::make_shared<AliasBackend>(inner->backend, "woff2");
        out.ttf = inner->ttf;
        out.has_ttf = inner->has_ttf;
        return out;
    }
    if (magic == 0x4F54544Fu /* OTTO */) {
        auto reader = SfntReader::open(data, size, options.face_index);
        if (!reader) {
            return Unexpected<ErrorCode>(reader.error());
        }
        auto backend = std::make_shared<CffBackend>(std::move(*reader), options);
        if (!backend->valid()) {
            return Unexpected<ErrorCode>(backend->last_error());
        }
        FontLoadResult out;
        out.backend = wrap_color(data, size, options, std::move(backend));
        return out;
    }
    if (collection || true_type) {
        // TTC/OTC 必须按 face 内的真实轮廓表二次嗅探：NotoSansCJK-*.ttc 的 face
        // 只有 CFF 表，绝不能塞进 TtfFont 变成"加载成功但每字形 Unsupported"。
        auto reader = SfntReader::open(data, size, options.face_index);
        if (!reader) {
            return Unexpected<ErrorCode>(reader.error());
        }
        if (reader->has(0x43464632u /* CFF2 */) || reader->has(0x43464620u /* CFF  */)) {
            auto backend = std::make_shared<CffBackend>(std::move(*reader), options);
            if (!backend->valid()) {
                return Unexpected<ErrorCode>(backend->last_error());
            }
            FontLoadResult out;
            out.backend = wrap_color(data, size, options, std::move(backend));
            return out;
        }
        auto font = TtfFont::load(data, size, options);
        if (!font) {
            return Unexpected<ErrorCode>(font.error());
        }
        FontLoadResult out;
        out.backend = wrap_color(data, size, options, std::make_shared<TtfBackend>(font.value()));
        out.ttf = font.value();
        out.has_ttf = true;
        return out;
    }
    // Type 1 / CID-keyed Type 1（PFA/PFB）与 Type 42（内嵌 sfnt 的 PostScript 包）。
    {
        bool ps_font = data[0] == 0x80;  // PFB 分段容器
        if (!ps_font) {
            std::size_t i = 0;
            while (i < size && (data[i] == ' ' || data[i] == '\t' || data[i] == '\r' ||
                                data[i] == '\n')) {
                ++i;
            }
            if (i + 2 <= size && data[i] == '%' && data[i + 1] == '!') {
                const std::size_t lim = std::min(size, i + 8192);
                auto has_kw = [&](const char* kw) {
                    const std::size_t kl = std::strlen(kw);
                    if (kl == 0 || lim - i < kl) return false;
                    for (std::size_t p = i; p + kl <= lim; ++p) {
                        if (std::memcmp(data + p, kw, kl) == 0) return true;
                    }
                    return false;
                };
                ps_font = has_kw("FontType") || has_kw("eexec") || has_kw("CharStrings") ||
                          has_kw("CIDFontType");
            }
        }
        if (ps_font) {
            auto sfnt = extract_type42_sfnts(data, size);
            if (sfnt) {
                auto inner = load_font(sfnt->data(), sfnt->size(), options);
                if (!inner) {
                    return inner;
                }
                FontLoadResult out;
                out.backend = std::make_shared<AliasBackend>(inner->backend, "type42");
                out.ttf = inner->ttf;
                out.has_ttf = inner->has_ttf;
                return out;
            }
            // 分派语义：extract_type42_sfnts 只在「不像 Type 42」时返回 Unsupported
            // （无 /sfnts 或因二进制段提前结束），此时继续尝试 Type 1；其余错误
            // （ParseError/OutOfRange）表示「像 Type 42 但内容非法」，直接终止。
            if (sfnt.error() != ErrorCode::Unsupported) {
                return Unexpected<ErrorCode>(sfnt.error());
            }
            auto backend = std::make_shared<Type1Backend>(data, size);
            if (!backend->valid()) {
                return Unexpected<ErrorCode>(backend->last_error());
            }
            FontLoadResult out;
            out.backend = std::move(backend);
            return out;
        }
    }
    // gzip 包装的点阵字体（PCF.GZ / BDF.GZ）
    if (size >= 2 && data[0] == 0x1Fu && data[1] == 0x8Bu) {
        auto backend = std::make_shared<PcfBackend>(std::vector<std::uint8_t>(data, data + size));
        if (backend->valid()) {
            FontLoadResult out;
            out.backend = std::move(backend);
            return out;
        }
        auto bdf = std::make_shared<BdfBackend>(std::vector<std::uint8_t>(data, data + size));
        if (bdf->valid()) {
            FontLoadResult out;
            out.backend = std::move(bdf);
            return out;
        }
    }
    return Unexpected<ErrorCode>(ErrorCode::Unsupported);
}

}  // namespace termchart::font::parse::detail
