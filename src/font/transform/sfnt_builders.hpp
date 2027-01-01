// sfnt_builders.hpp —— L06 字体写侧内部共享构建件（P6 从 font_convert 抽出）
//
// glyf/CFF/伴生表的唯一编码实现：`font_convert` 与 P6（`instance` / `font_merge` /
// `ttx`）共用同一份表编码，禁止各写一份。私有头，不进公开 include / single_include。
// 曲线换算、glyf 点流编码、CFF CharString 编码、基础表（head/hhea/hmtx/maxp/post/
// name/OS/2/cmap）构建全部集中在这里。
#ifndef TERMCHART_FONT_TRANSFORM_SFNT_BUILDERS_HPP
#define TERMCHART_FONT_TRANSFORM_SFNT_BUILDERS_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "termchart/font/parse/glyph_curve.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::transform::detail {

namespace parse = termchart::font::parse;

constexpr std::uint32_t kFlavorTrueType = 0x00010000u;
constexpr std::uint32_t kFlavorOtto = 0x4F54544Fu;

// ---------------------------------------------------------------------------
// 大端字节流写出 / 数值工具
// ---------------------------------------------------------------------------

inline void put16(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>(v & 0xFFu));
}

inline void put32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>(v & 0xFFu));
}

inline void put64(std::vector<std::uint8_t>& out, std::uint64_t v) {
    put32(out, static_cast<std::uint32_t>(v >> 32));
    put32(out, static_cast<std::uint32_t>(v & 0xFFFFFFFFu));
}

inline void patch16(std::vector<std::uint8_t>& out, std::size_t pos, std::uint32_t v) {
    if (pos + 1 >= out.size()) {
        return;
    }
    out[pos] = static_cast<std::uint8_t>((v >> 8) & 0xFFu);
    out[pos + 1] = static_cast<std::uint8_t>(v & 0xFFu);
}

inline long round_to_long(double v) {
    return static_cast<long>(std::llround(v));
}

