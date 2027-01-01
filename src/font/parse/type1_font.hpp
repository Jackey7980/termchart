// type1_font.hpp —— Type 1 / CID-keyed Type 1 / Type 42 字体后端（font/parse 内部）
//
// 支持范围（明确列出）：
//   * PFA 文本（eexec 十六进制或未加密内联 CharStrings）与 PFB 0x80 分段容器；
//   * eexec（seed 55665）与 CharString（seed 4330, lenIV）解密；
//   * Type 1 CharString 解释器（与 Type 2 操作码不同，独立实现，不套 CFF）；
//     子程序递归深度、操作数栈、指令步数有界；
//   * CID-keyed Type 1：FDArray 子字体、FDSelect 范围校验（越界/重叠 → ParseError）；
//   * Type 42：从 PostScript 程序的 /sfnts 数组（十六进制/字面字符串含转义）
//     重建内嵌 sfnt，交由 font_loader 递归走 TrueType 后端（共享 16.16 光栅器）。
// 不支持：callothersubr（flex 等）→ Unsupported（不静默丢轮廓）。
#ifndef TERMCHART_FONT_PARSE_TYPE1_FONT_HPP
#define TERMCHART_FONT_PARSE_TYPE1_FONT_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "termchart/core/point.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "termchart/font/parse/font_backend.hpp"

namespace termchart::font::parse::detail {

/// 从 Type 42 PostScript 程序（typ1 表或独立文件）提取内嵌 sfnt 字节。
/// 支持 /sfnts 数组里的十六进制串与字面串（含 \\ 转义与八进制）。
///
/// 错误码契约（font_loader 依赖）：
///   * Unsupported —— 「这不是 Type 42」的哨兵：未发现 /sfnts，或尚未见到 /sfnts
///     就被二进制字节打断（典型是 Type 1 PFB/PFA）。调用方据此继续尝试 Type 1 后端；
///   * ParseError / OutOfRange —— 「看起来是 Type 42 但内容坏了」（非法十六进制、
///     未闭合字符串、/sfnts 值类型错误、sfnt 魔数不对、超限）。调用方终止并返回该错误。
[[nodiscard]] Result<std::vector<std::uint8_t>> extract_type42_sfnts(const std::uint8_t* data,
                                                                     std::size_t size) noexcept;

/// Type 1 字体后端（PFA/PFB；含 CID-keyed 子集）。
class Type1Backend final : public FontBackend {
public:
    /// 从 PFA/PFB 字节构造；失败原因通过 last_error() 检查。
    explicit Type1Backend(const std::uint8_t* data, std::size_t size) noexcept;

    [[nodiscard]] bool valid() const noexcept override { return valid_; }
    [[nodiscard]] ErrorCode last_error() const noexcept { return error_; }
    [[nodiscard]] std::uint64_t identity() const noexcept override { return identity_; }
    [[nodiscard]] double units_per_em() const noexcept override { return upem_; }
    [[nodiscard]] std::uint16_t glyph_count() const noexcept override {
        return static_cast<std::uint16_t>(glyphs_.size());
    }
    [[nodiscard]] std::uint16_t glyph_index(char32_t cp) const noexcept override;
    [[nodiscard]] std::uint16_t advance_units(std::uint16_t glyph) const noexcept override;
    [[nodiscard]] TtfMetrics metrics(double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph(char32_t cp, double pixel_size) const noexcept override;
    [[nodiscard]] Result<TtfGlyph> glyph_id(std::uint16_t gid, double pixel_size) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline(char32_t cp,
                                                     double pixel_size) const noexcept override;
    [[nodiscard]] Result<GlyphOutline> glyph_outline_id(std::uint16_t gid,
                                                        double pixel_size) const noexcept override;
    [[nodiscard]] std::string family_name() const noexcept override { return family_; }
    [[nodiscard]] std::string format_name() const noexcept override {
        return cid_keyed_ ? "type1-cid" : "type1";
    }

private:
    struct GlyphEntry {
        std::string name{};
        std::vector<std::uint8_t> raw{};  // RD 读出的原始字节（未解密）
        std::uint16_t subfont = 0;
        std::uint32_t cid = 0;
    };
    struct SubfontData {
        int len_iv = 4;
        std::vector<std::vector<std::uint8_t>> subrs{};
        // FontMatrix * 1000（默认 [0.001 0 0 0.001] → 1 0 0 1）。
        double a = 1.0;
        double b = 0.0;
        double c = 0.0;
        double d = 1.0;
    };
    struct FdRange {
        std::uint16_t start = 0;
        std::uint16_t end = 0;
        std::uint16_t fd = 0;
    };
    struct OutlineData {
        bool done = false;
        ErrorCode error = ErrorCode::Ok;
        std::uint16_t advance = 0;
        std::vector<std::vector<Point>> contours{};
    };
    struct ExecState {
        std::vector<double> stack{};
        double x = 0.0;
        double y = 0.0;
        double sbx = 0.0;
        bool width_set = false;
        bool has_contour = false;
        std::uint16_t subfont = 0;
        double tx = 0.0;
        double ty = 0.0;
    };

    [[nodiscard]] static std::vector<std::uint8_t> decrypt_charstring(
        const std::vector<std::uint8_t>& raw, int len_iv) noexcept;
    [[nodiscard]] const OutlineData& outline(std::uint16_t gid) const noexcept;
    [[nodiscard]] ErrorCode run_glyph_raw(std::uint16_t gid, double tx, double ty,
                                          std::vector<std::vector<Point>>& out,
                                          std::uint16_t* advance_out, int depth,
                                          std::size_t& steps) const noexcept;
    [[nodiscard]] ErrorCode execute(const std::vector<std::uint8_t>& code, ExecState& st,
                                    std::vector<std::vector<Point>>& out,
                                    std::uint16_t* advance_out, std::size_t& steps,
                                    int depth) const noexcept;
    void push_point(std::vector<std::vector<Point>>& out, ExecState& st, double rx,
                    double ry) const noexcept;
    [[nodiscard]] ErrorCode add_cubic(std::vector<std::vector<Point>>& out, ExecState& st,
                                      double dx1, double dy1, double dx2, double dy2,
                                      double dx3, double dy3) const noexcept;

    bool valid_ = false;
    ErrorCode error_ = ErrorCode::Ok;
    std::uint64_t identity_ = 0;
    bool cid_keyed_ = false;
    double upem_ = 1000.0;
    double ascent_upm_ = 800.0;
    double descent_upm_ = -200.0;
    std::string family_{};
    std::vector<GlyphEntry> glyphs_{};
    std::vector<SubfontData> subfonts_{};
    std::vector<FdRange> fd_ranges_{};
    std::uint16_t default_fd_ = 0;
    std::unordered_map<std::uint32_t, std::uint16_t> cmap_{};
    std::unordered_map<std::string, std::uint16_t> names_{};
    mutable std::unordered_map<std::uint16_t, OutlineData> outline_cache_{};
    mutable std::unordered_map<std::uint64_t, TtfGlyph> bitmap_cache_{};
};

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_TYPE1_FONT_HPP
