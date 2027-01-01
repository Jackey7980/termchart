// cff_font.hpp —— OTF-CFF / CFF2 字体后端（font/parse 内部）
//
// 解析 'CFF ' 表的 INDEX/DICT/Type2 CharString，产出字体单位折线轮廓，
// 交给共享定点光栅器输出 TtfGlyph；不动上层门面。
#ifndef TERMCHART_FONT_PARSE_CFF_FONT_HPP
#define TERMCHART_FONT_PARSE_CFF_FONT_HPP

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "termchart/core/point.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "termchart/font/parse/glyph_curve.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/variation_font.hpp"

namespace termchart::font::parse::detail {

/// CFF/CFF2 后端：由 SfntReader 提供 cmap/hmtx，自身提供轮廓。
class CffBackend final : public FontBackend {
public:
    /// 从已解析的 sfnt face 构造；失败原因通过 CffBackend::last_error() 检查。
    explicit CffBackend(SfntReader reader, const LoadOptions& options = {}) noexcept;

    [[nodiscard]] bool valid() const noexcept override { return valid_; }
    [[nodiscard]] ErrorCode last_error() const noexcept { return error_; }
    [[nodiscard]] std::uint64_t identity() const noexcept override { return identity_; }
    [[nodiscard]] double units_per_em() const noexcept override { return reader_.units_per_em(); }
    [[nodiscard]] std::uint16_t glyph_count() const noexcept override { return reader_.glyph_count(); }
    [[nodiscard]] std::uint16_t glyph_index(char32_t cp) const noexcept override {
        return reader_.glyph_index(cp);
    }
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t glyph) const noexcept override {
        return reader_.advance_units(glyph);
    }
    [[nodiscard]] TtfMetrics metrics(double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph(char32_t cp, double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph_id(std::uint16_t gid, double pixel_size) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t cp,
                                                     double pixel_size) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline_id(std::uint16_t gid,
                                                        double pixel_size) const noexcept override;
    [[nodiscard]] std::string format_name() const noexcept override {
        if (cff2_) return "cff2";
        return cid_keyed_ ? "cff-cid" : "cff";
    }
    /// 取保留三次贝塞尔的曲线轮廓（字体单位、y 向上），供字体转换使用。
    [[nodiscard]] Result<GlyphCurve> outline_curve(std::uint16_t gid) const noexcept;

private:
    [[nodiscard]] Result<std::vector<std::vector<Point>>> contours(std::uint16_t glyph) const noexcept;

    SfntReader reader_;
    bool valid_ = false;
    bool cid_keyed_ = false;
    bool cff2_ = false;
    ErrorCode error_ = ErrorCode::Ok;
    std::uint64_t identity_ = 0;
    std::vector<std::vector<std::uint8_t>> charstrings_{};
    std::vector<std::vector<std::vector<std::uint8_t>>> local_subrs_{};
    std::vector<std::vector<std::uint8_t>> global_subrs_{};
    std::vector<std::uint8_t> fd_select_{};
    std::vector<std::uint32_t> fd_vsindex_{};
    ItemVariationStore var_store_{};
    std::vector<double> coords_{};
    std::uint32_t vsindex_ = 0;
    mutable std::unordered_map<std::uint16_t, std::vector<std::vector<Point>>> outline_cache_{};
    mutable std::unordered_map<std::uint64_t, TtfGlyph> bitmap_cache_{};
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_CFF_FONT_HPP