/// 读大端 UInt32（调用方保证 p 指向至少 4 字节合法内存）。
[[nodiscard]] inline std::uint32_t read_be32(const std::uint8_t* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

/// 读大端 UInt16（调用方保证 p 指向至少 2 字节合法内存）。
[[nodiscard]] inline std::uint16_t read_be16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

// ---------------------------------------------------------------------------
// 曲线换算：三次 → 二次（递归细分），二次 → 三次（精确）
// ---------------------------------------------------------------------------

struct QuadSeg {
    double cx = 0.0;
    double cy = 0.0;
    double ex = 0.0;
    double ey = 0.0;
};

void cubic_to_quads(double x0, double y0, double x1, double y1, double x2, double y2,
                    double x3, double y3, double tol, int depth, std::vector<QuadSeg>& out);

// TTF 输出点（已取整）；on=false 表示二次控制点。
struct GPoint {
    long x = 0;
    long y = 0;
    bool on = true;
};

struct GContour {
    std::vector<GPoint> pts;
};

struct DPoint {
    double x = 0.0;
    double y = 0.0;
    bool on = true;
};

bool finalize_contour(const std::vector<DPoint>& in, GContour& out);

bool curve_contour_to_glyf(const parse::CurveContour& contour, double tol, GContour& out,
                           bool& had_cubic);

/// 将 GlyphCurve 转为一组 glyf 轮廓；approx 为真表示该字形含三次→二次近似。
std::vector<GContour> glyph_curve_to_glyf(const parse::GlyphCurve& curve, double tol,
                                          bool& approx);

std::vector<std::uint8_t> encode_simple_glyph(
    const std::vector<GContour>& contours,
    const std::vector<std::uint8_t>& instructions = {});

// ---------------------------------------------------------------------------
// CFF 表写出（Type2 CharString，三次贝塞尔）
// ---------------------------------------------------------------------------

void cff_put_int(std::vector<std::uint8_t>& out, long v);

/// 将一条保留曲线编码为 Type2 CharString（不写宽度；宽度由 hmtx 提供）。
std::vector<std::uint8_t> encode_cff_charstring(const parse::GlyphCurve& curve);

/// CFF INDEX：count=0 只有两个零字节；否则 count + offSize + (count+1) 偏移 + 数据。
std::vector<std::uint8_t> build_cff_index(const std::vector<std::vector<std::uint8_t>>& items);

/// 由保留曲线集合构建完整 `CFF ` 表（Name/Top/Strings/Charset/CharStrings）。
std::vector<std::uint8_t> build_cff_table(const std::vector<parse::GlyphCurve>& curves);

// ---------------------------------------------------------------------------
// sfnt 基础表构建
// ---------------------------------------------------------------------------

struct GlyphBox {
    long xmin = 0;
    long ymin = 0;
    long xmax = 0;
    long ymax = 0;
    bool valid = false;
};

[[nodiscard]] GlyphBox contours_box(const std::vector<GContour>& contours);

void merge_box(GlyphBox& into, const GlyphBox& b);

std::vector<std::uint8_t> build_head(std::uint16_t upem, const GlyphBox& box,
                                     std::int16_t loc_format);

/// 用源 head 的前 54 字节重建（换 bbox / indexToLocFormat / 清校验和调整字段）；
/// 源缺失或过短时退回 build_head。
std::vector<std::uint8_t> make_head(const SfntTable* src_head, std::uint16_t upem,
                                    const GlyphBox& box, std::int16_t loc_format);

std::vector<std::uint8_t> build_hhea(double ascent, double descent, double line_gap,
                                     std::uint16_t adv_max, long min_lsb, long min_rsb,
                                     long x_max_extent, std::uint16_t num_hmetrics);

std::vector<std::uint8_t> build_hmtx(const std::vector<std::uint16_t>& advances,
                                     const std::vector<long>& lsbs);

std::vector<std::uint8_t> build_maxp_tt(std::uint16_t num_glyphs, std::uint16_t max_points,
                                        std::uint16_t max_contours);

std::vector<std::uint8_t> build_maxp_cff(std::uint16_t num_glyphs);

std::vector<std::uint8_t> build_post_v3();

/// 把 UTF-8 / Latin-1 字符串按字节展开成"UTF-16BE 形态"（每字符前补 0x00；
/// 仅用于测试与最小 name 表，真正 UTF-8→UTF-16BE 转换见 to_utf16be_strict）。
std::vector<std::uint8_t> to_utf16be(const std::string& s);

/// 真正的 UTF-8 → UTF-16BE 转换（name 表/TTX 用）；非法 UTF-8 序列置 ok=false
/// 并在遇到处停止（调用方负责报 InvalidArgument）。
[[nodiscard]] std::vector<std::uint8_t> to_utf16be_strict(std::string_view utf8, bool& ok);

/// UTF-16BE → UTF-8 转换；非法序列（ odd 长度、代理区不成对）置 ok=false。
[[nodiscard]] std::string from_utf16be(const std::uint8_t* data, std::size_t len, bool& ok);

/// 构建最小 name 表（format 0，Windows 平台 4 条记录：family/subfamily/full/PostScript）。
std::vector<std::uint8_t> build_name_table(const std::string& family);

std::vector<std::uint8_t> build_os2_table(std::uint16_t x_avg, double ascender,
                                          double descender, std::uint32_t first_cp,
                                          std::uint32_t last_cp);

/// cmap 全表：单子表，映射含 BMP 之外码点时产 format 12（platform 3,10），
/// 否则 format 4（platform 3,1）。条目按码点排序去重由本函数负责。
std::vector<std::uint8_t> build_cmap_table(
    const std::vector<std::pair<char32_t, std::uint16_t>>& raw_pairs);

/// cmap 子表编码：format 4（BMP 段 + 0xFFFF 哨兵段）。pairs 须已按码点升序、全 BMP。
std::vector<std::uint8_t> encode_cmap_format4(
    const std::vector<std::pair<std::uint32_t, std::uint16_t>>& pairs);

/// cmap 子表编码：format 12（连续段折叠）。pairs 须已按码点升序。
std::vector<std::uint8_t> encode_cmap_format12(
    const std::vector<std::pair<std::uint32_t, std::uint16_t>>& pairs);

// ---------------------------------------------------------------------------
// glyf/loca 打包（TrueType 输出）
// ---------------------------------------------------------------------------

struct BuiltGlyf {
    std::vector<std::uint8_t> glyf;
    std::vector<std::uint8_t> loca;
    std::vector<GlyphBox> boxes;
    std::uint16_t max_points = 0;
    std::uint16_t max_contours = 0;
    GlyphBox global;
};

/// 由逐字形轮廓集合打包 glyf/loca（长 loca）；单字形点数超 0xFFFF 时返回空 BuiltGlyf。
[[nodiscard]] BuiltGlyf build_glyf_tables(const std::vector<std::vector<GContour>>& glyphs);

// ---------------------------------------------------------------------------
// 源表查询与保留策略
// ---------------------------------------------------------------------------

[[nodiscard]] const SfntTable* find_src_table(const std::vector<SfntTable>& tables,
                                              std::uint32_t tag);

/// hinting 与可变字体辅助表判定（重建/实例化/合并路径统一丢弃名单）。
[[nodiscard]] bool is_hinting_or_var_table(std::uint32_t tag);

/// 补全转换输出缺失的必需表（hhea / hmtx / cmap / name / post）。
void append_missing_companion_tables(std::vector<SfntTable>& out,
                                     const std::vector<SfntTable>& src,
                                     const parse::detail::SfntReader& reader,
                                     const std::string& family);

}  // namespace termchart::font::transform::detail

#endif  // TERMCHART_FONT_TRANSFORM_SFNT_BUILDERS_HPP
