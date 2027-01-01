// pfr_font.hpp —— PFR（Portable Font Resource，PFR0）字体后端（P4 收尾）
//
// PFR 是 Bitstream 的便携字体格式：文件头之后依次是 logical font 目录、
// physical font 记录与字符表、glyph 程序（GPS）区。本后端按规范解析：
//   * 文件头（签名 PFR0、CR/LF、版本 ≤ 4、各 section 边界）
//   * logical font 记录（选取第一个 logical font）
//   * physical font（outline/metrics 分辨率、bbox、flags、aux 名称与度量、
//     字符表、strike 表登记）
//   * GPS 字形程序（simple 轮廓：控制点 xorus 压缩 + 指令解码；
//     compound 变换组合；递归深度与点数上限）
//
// 复用边界：
//   * 轮廓→coverage 位图走 font/parse 共享的 glyph_rasterizer；
//   * 与 Type1/ttf/UFO 后端同一坐标约定（y 向下、字体单位）。
//
// 错误语义：
//   * 文件不是合法 PFR0 / 版本不支持 / 区段越界 → ParseError / Unsupported
//   * 字符码非法 / 字形编号越界 → OutOfRange
#ifndef TERMCHART_FONT_PARSE_PFR_FONT_HPP
#define TERMCHART_FONT_PARSE_PFR_FONT_HPP

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/core/point.hpp"
#include "termchart/font/parse/font_backend.hpp"

namespace termchart::font::parse::detail {

class PfrBackend final : public FontBackend {
public:
    /// 解析字节流中的 PFR0 字体；失败不抛异常，错误记录在 last_error()、valid()=false。
    explicit PfrBackend(const std::uint8_t* data, std::size_t size) noexcept;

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
    [[nodiscard]] std::string format_name() const noexcept override { return "pfr"; }

    /// 构造失败时的错误码（Ok 表示成功）。
    [[nodiscard]] ErrorCode last_error() const noexcept { return error_; }

private:
    struct GlyphData {
        std::vector<std::vector<Point>> contours{};  // y 向下、字体单位
        std::uint16_t advance = 0;
    };

    void build(const std::uint8_t* data, std::size_t size) noexcept;

    std::vector<GlyphData> glyphs_;
    std::unordered_map<char32_t, std::uint16_t> cmap_;
    double upem_ = 1000.0;
    double ascender_ = 800.0;
    double descender_ = -200.0;
    double leading_ = 0.0;
    std::string family_;
    bool valid_ = false;
    ErrorCode error_ = ErrorCode::Ok;
    std::uint64_t identity_ = 0;
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_PFR_FONT_HPP
