// font_convert.cpp —— L06 字体写侧：跨格式转换（P5）
#include "termchart/font/transform/font_convert.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "src/font/parse/cff_font.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/ufo_font.hpp"
#include "src/font/parse/woff2_font.hpp"
#include "src/font/parse/woff_font.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/ufo_writer.hpp"

namespace termchart::font::transform {
namespace {

namespace parse = termchart::font::parse;
namespace pd = termchart::font::parse::detail;

using parse::CurveContour;
using parse::CurveSegment;
using parse::CurveSegmentKind;
using parse::GlyphCurve;

constexpr std::uint32_t kFlavorTrueType = 0x00010000u;
constexpr std::uint32_t kFlavorOtto = 0x4F54544Fu;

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

// ---------------------------------------------------------------------------
// 曲线换算：三次 → 二次（递归细分），二次 → 三次（精确）
// ---------------------------------------------------------------------------

struct QuadSeg {
    double cx = 0.0;
    double cy = 0.0;
    double ex = 0.0;
    double ey = 0.0;
};

double quad_error(double x0, double y0, double x1, double y1, double x2, double y2,
                  double x3, double y3, double cx, double cy) {
    const double d1 = std::hypot(x1 - cx, y1 - cy);
    const double d2 = std::hypot(x2 - cx, y2 - cy);
    const double err = 0.75 * std::max(d1, d2);
    (void)x0;
    (void)y0;
    (void)x3;
    (void)y3;
    return err;
}

void cubic_to_quads(double x0, double y0, double x1, double y1, double x2, double y2,
                    double x3, double y3, double tol, int depth, std::vector<QuadSeg>& out) {
    const double cx = (3.0 * (x1 + x2) - x0 - x3) * 0.25;
    const double cy = (3.0 * (y1 + y2) - y0 - y3) * 0.25;
    const double err = quad_error(x0, y0, x1, y1, x2, y2, x3, y3, cx, cy);
    if (err <= tol || depth >= 12) {
        QuadSeg q{};
        q.cx = cx;
        q.cy = cy;
        q.ex = x3;
        q.ey = y3;
        out.push_back(q);
        return;
    }
    const double x01 = (x0 + x1) * 0.5, y01 = (y0 + y1) * 0.5;
    const double x12 = (x1 + x2) * 0.5, y12 = (y1 + y2) * 0.5;
    const double x23 = (x2 + x3) * 0.5, y23 = (y2 + y3) * 0.5;
    const double x012 = (x01 + x12) * 0.5, y012 = (y01 + y12) * 0.5;
    const double x123 = (x12 + x23) * 0.5, y123 = (y12 + y23) * 0.5;
    const double mx = (x012 + x123) * 0.5, my = (y012 + y123) * 0.5;
    cubic_to_quads(x0, y0, x01, y01, x012, y012, mx, my, tol, depth + 1, out);
    cubic_to_quads(mx, my, x123, y123, x23, y23, x3, y3, tol, depth + 1, out);
}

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

bool finalize_contour(const std::vector<DPoint>& in, GContour& out) {
    std::vector<GPoint> raw;
    raw.reserve(in.size());
    for (const DPoint& p : in) {
        GPoint g{};
        g.x = round_to_long(p.x);
        g.y = round_to_long(p.y);
        g.on = p.on;
        raw.push_back(g);
    }
    std::vector<GPoint> pts;
    pts.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        const GPoint& cur = raw[i];
        // 控制点与下一 on 点重合：退化为直线，丢弃控制点。
        if (!cur.on && i + 1 < raw.size() && raw[i + 1].x == cur.x && raw[i + 1].y == cur.y) {
            continue;
        }
        if (!pts.empty() && pts.back().on == cur.on && pts.back().x == cur.x &&
            pts.back().y == cur.y) {
            continue;
        }
        pts.push_back(cur);
    }
    while (pts.size() >= 2 && pts.back().on && pts.front().on && pts.back().x == pts.front().x &&
           pts.back().y == pts.front().y) {
        pts.pop_back();
    }
    if (pts.size() < 2) {
        return false;
    }
    out.pts = std::move(pts);
    return true;
}

bool curve_contour_to_glyf(const CurveContour& contour, double tol, GContour& out,
                           bool& had_cubic) {
    std::vector<DPoint> pts;
    double cx = 0.0, cy = 0.0;
    bool started = false;
    for (const CurveSegment& seg : contour.segments) {
        switch (seg.kind) {
            case CurveSegmentKind::Move:
                cx = seg.x;
                cy = seg.y;
                pts.push_back({cx, cy, true});
                started = true;
                break;
            case CurveSegmentKind::Line:
                if (!started) {
                    started = true;
                    pts.push_back({seg.x, seg.y, true});
                } else {
                    pts.push_back({seg.x, seg.y, true});
                }
                cx = seg.x;
                cy = seg.y;
                break;
            case CurveSegmentKind::Quadratic:
                if (!started) {
                    started = true;
                }
                pts.push_back({seg.x1, seg.y1, false});
                pts.push_back({seg.x, seg.y, true});
                cx = seg.x;
                cy = seg.y;
                break;
            case CurveSegmentKind::Cubic: {
                if (!started) {
                    started = true;
                }
                std::vector<QuadSeg> quads;
                cubic_to_quads(cx, cy, seg.x1, seg.y1, seg.x2, seg.y2, seg.x, seg.y, tol, 0, quads);
                had_cubic = true;
                for (const QuadSeg& q : quads) {
                    pts.push_back({q.cx, q.cy, false});
                    pts.push_back({q.ex, q.ey, true});
                }
                cx = seg.x;
                cy = seg.y;
                break;
            }
            case CurveSegmentKind::Close:
                break;
        }
    }
    return finalize_contour(pts, out);
}

// 将 GlyphCurve 转为一组 glyf 轮廓；approx 为真表示该字形含三次→二次近似。
std::vector<GContour> glyph_curve_to_glyf(const GlyphCurve& curve, double tol, bool& approx) {
    std::vector<GContour> out;
    out.reserve(curve.contours.size());
    for (const CurveContour& c : curve.contours) {
        GContour gc;
        bool had_cubic = false;
        if (curve_contour_to_glyf(c, tol, gc, had_cubic)) {
            approx = approx || had_cubic;
            out.push_back(std::move(gc));
        }
    }
    return out;
}

std::vector<std::uint8_t> encode_simple_glyph(const std::vector<GContour>& contours) {
    std::vector<std::uint8_t> out;
    if (contours.empty()) {
        return out;
    }
    long xmin = 0, ymin = 0, xmax = 0, ymax = 0;
    bool first_point = true;
    std::size_t total = 0;
    for (const GContour& c : contours) {
        for (const GPoint& p : c.pts) {
            if (first_point) {
                xmin = xmax = p.x;
                ymin = ymax = p.y;
                first_point = false;
            } else {
                xmin = std::min(xmin, p.x);
                xmax = std::max(xmax, p.x);
                ymin = std::min(ymin, p.y);
                ymax = std::max(ymax, p.y);
            }
        }
        total += c.pts.size();
    }
    const auto clamp16 = [](long v) -> std::int16_t {
        if (v < -32768) return static_cast<std::int16_t>(-32768);
        if (v > 32767) return static_cast<std::int16_t>(32767);
        return static_cast<std::int16_t>(v);
    };
    put16(out, static_cast<std::uint32_t>(contours.size() & 0xFFFFu));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(xmin))));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(ymin))));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(xmax))));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(ymax))));
    std::size_t acc = 0;
    for (const GContour& c : contours) {
        acc += c.pts.size();
        put16(out, static_cast<std::uint32_t>((acc - 1) & 0xFFFFu));
    }
    put16(out, 0);  // instructionLength
    for (const GContour& c : contours) {
        for (const GPoint& p : c.pts) {
            out.push_back(p.on ? 0x01u : 0x00u);
        }
    }
    long prev = 0;
    for (const GContour& c : contours) {
        for (const GPoint& p : c.pts) {
            put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(p.x - prev))));
            prev = p.x;
        }
    }
    prev = 0;
    for (const GContour& c : contours) {
        for (const GPoint& p : c.pts) {
            put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(p.y - prev))));
            prev = p.y;
        }
    }
    (void)total;
    return out;
}

// ---------------------------------------------------------------------------
// CFF 表写出（Type2 CharString，三次贝塞尔）
// ---------------------------------------------------------------------------

void cff_put_int(std::vector<std::uint8_t>& out, long v) {
    if (v >= -107 && v <= 107) {
        out.push_back(static_cast<std::uint8_t>(v + 139));
    } else if (v >= 108 && v <= 1131) {
        const long t = v - 108;
        out.push_back(static_cast<std::uint8_t>((t >> 8) + 247));
        out.push_back(static_cast<std::uint8_t>(t & 0xFF));
    } else if (v >= -1131 && v <= -108) {
        const long t = -v - 108;
        out.push_back(static_cast<std::uint8_t>((t >> 8) + 251));
        out.push_back(static_cast<std::uint8_t>(t & 0xFF));
    } else if (v >= -32768 && v <= 32767) {
        out.push_back(28);
        put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(v)));
    } else {
        out.push_back(29);
        put32(out, static_cast<std::uint32_t>(v));
    }
}

// 将一条保留曲线编码为 Type2 CharString（不写宽度；宽度由 hmtx 提供）。
std::vector<std::uint8_t> encode_cff_charstring(const GlyphCurve& curve) {
    std::vector<std::uint8_t> out;
    long cx = 0;
    long cy = 0;
    const auto emit_curve = [&](long c1x, long c1y, long c2x, long c2y, long ex, long ey) {
        cff_put_int(out, c1x - cx);
        cff_put_int(out, c1y - cy);
        cff_put_int(out, c2x - c1x);
        cff_put_int(out, c2y - c1y);
        cff_put_int(out, ex - c2x);
        cff_put_int(out, ey - c2y);
        out.push_back(8);  // rrcurveto
        cx = ex;
        cy = ey;
    };
    for (const CurveContour& contour : curve.contours) {
        bool started_contour = false;
        for (const CurveSegment& seg : contour.segments) {
            switch (seg.kind) {
                case CurveSegmentKind::Move: {
                    const long nx = round_to_long(seg.x);
                    const long ny = round_to_long(seg.y);
                    cff_put_int(out, nx - cx);
                    cff_put_int(out, ny - cy);
                    out.push_back(21);  // rmoveto
                    cx = nx;
                    cy = ny;
                    started_contour = true;
                    break;
                }
                case CurveSegmentKind::Line: {
                    if (!started_contour) {
                        started_contour = true;
                    }
                    const long nx = round_to_long(seg.x);
                    const long ny = round_to_long(seg.y);
                    cff_put_int(out, nx - cx);
                    cff_put_int(out, ny - cy);
                    out.push_back(5);  // rlineto
                    cx = nx;
                    cy = ny;
                    break;
                }
                case CurveSegmentKind::Quadratic: {
                    // 二次→三次精确提升。
                    const long c1x = round_to_long(static_cast<double>(cx) +
                                                   (2.0 / 3.0) * (seg.x1 - static_cast<double>(cx)));
                    const long c1y = round_to_long(static_cast<double>(cy) +
                                                   (2.0 / 3.0) * (seg.y1 - static_cast<double>(cy)));
                    const long ex = round_to_long(seg.x);
                    const long ey = round_to_long(seg.y);
                    const long c2x = round_to_long(static_cast<double>(ex) +
                                                   (2.0 / 3.0) * (seg.x1 - seg.x));
                    const long c2y = round_to_long(static_cast<double>(ey) +
                                                   (2.0 / 3.0) * (seg.y1 - seg.y));
                    emit_curve(c1x, c1y, c2x, c2y, ex, ey);
                    break;
                }
                case CurveSegmentKind::Cubic: {
                    emit_curve(round_to_long(seg.x1), round_to_long(seg.y1),
                               round_to_long(seg.x2), round_to_long(seg.y2),
                               round_to_long(seg.x), round_to_long(seg.y));
                    break;
                }
                case CurveSegmentKind::Close:
                    break;
            }
        }
    }
    out.push_back(14);  // endchar
    return out;
}

// CFF INDEX：count=0 只有两个零字节；否则 count + offSize + (count+1) 偏移 + 数据。
std::vector<std::uint8_t> build_cff_index(
    const std::vector<std::vector<std::uint8_t>>& items) {
    std::vector<std::uint8_t> out;
    if (items.empty()) {
        put16(out, 0);
        return out;
    }
    std::size_t total = 0;
    for (const auto& it : items) total += it.size();
    std::uint8_t off_size = 1;
    const std::size_t max_off = total + 1;
    if (max_off > 0xFFFFFF) off_size = 4;
    else if (max_off > 0xFFFF) off_size = 3;
    else if (max_off > 0xFF) off_size = 2;
    put16(out, static_cast<std::uint32_t>(items.size()));
    out.push_back(off_size);
    const auto push_off = [&out, off_size](std::size_t v) {
        for (int i = off_size - 1; i >= 0; --i) {
            out.push_back(static_cast<std::uint8_t>((v >> (8 * i)) & 0xFFu));
        }
    };
    std::size_t off = 1;
    push_off(off);
    for (const auto& it : items) {
        off += it.size();
        push_off(off);
    }
    for (const auto& it : items) {
        out.insert(out.end(), it.begin(), it.end());
    }
    return out;
}

std::vector<std::uint8_t> build_cff_table(const std::vector<GlyphCurve>& curves) {
    std::vector<std::vector<std::uint8_t>> cs_items;
    cs_items.reserve(curves.size());
    for (const GlyphCurve& curve : curves) {
        cs_items.push_back(encode_cff_charstring(curve));
    }
    const std::vector<std::uint8_t> charstrings_index = build_cff_index(cs_items);

    std::vector<std::uint8_t> name_bytes = {'T', 'e', 'r', 'm', 'C', 'h', 'a', 'r', 't'};
    const std::vector<std::uint8_t> name_index = build_cff_index({name_bytes});

    // charset format 0：glyph 1..n-1 的 SID；gid < 391 直接用标准 SID，其余写入 String INDEX。
    std::vector<std::vector<std::uint8_t>> string_items;
    std::vector<std::uint16_t> sids(curves.size(), 0);
    for (std::size_t g = 0; g < curves.size(); ++g) {
        if (g < 391) {
            sids[g] = static_cast<std::uint16_t>(g);
        } else {
            const std::string nm = "g" + std::to_string(g);
            string_items.emplace_back(nm.begin(), nm.end());
            sids[g] = static_cast<std::uint16_t>(391 + string_items.size() - 1);
        }
    }
    const std::vector<std::uint8_t> string_index = build_cff_index(string_items);
    const std::vector<std::uint8_t> global_index = build_cff_index({});

    std::vector<std::uint8_t> charset_block;
    charset_block.push_back(0);  // format 0
    for (std::size_t g = 1; g < curves.size(); ++g) {
        put16(charset_block, sids[g]);
    }

    std::size_t top_len = 16;
    std::vector<std::uint8_t> top_index;
    std::size_t total_size = 0;
    bool converged = false;
    for (int iter = 0; iter < 32; ++iter) {
        std::size_t pos = 4 + name_index.size() + top_len + string_index.size() +
                          global_index.size();
        const std::size_t charset_off = pos;
        pos += charset_block.size();
        const std::size_t charstrings_off = pos;
        pos += charstrings_index.size();
        std::vector<std::uint8_t> top;
        cff_put_int(top, static_cast<long>(charset_off));
        top.push_back(15);  // charset
        cff_put_int(top, static_cast<long>(charstrings_off));
        top.push_back(17);  // CharStrings
        top_index = build_cff_index({top});
        if (top_index.size() == top_len) {
            total_size = pos;
            converged = true;
            break;
        }
        top_len = top_index.size();
    }
    if (!converged) {
        return {};
    }
    std::vector<std::uint8_t> out;
    out.reserve(total_size);
    out.push_back(1);  // major
    out.push_back(0);  // minor
    out.push_back(4);  // hdrSize
    out.push_back(1);  // offSize
    out.insert(out.end(), name_index.begin(), name_index.end());
    out.insert(out.end(), top_index.begin(), top_index.end());
    out.insert(out.end(), string_index.begin(), string_index.end());
    out.insert(out.end(), global_index.begin(), global_index.end());
    out.insert(out.end(), charset_block.begin(), charset_block.end());
    out.insert(out.end(), charstrings_index.begin(), charstrings_index.end());
    return out;
}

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

GlyphBox contours_box(const std::vector<GContour>& contours) {
    GlyphBox box;
    for (const GContour& c : contours) {
        for (const GPoint& p : c.pts) {
            if (!box.valid) {
                box.xmin = box.xmax = p.x;
                box.ymin = box.ymax = p.y;
                box.valid = true;
            } else {
                box.xmin = std::min(box.xmin, p.x);
                box.xmax = std::max(box.xmax, p.x);
                box.ymin = std::min(box.ymin, p.y);
                box.ymax = std::max(box.ymax, p.y);
            }
        }
    }
    return box;
}

void merge_box(GlyphBox& into, const GlyphBox& b) {
    if (!b.valid) return;
    if (!into.valid) {
        into = b;
        return;
    }
    into.xmin = std::min(into.xmin, b.xmin);
    into.ymin = std::min(into.ymin, b.ymin);
    into.xmax = std::max(into.xmax, b.xmax);
    into.ymax = std::max(into.ymax, b.ymax);
}

std::vector<std::uint8_t> build_head(std::uint16_t upem, const GlyphBox& box,
                                     std::int16_t loc_format) {
    std::vector<std::uint8_t> out;
    out.reserve(54);
    put32(out, 0x00010000u);  // version
    put32(out, 0x00010000u);  // fontRevision
    put32(out, 0);            // checkSumAdjustment（由 sfnt_writer 回填）
    put32(out, 0x5F0F3CF5u);  // magicNumber
    put16(out, 0x0003u);      // flags
    put16(out, upem);
    put64(out, 0);  // created
    put64(out, 0);  // modified
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(box.valid ? box.xmin : 0)));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(box.valid ? box.ymin : 0)));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(box.valid ? box.xmax : 0)));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(box.valid ? box.ymax : 0)));
    put16(out, 0);  // macStyle
    put16(out, 8);  // lowestRecPPEM
    put16(out, 2);  // fontDirectionHint
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(loc_format)));
    put16(out, 0);  // glyphDataFormat
    return out;
}

std::vector<std::uint8_t> build_hhea(double ascent, double descent, double line_gap,
                                     std::uint16_t adv_max, long min_lsb, long min_rsb,
                                     long x_max_extent, std::uint16_t num_hmetrics) {
    const auto clamp16 = [](long v) -> std::int16_t {
        if (v < -32768) return static_cast<std::int16_t>(-32768);
        if (v > 32767) return static_cast<std::int16_t>(32767);
        return static_cast<std::int16_t>(v);
    };
    std::vector<std::uint8_t> out;
    out.reserve(36);
    put32(out, 0x00010000u);
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(round_to_long(ascent)))));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(round_to_long(descent)))));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(round_to_long(line_gap)))));
    put16(out, adv_max);
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(min_lsb))));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(min_rsb))));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(x_max_extent))));
    put16(out, 1);  // caretSlopeRise
    put16(out, 0);  // caretSlopeRun
    put16(out, 0);  // caretOffset
    put16(out, 0);  // reserved
    put16(out, 0);
    put16(out, 0);
    put16(out, 0);
    put16(out, 0);  // metricDataFormat
    put16(out, num_hmetrics);
    return out;
}

std::vector<std::uint8_t> build_hmtx(const std::vector<std::uint16_t>& advances,
                                     const std::vector<long>& lsbs) {
    std::vector<std::uint8_t> out;
    const std::size_t n = advances.size();
    out.reserve(n * 4);
    for (std::size_t i = 0; i < n; ++i) {
        put16(out, advances[i]);
        const long lsb = i < lsbs.size() ? lsbs[i] : 0;
        const std::int16_t v = lsb < -32768 ? -32768 : (lsb > 32767 ? 32767 : static_cast<std::int16_t>(lsb));
        put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(v)));
    }
    return out;
}

std::vector<std::uint8_t> build_maxp_tt(std::uint16_t num_glyphs, std::uint16_t max_points,
                                        std::uint16_t max_contours) {
    std::vector<std::uint8_t> out;
    out.reserve(32);
    put32(out, 0x00010000u);
    put16(out, num_glyphs);
    put16(out, max_points);
    put16(out, max_contours);
    put16(out, 0);  // maxCompositePoints
    put16(out, 0);  // maxCompositeContours
    put16(out, 1);  // maxZones
    put16(out, 0);  // maxTwilightPoints
    put16(out, 0);  // maxStorage
    put16(out, 0);  // maxFunctionDefs
    put16(out, 0);  // maxInstructionDefs
    put16(out, 0);  // maxStackElements
    put16(out, 0);  // maxSizeOfInstructions
    put16(out, 0);  // maxComponentElements
    put16(out, 0);  // maxComponentDepth
    return out;
}

std::vector<std::uint8_t> build_maxp_cff(std::uint16_t num_glyphs) {
    std::vector<std::uint8_t> out;
    put32(out, 0x00005000u);
    put16(out, num_glyphs);
    return out;
}

std::vector<std::uint8_t> build_post_v3() {
    std::vector<std::uint8_t> out(32, 0);
    out[0] = 0;
    out[1] = 3;
    out[2] = 0;
    out[3] = 0;
    return out;
}

std::vector<std::uint8_t> to_utf16be(const std::string& s) {
    std::vector<std::uint8_t> out;
    out.reserve(s.size() * 2);
    for (const char ch : s) {
        out.push_back(0);
        out.push_back(static_cast<std::uint8_t>(static_cast<unsigned char>(ch)));
    }
    return out;
}

std::vector<std::uint8_t> build_name_table(const std::string& family) {
    const std::string fam = family.empty() ? "Converted" : family;
    const std::string sub = "Regular";
    const std::string full = fam + " " + sub;
    const std::string ps = "TermChartConverted";
    struct Rec {
        std::uint16_t id;
        std::vector<std::uint8_t> str;
    };
    const std::vector<Rec> recs = {
        {1, to_utf16be(fam)},
        {2, to_utf16be(sub)},
        {4, to_utf16be(full)},
        {6, to_utf16be(ps)},
    };
    std::vector<std::uint8_t> out;
    const std::size_t count = recs.size();
    const std::size_t string_off = 6 + 12 * count;
    put16(out, 0);  // format
    put16(out, static_cast<std::uint32_t>(count));
    put16(out, static_cast<std::uint32_t>(string_off));
    std::size_t off = 0;
    for (const Rec& r : recs) {
        put16(out, 3);       // platformID = Windows
        put16(out, 1);       // encodingID = Unicode BMP
        put16(out, 0x0409u); // languageID = en-US
        put16(out, r.id);
        put16(out, static_cast<std::uint32_t>(r.str.size()));
        put16(out, static_cast<std::uint32_t>(off));
        off += r.str.size();
    }
    for (const Rec& r : recs) {
        out.insert(out.end(), r.str.begin(), r.str.end());
    }
    return out;
}

std::vector<std::uint8_t> build_os2_table(std::uint16_t x_avg, double ascender,
                                          double descender, std::uint32_t first_cp,
                                          std::uint32_t last_cp) {
    const auto clamp16 = [](long v) -> std::int16_t {
        if (v < -32768) return static_cast<std::int16_t>(-32768);
        if (v > 32767) return static_cast<std::int16_t>(32767);
        return static_cast<std::int16_t>(v);
    };
    const auto u16 = [](long v) -> std::uint16_t {
        if (v < 0) return 0;
        if (v > 65535) return 65535;
        return static_cast<std::uint16_t>(v);
    };
    std::vector<std::uint8_t> out;
    out.reserve(78);
    put16(out, 0);          // version
    put16(out, x_avg);      // xAvgCharWidth
    put16(out, 400);        // usWeightClass (Regular)
    put16(out, 5);          // usWidthClass (Medium)
    put16(out, 0);          // fsType
    put16(out, 650);        // ySubscriptXSize
    put16(out, 600);        // ySubscriptYSize
    put16(out, 0);          // ySubscriptXOffset
    put16(out, 75);         // ySubscriptYOffset
    put16(out, 650);        // ySuperscriptXSize
    put16(out, 600);        // ySuperscriptYSize
    put16(out, 0);          // ySuperscriptXOffset
    put16(out, 350);        // ySuperscriptYOffset
    put16(out, 50);         // yStrikeoutSize
    put16(out, 250);        // yStrikeoutPosition
    put16(out, 0);          // sFamilyClass
    for (int i = 0; i < 10; ++i) out.push_back(0);  // panose
    for (int i = 0; i < 4; ++i) put32(out, 0);      // ulUnicodeRange1..4
    out.push_back('N'); out.push_back('O'); out.push_back('N'); out.push_back('E');  // achVendID
    put16(out, 0x0040u);    // fsSelection = REGULAR
    put16(out, u16(static_cast<long>(first_cp)));
    put16(out, u16(static_cast<long>(last_cp)));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(round_to_long(ascender)))));
    put16(out, static_cast<std::uint32_t>(static_cast<std::uint16_t>(clamp16(round_to_long(descender)))));
    put16(out, 0);  // sTypoLineGap
    put16(out, u16(round_to_long(ascender > 0 ? ascender : 0)));
    put16(out, u16(round_to_long(-descender > 0 ? -descender : 0)));
    return out;
}

std::vector<std::uint8_t> build_cmap_table(
    const std::vector<std::pair<char32_t, std::uint16_t>>& raw_pairs) {
    std::vector<std::pair<std::uint32_t, std::uint16_t>> pairs;
    pairs.reserve(raw_pairs.size());
    for (const auto& [cp, gid] : raw_pairs) {
        pairs.emplace_back(static_cast<std::uint32_t>(cp), gid);
    }
    std::sort(pairs.begin(), pairs.end());
    bool has_beyond_bmp = false;
    for (const auto& [cp, gid] : pairs) {
        (void)gid;
        if (cp > 0xFFFFu) {
            has_beyond_bmp = true;
            break;
        }
    }

    std::vector<std::uint8_t> sub;
    std::uint16_t platform_id = 3;
    std::uint16_t encoding_id = 1;
    if (has_beyond_bmp) {
        platform_id = 3;
        encoding_id = 10;
        // format 12
        struct Group {
            std::uint32_t start;
            std::uint32_t end;
            std::uint32_t start_gid;
        };
        std::vector<Group> groups;
        for (const auto& [cp, gid] : pairs) {
            if (!groups.empty() && cp == groups.back().end + 1 &&
                static_cast<std::uint32_t>(gid) ==
                    groups.back().start_gid + (cp - groups.back().start)) {
                groups.back().end = cp;
            } else {
                groups.push_back(Group{cp, cp, gid});
            }
        }
        const std::size_t length = 16 + 12 * groups.size();
        put16(sub, 12);  // format
        put16(sub, 0);   // reserved
        put32(sub, static_cast<std::uint32_t>(length));
        put32(sub, 0);  // language
        put32(sub, static_cast<std::uint32_t>(groups.size()));
        for (const Group& g : groups) {
            put32(sub, g.start);
            put32(sub, g.end);
            put32(sub, g.start_gid);
        }
    } else {
        // format 4
        struct Seg {
            std::uint16_t start;
            std::uint16_t end;
            std::uint16_t delta;
        };
        std::vector<Seg> segs;
        for (const auto& [cp, gid] : pairs) {
            if (cp > 0xFFFFu) continue;
            const std::uint16_t c = static_cast<std::uint16_t>(cp);
            const std::uint16_t delta = static_cast<std::uint16_t>(gid - c);
            if (!segs.empty() && c == static_cast<std::uint16_t>(segs.back().end + 1) &&
                segs.back().end != 0xFFFFu && segs.back().delta == delta) {
                segs.back().end = c;
            } else {
                segs.push_back(Seg{c, c, delta});
            }
        }
        segs.push_back(Seg{0xFFFFu, 0xFFFFu, 1});
        const std::size_t seg_count = segs.size();
        const std::size_t length = 16 + 8 * seg_count;
        std::size_t search_range = 2;
        std::size_t entry_selector = 0;
        while (search_range * 2 <= seg_count * 2) {
            search_range *= 2;
            ++entry_selector;
        }
        put16(sub, 4);
        put16(sub, static_cast<std::uint32_t>(length));
        put16(sub, 0);
        put16(sub, static_cast<std::uint32_t>(seg_count * 2));
        put16(sub, static_cast<std::uint32_t>(search_range));
        put16(sub, static_cast<std::uint32_t>(entry_selector));
        put16(sub, static_cast<std::uint32_t>(seg_count * 2 - search_range));
        for (const Seg& s : segs) put16(sub, s.end);
        put16(sub, 0);  // reservedPad
        for (const Seg& s : segs) put16(sub, s.start);
        for (const Seg& s : segs) put16(sub, s.delta);
        for (std::size_t i = 0; i < seg_count; ++i) put16(sub, 0);  // idRangeOffset
    }

    std::vector<std::uint8_t> out;
    put16(out, 0);  // version
    put16(out, 1);  // numTables
    put16(out, platform_id);
    put16(out, encoding_id);
    put32(out, 12);  // offset
    out.insert(out.end(), sub.begin(), sub.end());
    return out;
}

std::uint32_t read_be32(const std::uint8_t* p) {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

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

BuiltGlyf build_glyf_tables(const std::vector<std::vector<GContour>>& glyphs) {
    BuiltGlyf out;
    out.boxes.resize(glyphs.size());
    out.loca.reserve((glyphs.size() + 1) * 4);
    put32(out.loca, 0);
    std::size_t offset = 0;
    for (std::size_t i = 0; i < glyphs.size(); ++i) {
        std::vector<std::uint8_t> bytes = encode_simple_glyph(glyphs[i]);
        if (!bytes.empty()) {
            while ((bytes.size() & 3u) != 0) {
                bytes.push_back(0);
            }
            out.glyf.insert(out.glyf.end(), bytes.begin(), bytes.end());
            offset += bytes.size();
            out.boxes[i] = contours_box(glyphs[i]);
            merge_box(out.global, out.boxes[i]);
            std::uint32_t pts = 0;
            for (const GContour& c : glyphs[i]) {
                pts += static_cast<std::uint32_t>(c.pts.size());
            }
            if (pts > 0xFFFFu) return BuiltGlyf{};
            out.max_points = std::max(out.max_points, static_cast<std::uint16_t>(pts));
            out.max_contours = std::max(
                out.max_contours, static_cast<std::uint16_t>(glyphs[i].size()));
        }
        put32(out.loca, static_cast<std::uint32_t>(offset));
    }
    return out;
}

// ---------------------------------------------------------------------------
// 源表查询与保留策略
// ---------------------------------------------------------------------------

const SfntTable* find_src_table(const std::vector<SfntTable>& tables, std::uint32_t tag) {
    for (const SfntTable& t : tables) {
        if (t.tag == tag) return &t;
    }
    return nullptr;
}

bool is_hinting_or_var_table(std::uint32_t tag) {
    return tag == font_tag("fpgm") || tag == font_tag("prep") || tag == font_tag("cvt ") ||
           tag == font_tag("gasp") || tag == font_tag("hdmx") || tag == font_tag("LTSH") ||
           tag == font_tag("VDMX") || tag == font_tag("fvar") || tag == font_tag("gvar") ||
           tag == font_tag("avar") || tag == font_tag("cvar") || tag == font_tag("HVAR") ||
           tag == font_tag("VVAR") || tag == font_tag("MVAR") || tag == font_tag("DSIG");
}

std::vector<std::uint8_t> make_head(const SfntTable* src_head, std::uint16_t upem,
                                    const GlyphBox& box, std::int16_t loc_format) {
    if (src_head != nullptr && src_head->data.size() >= 54) {
        std::vector<std::uint8_t> out(src_head->data.begin(), src_head->data.begin() + 54);
        if (box.valid) {
            const auto put_at16 = [&out](std::size_t off, long v) {
                const std::int16_t s = v < -32768 ? -32768
                                                  : (v > 32767 ? 32767 : static_cast<std::int16_t>(v));
                const std::uint16_t u = static_cast<std::uint16_t>(s);
                out[off] = static_cast<std::uint8_t>((u >> 8) & 0xFFu);
                out[off + 1] = static_cast<std::uint8_t>(u & 0xFFu);
            };
            put_at16(36, box.xmin);
            put_at16(38, box.ymin);
            put_at16(40, box.xmax);
            put_at16(42, box.ymax);
        }
        out[8] = 0;
        out[9] = 0;
        out[10] = 0;
        out[11] = 0;
        out[50] = static_cast<std::uint8_t>((static_cast<std::uint16_t>(loc_format) >> 8) & 0xFFu);
        out[51] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(loc_format) & 0xFFu);
        return out;
    }
    return build_head(upem, box, loc_format);
}

// 补全转换输出缺失的必需表（hhea / hmtx / cmap / name）。
void append_missing_companion_tables(std::vector<SfntTable>& out,
                                     const std::vector<SfntTable>& src,
                                     const parse::detail::SfntReader& reader,
                                     const std::string& family) {
    const double upem = reader.units_per_em() > 0.0 ? reader.units_per_em() : 1000.0;
    const parse::TtfMetrics m = reader.metrics();
    const auto has_src = [&src](std::uint32_t tag) {
        return find_src_table(src, tag) != nullptr;
    };
    const std::uint16_t n = reader.glyph_count();
    if (!has_src(font_tag("hhea"))) {
        const double ascent = m.ascent * upem;
        const double descent = m.descent * upem;
        std::uint16_t adv_max = 0;
        for (std::uint16_t g = 0; g < n; ++g) {
            adv_max = std::max(adv_max, reader.advance_units(g));
        }
        out.push_back(SfntTable{font_tag("hhea"),
                                build_hhea(ascent, descent, m.line_gap * upem, adv_max, 0, 0, 0,
                                           n)});
    }
    if (!has_src(font_tag("hmtx"))) {
        std::vector<std::uint16_t> advances;
        std::vector<long> lsbs;
        advances.reserve(n);
        for (std::uint16_t g = 0; g < n; ++g) {
            advances.push_back(reader.advance_units(g));
            lsbs.push_back(0);
        }
        out.push_back(SfntTable{font_tag("hmtx"), build_hmtx(advances, lsbs)});
    }
    if (!has_src(font_tag("cmap"))) {
        const auto& map = reader.cmap_map();
        std::vector<std::pair<char32_t, std::uint16_t>> pairs;
        pairs.reserve(map.size());
        for (const auto& [cp, gid] : map) {
            pairs.emplace_back(static_cast<char32_t>(cp), gid);
        }
        out.push_back(SfntTable{font_tag("cmap"), build_cmap_table(pairs)});
    }
    if (!has_src(font_tag("name"))) {
        out.push_back(SfntTable{font_tag("name"), build_name_table(family)});
    }
    if (!has_src(font_tag("post"))) {
        out.push_back(SfntTable{font_tag("post"), build_post_v3()});
    }
}

// ---------------------------------------------------------------------------
// TrueType → CFF
// ---------------------------------------------------------------------------

Result<std::vector<std::uint8_t>> convert_to_cff(const std::uint8_t* base,
                                                 std::size_t base_size,
                                                 std::uint32_t face_index,
                                                 const std::vector<SfntTable>& src,
                                                 ConvertReport& report) {
    auto ttf_res = parse::TtfFont::load(base, base_size, face_index);
    if (!ttf_res) {
        return Unexpected<ErrorCode>(ttf_res.error());
    }
    parse::TtfFont& ttf = *ttf_res;
    auto reader_res = parse::detail::SfntReader::open(base, base_size, face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const parse::detail::SfntReader reader = *reader_res;
    const std::uint16_t n = ttf.glyph_count();
    if (n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }

    std::vector<GlyphCurve> curves;
    curves.reserve(n);
    for (std::uint16_t g = 0; g < n; ++g) {
        auto cr = ttf.glyph_curve_by_id(g);
        if (!cr) {
            return Unexpected<ErrorCode>(cr.error());
        }
        curves.push_back(std::move(*cr));
    }
    std::vector<std::uint8_t> cff = build_cff_table(curves);
    if (cff.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }

    std::vector<SfntTable> out;
    out.reserve(src.size() + 2);
    for (const SfntTable& t : src) {
        if (t.tag == font_tag("head") || t.tag == font_tag("maxp")) {
            continue;  // 重建
        }
        if (t.tag == font_tag("glyf") || t.tag == font_tag("loca") ||
            is_hinting_or_var_table(t.tag)) {
            report.dropped_tables.push_back(t.tag);
            continue;
        }
        out.push_back(t);
    }
    const std::uint16_t upem =
        static_cast<std::uint16_t>(round_to_long(reader.units_per_em() > 0 ? reader.units_per_em() : 1000.0));
    out.push_back(SfntTable{font_tag("head"),
                            make_head(find_src_table(src, font_tag("head")), upem, GlyphBox{}, 0)});
    out.push_back(SfntTable{font_tag("maxp"), build_maxp_cff(n)});
    out.push_back(SfntTable{font_tag("CFF "), std::move(cff)});
    append_missing_companion_tables(out, src, reader, "Converted");
    auto bytes = write_sfnt(font_tag("OTTO"), out);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    report.target_format = "OpenType-CFF";
    return *bytes;
}

void box_add_point(GlyphBox& box, long x, long y) {
    if (!box.valid) {
        box.xmin = box.xmax = x;
        box.ymin = box.ymax = y;
        box.valid = true;
    } else {
        box.xmin = std::min(box.xmin, x);
        box.xmax = std::max(box.xmax, x);
        box.ymin = std::min(box.ymin, y);
        box.ymax = std::max(box.ymax, y);
    }
}

GlyphBox curves_box(const std::vector<GlyphCurve>& curves) {
    GlyphBox box;
    for (const GlyphCurve& curve : curves) {
        for (const CurveContour& contour : curve.contours) {
            for (const CurveSegment& seg : contour.segments) {
                if (seg.kind == CurveSegmentKind::Move || seg.kind == CurveSegmentKind::Line ||
                    seg.kind == CurveSegmentKind::Quadratic ||
                    seg.kind == CurveSegmentKind::Cubic) {
                    box_add_point(box, round_to_long(seg.x), round_to_long(seg.y));
                }
                if (seg.kind == CurveSegmentKind::Quadratic ||
                    seg.kind == CurveSegmentKind::Cubic) {
                    box_add_point(box, round_to_long(seg.x1), round_to_long(seg.y1));
                }
                if (seg.kind == CurveSegmentKind::Cubic) {
                    box_add_point(box, round_to_long(seg.x2), round_to_long(seg.y2));
                }
            }
        }
    }
    return box;
}

// ---------------------------------------------------------------------------
// CFF → TrueType
// ---------------------------------------------------------------------------

Result<std::vector<std::uint8_t>> convert_to_tt(const std::uint8_t* base, std::size_t base_size,
                                                std::uint32_t face_index,
                                                const std::vector<SfntTable>& src,
                                                ConvertReport& report, double tolerance) {
    auto reader_res = parse::detail::SfntReader::open(base, base_size, face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const parse::detail::SfntReader reader = *reader_res;
    parse::detail::CffBackend backend(reader);
    if (!backend.valid()) {
        return Unexpected<ErrorCode>(backend.last_error());
    }
    const std::uint16_t n = reader.glyph_count();
    if (n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const double tol = (std::isfinite(tolerance) && tolerance > 0.0) ? tolerance : 0.5;
    std::vector<std::vector<GContour>> glyphs;
    glyphs.reserve(n);
    std::uint32_t approx = 0;
    for (std::uint16_t g = 0; g < n; ++g) {
        auto cr = backend.outline_curve(g);
        if (!cr) {
            return Unexpected<ErrorCode>(cr.error());
        }
        bool had_cubic = false;
        std::vector<GContour> gs = glyph_curve_to_glyf(*cr, tol, had_cubic);
        if (had_cubic) {
            ++approx;
        }
        glyphs.push_back(std::move(gs));
    }
    report.approximated_glyphs = approx;
    BuiltGlyf built = build_glyf_tables(glyphs);
    if (built.loca.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    std::vector<SfntTable> out;
    out.reserve(src.size() + 4);
    for (const SfntTable& t : src) {
        if (t.tag == font_tag("head") || t.tag == font_tag("maxp")) {
            continue;  // 重建
        }
        if (t.tag == font_tag("CFF ") || t.tag == font_tag("CFF2") ||
            t.tag == font_tag("VORG") || is_hinting_or_var_table(t.tag)) {
            report.dropped_tables.push_back(t.tag);
            continue;
        }
        out.push_back(t);
    }
    const std::uint16_t upem = static_cast<std::uint16_t>(
        round_to_long(reader.units_per_em() > 0.0 ? reader.units_per_em() : 1000.0));
    out.push_back(SfntTable{
        font_tag("head"),
        make_head(find_src_table(src, font_tag("head")), upem, built.global, 1)});
    out.push_back(SfntTable{font_tag("maxp"),
                            build_maxp_tt(n, built.max_points, built.max_contours)});
    out.push_back(SfntTable{font_tag("glyf"), std::move(built.glyf)});
    out.push_back(SfntTable{font_tag("loca"), std::move(built.loca)});
    append_missing_companion_tables(out, src, reader, "Converted");
    auto bytes = write_sfnt(0x00010000u, out);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    report.target_format = "TrueType";
    return *bytes;
}

// 原格式直通：仅解包容器与重排表，按 writer 默认丢弃 DSIG。
Result<std::vector<std::uint8_t>> passthrough_sfnt(const std::vector<SfntTable>& src,
                                                   std::uint32_t flavor, ConvertReport& report) {
    if (find_src_table(src, font_tag("DSIG")) != nullptr) {
        report.dropped_tables.push_back(font_tag("DSIG"));
    }
    auto bytes = write_sfnt(flavor, src);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    report.target_format = (flavor == font_tag("OTTO")) ? "OpenType-CFF" : "TrueType";
    return *bytes;
}

// 用一组三次曲线重建 CFF 输出（复用于 CFF2 → CFF1 与 UFO → CFF）。
Result<std::vector<std::uint8_t>> assemble_cff_output(const std::vector<GlyphCurve>& curves,
                                                      const std::vector<SfntTable>& src,
                                                      const parse::detail::SfntReader& reader,
                                                      ConvertReport& report) {
    const std::uint16_t n = static_cast<std::uint16_t>(curves.size());
    if (n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::uint8_t> cff = build_cff_table(curves);
    if (cff.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<SfntTable> out;
    out.reserve(src.size() + 2);
    for (const SfntTable& t : src) {
        if (t.tag == font_tag("head") || t.tag == font_tag("maxp")) {
            continue;
        }
        if (t.tag == font_tag("glyf") || t.tag == font_tag("loca") ||
            t.tag == font_tag("CFF2") || is_hinting_or_var_table(t.tag)) {
            report.dropped_tables.push_back(t.tag);
            continue;
        }
        out.push_back(t);
    }
    const std::uint16_t upem = static_cast<std::uint16_t>(
        round_to_long(reader.units_per_em() > 0.0 ? reader.units_per_em() : 1000.0));
    out.push_back(SfntTable{
        font_tag("head"),
        make_head(find_src_table(src, font_tag("head")), upem, GlyphBox{}, 0)});
    out.push_back(SfntTable{font_tag("maxp"), build_maxp_cff(n)});
    out.push_back(SfntTable{font_tag("CFF "), std::move(cff)});
    append_missing_companion_tables(out, src, reader, "Converted");
    auto bytes = write_sfnt(font_tag("OTTO"), out);
    if (!bytes) {
        return Unexpected<ErrorCode>(bytes.error());
    }
    report.target_format = "OpenType-CFF";
    return *bytes;
}

// CFF2 → CFF1：取默认实例曲线重建 CFF 表。
Result<std::vector<std::uint8_t>> convert_cff2_to_cff1(const std::uint8_t* base,
                                                       std::size_t base_size,
                                                       std::uint32_t face_index,
                                                       const std::vector<SfntTable>& src,
                                                       ConvertReport& report) {
    auto reader_res = parse::detail::SfntReader::open(base, base_size, face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const parse::detail::SfntReader reader = *reader_res;
    parse::detail::CffBackend backend(reader);
    if (!backend.valid()) {
        return Unexpected<ErrorCode>(backend.last_error());
    }
    const std::uint16_t n = reader.glyph_count();
    if (n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<GlyphCurve> curves;
    curves.reserve(n);
    for (std::uint16_t g = 0; g < n; ++g) {
        auto cr = backend.outline_curve(g);
        if (!cr) {
            return Unexpected<ErrorCode>(cr.error());
        }
        curves.push_back(std::move(*cr));
    }
    return assemble_cff_output(curves, src, reader, report);
}

}  // namespace

Result<std::vector<std::uint8_t>> convert_font(const std::uint8_t* data, std::size_t size,
                                               const ConvertRequest& request,
                                               ConvertReport* report) noexcept {
    try {
        ConvertReport local;
        ConvertReport& rep = report != nullptr ? *report : local;
        rep = ConvertReport{};
        if (data == nullptr || size < 4) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        const std::uint32_t magic = read_be32(data);
        std::vector<std::uint8_t> unpacked;
        const std::uint8_t* base = data;
        std::size_t base_size = size;
        if (magic == font_tag("wOFF")) {
            auto r = parse::detail::unwoff(data, size);
            if (!r) return Unexpected<ErrorCode>(r.error());
            unpacked = std::move(*r);
            base = unpacked.data();
            base_size = unpacked.size();
            rep.source_format = "WOFF";
        } else if (magic == font_tag("wOF2")) {
            auto r = parse::detail::unwoff2(data, size);
            if (!r) return Unexpected<ErrorCode>(r.error());
            unpacked = std::move(*r);
            base = unpacked.data();
            base_size = unpacked.size();
            rep.source_format = "WOFF2";
        } else if (magic == font_tag("ttcf")) {
            rep.source_format = "TTC";
        } else if (!(magic == 0x00010000u || magic == font_tag("true") ||
                     magic == font_tag("OTTO"))) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }

        auto tables_res = read_tables(base, base_size, request.face_index);
        if (!tables_res) return Unexpected<ErrorCode>(tables_res.error());
        const std::vector<SfntTable> src = std::move(*tables_res);
        auto reader_res = parse::detail::SfntReader::open(base, base_size, request.face_index);
        if (!reader_res) return Unexpected<ErrorCode>(reader_res.error());
        const std::uint32_t flavor = reader_res->flavor();
        const bool is_otto = flavor == font_tag("OTTO");
        if (!is_otto && flavor != 0x00010000u && flavor != font_tag("true")) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        if (rep.source_format.empty()) {
            rep.source_format = is_otto ? "OpenType-CFF" : "TrueType";
        }

        const bool has_glyf = find_src_table(src, font_tag("glyf")) != nullptr &&
                              find_src_table(src, font_tag("loca")) != nullptr;
        const bool has_cff2 = find_src_table(src, font_tag("CFF2")) != nullptr;
        const bool has_cff = find_src_table(src, font_tag("CFF ")) != nullptr;
        // 0=none 1=TrueType 2=CFF1 3=CFF2
        int outline = 0;
        if (is_otto) {
            outline = has_cff2 ? 3 : (has_cff ? 2 : 0);
        } else {
            outline = has_glyf ? 1 : 0;
        }
        if (outline == 0) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }

        if (request.target == OutlineFormat::Auto) {
            return passthrough_sfnt(src, flavor, rep);
        }
        if (request.target == OutlineFormat::TrueType) {
            if (outline == 1) return passthrough_sfnt(src, flavor, rep);
            return convert_to_tt(base, base_size, request.face_index, src, rep,
                                 request.cubic_tolerance);
        }
        // target == OutlineFormat::Cff
        if (outline == 2) return passthrough_sfnt(src, flavor, rep);
        if (outline == 3) return convert_cff2_to_cff1(base, base_size, request.face_index, src, rep);
        return convert_to_cff(base, base_size, request.face_index, src, rep);
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> convert_ufo_to_sfnt(const std::filesystem::path& directory,
                                                      const ConvertRequest& request,
                                                      ConvertReport* report) noexcept {
    try {
        ConvertReport local;
        ConvertReport& rep = report != nullptr ? *report : local;
        rep = ConvertReport{};
        parse::detail::UfoBackend ufo(directory);
        if (!ufo.valid()) {
            ErrorCode ec = ufo.last_error();
            if (ec == ErrorCode::Ok) ec = ErrorCode::IoError;
            return Unexpected<ErrorCode>(ec);
        }
        const std::uint16_t n = ufo.glyph_count();
        if (n == 0) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        rep.source_format = "UFO";

        std::vector<GlyphCurve> curves;
        curves.reserve(n);
        for (std::uint16_t g = 0; g < n; ++g) {
            auto cr = ufo.outline_curve(g);
            if (!cr) return Unexpected<ErrorCode>(cr.error());
            curves.push_back(std::move(*cr));
        }

        const double upem_d = ufo.units_per_em() > 0.0 ? ufo.units_per_em() : 1000.0;
        const std::uint16_t upem = static_cast<std::uint16_t>(round_to_long(upem_d));
        const double asc = ufo.ascender_units();
        const double desc = ufo.descender_units();
        const std::string family = ufo.family_name();

        std::vector<std::uint16_t> advances(n, 0);
        std::uint32_t adv_sum = 0;
        std::uint16_t adv_max = 0;
        for (std::uint16_t g = 0; g < n; ++g) {
            const std::uint16_t aw = ufo.advance_units(g);
            advances[g] = aw;
            adv_sum += aw;
            adv_max = std::max(adv_max, aw);
        }
        const std::uint16_t x_avg = n > 0 ? static_cast<std::uint16_t>(adv_sum / n) : 500;

        std::vector<std::pair<char32_t, std::uint16_t>> pairs;
        pairs.reserve(ufo.cmap_map().size());
        for (const auto& [cp, gid] : ufo.cmap_map()) pairs.emplace_back(cp, gid);
        std::sort(pairs.begin(), pairs.end());
        const std::uint32_t first_cp =
            pairs.empty() ? 0u : static_cast<std::uint32_t>(pairs.front().first);
        const std::uint32_t last_cp =
            pairs.empty() ? 0u : static_cast<std::uint32_t>(pairs.back().first);

        std::vector<SfntTable> out;
        out.push_back(SfntTable{font_tag("cmap"), build_cmap_table(pairs)});
        out.push_back(SfntTable{font_tag("name"), build_name_table(family)});
        out.push_back(SfntTable{font_tag("OS/2"), build_os2_table(x_avg, asc, desc, first_cp, last_cp)});
        out.push_back(SfntTable{font_tag("post"), build_post_v3()});

        const OutlineFormat target =
            request.target == OutlineFormat::Auto ? OutlineFormat::TrueType : request.target;
        if (target == OutlineFormat::Cff) {
            const GlyphBox box = curves_box(curves);
            std::vector<std::uint8_t> cff = build_cff_table(curves);
            if (cff.empty()) return Unexpected<ErrorCode>(ErrorCode::ParseError);
            out.push_back(SfntTable{font_tag("head"), build_head(upem, box, 0)});
            out.push_back(SfntTable{font_tag("hhea"),
                                    build_hhea(asc, desc, 0, adv_max, 0, 0, 0, n)});
            out.push_back(SfntTable{font_tag("hmtx"),
                                    build_hmtx(advances, std::vector<long>(n, 0))});
            out.push_back(SfntTable{font_tag("maxp"), build_maxp_cff(n)});
            out.push_back(SfntTable{font_tag("CFF "), std::move(cff)});
            auto bytes = write_sfnt(font_tag("OTTO"), out);
            if (!bytes) return Unexpected<ErrorCode>(bytes.error());
            rep.target_format = "OpenType-CFF";
            return *bytes;
        }

        const double tol =
            (std::isfinite(request.cubic_tolerance) && request.cubic_tolerance > 0.0)
                ? request.cubic_tolerance
                : 0.5;
        std::vector<std::vector<GContour>> glyphs;
        glyphs.reserve(n);
        std::uint32_t approx = 0;
        for (const GlyphCurve& c : curves) {
            bool had_cubic = false;
            std::vector<GContour> gs = glyph_curve_to_glyf(c, tol, had_cubic);
            if (had_cubic) ++approx;
            glyphs.push_back(std::move(gs));
        }
        rep.approximated_glyphs = approx;
        BuiltGlyf built = build_glyf_tables(glyphs);
        if (built.loca.empty()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);

        std::vector<long> lsbs(n, 0);
        long min_lsb = 0;
        long min_rsb = 0;
        long x_max_extent = 0;
        for (std::uint16_t g = 0; g < n; ++g) {
            long lsb = 0;
            long extent = 0;
            long rsb = static_cast<long>(advances[g]);
            if (built.boxes[g].valid) {
                lsb = built.boxes[g].xmin;
                extent = built.boxes[g].xmax;
                rsb = static_cast<long>(advances[g]) - built.boxes[g].xmax;
            }
            lsbs[g] = lsb;
            if (g == 0) {
                min_lsb = lsb;
                min_rsb = rsb;
                x_max_extent = extent;
            } else {
                min_lsb = std::min(min_lsb, lsb);
                min_rsb = std::min(min_rsb, rsb);
                x_max_extent = std::max(x_max_extent, extent);
            }
        }

        out.push_back(SfntTable{font_tag("head"), build_head(upem, built.global, 1)});
        out.push_back(SfntTable{font_tag("hhea"), build_hhea(asc, desc, 0, adv_max, min_lsb,
                                                             min_rsb, x_max_extent, n)});
        out.push_back(SfntTable{font_tag("hmtx"), build_hmtx(advances, lsbs)});
        out.push_back(SfntTable{font_tag("maxp"),
                                build_maxp_tt(n, built.max_points, built.max_contours)});
        out.push_back(SfntTable{font_tag("glyf"), std::move(built.glyf)});
        out.push_back(SfntTable{font_tag("loca"), std::move(built.loca)});
        auto bytes = write_sfnt(0x00010000u, out);
        if (!bytes) return Unexpected<ErrorCode>(bytes.error());
        rep.target_format = "TrueType";
        return *bytes;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

// ---------------------------------------------------------------------------
// sfnt → UFO 写回（P5）
// ---------------------------------------------------------------------------

namespace {

inline std::uint16_t read_be16_at(const std::uint8_t* p) {
    return static_cast<std::uint16_t>((static_cast<std::uint32_t>(p[0]) << 8) |
                                      static_cast<std::uint32_t>(p[1]));
}

std::string decode_utf16be(const std::uint8_t* p, std::size_t n) {
    std::string out;
    out.reserve(n / 2);
    auto push_cp = [&out](std::uint32_t u) {
        if (u < 0x80u) {
            out.push_back(static_cast<char>(u));
        } else if (u < 0x800u) {
            out.push_back(static_cast<char>(0xC0u | (u >> 6)));
            out.push_back(static_cast<char>(0x80u | (u & 0x3Fu)));
        } else if (u < 0x10000u) {
            out.push_back(static_cast<char>(0xE0u | (u >> 12)));
            out.push_back(static_cast<char>(0x80u | ((u >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (u & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (u >> 18)));
            out.push_back(static_cast<char>(0x80u | ((u >> 12) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((u >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (u & 0x3Fu)));
        }
    };
    for (std::size_t i = 0; i + 1 < n; i += 2) {
        std::uint32_t u = (static_cast<std::uint32_t>(p[i]) << 8) | p[i + 1];
        if (u >= 0xD800u && u <= 0xDBFFu && i + 3 < n) {
            const std::uint32_t lo =
                (static_cast<std::uint32_t>(p[i + 2]) << 8) | p[i + 3];
            if (lo >= 0xDC00u && lo <= 0xDFFFu) {
                u = 0x10000u + ((u - 0xD800u) << 10) + (lo - 0xDC00u);
                i += 2;
            }
        }
        if (u >= 0xD800u && u <= 0xDFFFu) continue;  // 孤立代理项丢弃
        push_cp(u);
    }
    return out;
}

// name 表读取 familyName（nameID 1 优先，其次 typographic family 16）。
std::string read_family_name(const std::vector<SfntTable>& src) {
    const SfntTable* t = find_src_table(src, font_tag("name"));
    if (t == nullptr || t->data.size() < 6) return {};
    const std::uint8_t* d = t->data.data();
    const std::uint16_t record_count = read_be16_at(d + 2);
    const std::uint16_t string_offset = read_be16_at(d + 4);
    const std::size_t record_base = 6;
    if (record_base + static_cast<std::size_t>(record_count) * 12 > t->data.size()) return {};
    if (string_offset > t->data.size()) return {};
    int best_score = -1;
    std::string best;
    for (std::size_t i = 0; i < record_count; ++i) {
        const std::uint8_t* r = d + record_base + i * 12;
        const std::uint16_t platform = read_be16_at(r);
        const std::uint16_t encoding = read_be16_at(r + 2);
        const std::uint16_t language = read_be16_at(r + 4);
        const std::uint16_t name_id = read_be16_at(r + 6);
        const std::uint16_t length = read_be16_at(r + 8);
        const std::uint16_t offset = read_be16_at(r + 10);
        int score = -1;
        if (name_id == 1) {
            score = 1000;
        } else if (name_id == 16) {
            score = 500;
        } else {
            continue;
        }
        bool utf16 = false;
        if (platform == 3 && (encoding == 1 || encoding == 10)) {
            score += 100;
            if (language == 0x0409) score += 50;
            utf16 = true;
        } else if (platform == 0) {
            score += 80;
            utf16 = true;
        } else if (platform == 1 && encoding == 0) {
            score += 60;
            utf16 = false;
        } else {
            continue;
        }
        const std::size_t start = static_cast<std::size_t>(string_offset) + offset;
        if (start + length > t->data.size()) continue;
        std::string value;
        if (utf16) {
            value = decode_utf16be(d + start, length);
        } else {
            value.assign(reinterpret_cast<const char*>(d + start), length);
            for (char& c : value) {
                const unsigned char u = static_cast<unsigned char>(c);
                if (u < 0x20 || u >= 0x7F) c = '_';
            }
            while (!value.empty() && (value.back() == ' ' || value.back() == '_')) value.pop_back();
        }
        if (value.empty()) continue;
        if (score > best_score) {
            best_score = score;
            best = std::move(value);
        }
    }
    return best;
}

const char* mac_glyph_name(std::size_t idx) {
    static const char* const kNames[258] = {
        ".notdef", ".null", "nonmarkingreturn", "space", "exclam", "quotedbl", "numbersign",
        "dollar", "percent", "ampersand", "quotesingle", "parenleft", "parenright", "asterisk",
        "plus", "comma", "hyphen", "period", "slash", "zero", "one", "two", "three", "four",
        "five", "six", "seven", "eight", "nine", "colon", "semicolon", "less", "equal",
        "greater", "question", "at", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K",
        "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
        "bracketleft", "backslash", "bracketright", "asciicircum", "underscore", "grave", "a",
        "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r",
        "s", "t", "u", "v", "w", "x", "y", "z", "braceleft", "bar", "braceright", "asciitilde",
        "Adieresis", "Aring", "Ccedilla", "Eacute", "Ntilde", "Odieresis", "Udieresis",
        "aacute", "agrave", "acircumflex", "adieresis", "atilde", "aring", "ccedilla",
        "eacute", "egrave", "ecircumflex", "edieresis", "iacute", "igrave", "icircumflex",
        "idieresis", "ntilde", "oacute", "ograve", "ocircumflex", "odieresis", "otilde",
        "uacute", "ugrave", "ucircumflex", "udieresis", "dagger", "degree", "cent", "sterling",
        "section", "bullet", "paragraph", "germandbls", "registered", "copyright", "trademark",
        "acute", "dieresis", "notequal", "AE", "Oslash", "infinity", "plusminus", "lessequal",
        "greaterequal", "yen", "mu", "partialdiff", "summation", "product", "pi", "integral",
        "ordfeminine", "ordmasculine", "Omega", "ae", "oslash", "questiondown", "exclamdown",
        "logicalnot", "radical", "florin", "approxequal", "Delta", "guillemotleft",
        "guillemotright", "ellipsis", "nonbreakingspace", "Agrave", "Atilde", "Otilde", "OE",
        "oe", "endash", "emdash", "quotedblleft", "quotedblright", "quoteleft", "quoteright",
        "divide", "lozenge", "ydieresis", "Ydieresis", "fraction", "currency", "guilsinglleft",
        "guilsinglright", "fi", "fl", "daggerdbl", "periodcentered", "quotesinglbase",
        "quotedblbase", "perthousand", "Acircumflex", "Ecircumflex", "Aacute", "Edieresis",
        "Egrave", "Iacute", "Icircumflex", "Idieresis", "Igrave", "Oacute", "Ocircumflex",
        "apple", "Ograve", "Uacute", "Ucircumflex", "Ugrave", "dotlessi", "circumflex", "tilde",
        "macron", "breve", "dotaccent", "ring", "cedilla", "hungarumlaut", "ogonek", "caron",
        "Lslash", "lslash", "Scaron", "scaron", "Zcaron", "zcaron", "brokenbar", "Eth", "eth",
        "Yacute", "yacute", "Thorn", "thorn", "minus", "multiply", "onesuperior", "twosuperior",
        "threesuperior", "onehalf", "onequarter", "threequarters", "franc", "Gbreve", "gbreve",
        "Idotaccent", "Scedilla", "scedilla", "Cacute", "cacute", "Ccaron", "ccaron", "dcroat"};
    if (idx >= 258) return "";
    return kNames[idx];
}

// post format 2 自定义字形名；无 post/format 3 或损坏时返回空的名字表。
std::vector<std::string> read_post_glyph_names(const std::vector<SfntTable>& src,
                                               std::size_t count) {
    std::vector<std::string> names(count);
    const SfntTable* t = find_src_table(src, font_tag("post"));
    if (t == nullptr || t->data.size() < 34) return names;
    const std::uint8_t* d = t->data.data();
    if (read_be32(d) != 0x00020000u) return names;
    const std::size_t num = read_be16_at(d + 32);
    if (34 + num * 2 > t->data.size()) return names;
    std::vector<std::string> custom;
    std::size_t p = 34 + num * 2;
    while (p < t->data.size()) {
        const std::size_t len = d[p++];
        if (p + len > t->data.size()) break;
        std::string s(reinterpret_cast<const char*>(d + p), len);
        p += len;
        for (char& c : s) {
            const unsigned char u = static_cast<unsigned char>(c);
            const bool bad = u <= 0x20 || u >= 0x7F || c == '(' || c == ')' || c == '/' ||
                             c == '%' || c == '<' || c == '>' || c == '[' || c == ']' ||
                             c == '{' || c == '}';
            if (bad) c = '_';
        }
        custom.push_back(std::move(s));
    }
    const std::size_t limit = std::min(count, num);
    for (std::size_t g = 0; g < limit; ++g) {
        const std::size_t idx = read_be16_at(d + 34 + g * 2);
        if (idx < 258) {
            names[g] = mac_glyph_name(idx);
        } else if (idx - 258 < custom.size()) {
            names[g] = custom[idx - 258];
        }
    }
    return names;
}

}  // namespace

Status convert_font_to_ufo(const std::uint8_t* data, std::size_t size,
                           const std::filesystem::path& directory, const ConvertRequest& request,
                           ConvertReport* report) noexcept {
    try {
        ConvertReport local;
        ConvertReport& rep = report != nullptr ? *report : local;
        rep = ConvertReport{};
        if (data == nullptr || size < 4) return ErrorCode::Unsupported;
        const std::uint32_t magic = read_be32(data);
        std::vector<std::uint8_t> unpacked;
        const std::uint8_t* base = data;
        std::size_t base_size = size;
        if (magic == font_tag("wOFF")) {
            auto r = parse::detail::unwoff(data, size);
            if (!r) return r.error();
            unpacked = std::move(*r);
            base = unpacked.data();
            base_size = unpacked.size();
            rep.source_format = "WOFF";
        } else if (magic == font_tag("wOF2")) {
            auto r = parse::detail::unwoff2(data, size);
            if (!r) return r.error();
            unpacked = std::move(*r);
            base = unpacked.data();
            base_size = unpacked.size();
            rep.source_format = "WOFF2";
        } else if (magic == font_tag("ttcf")) {
            rep.source_format = "TTC";
        } else if (!(magic == 0x00010000u || magic == font_tag("true") ||
                     magic == font_tag("OTTO"))) {
            return ErrorCode::Unsupported;
        }

        auto tables_res = read_tables(base, base_size, request.face_index);
        if (!tables_res) return tables_res.error();
        const std::vector<SfntTable> src = std::move(*tables_res);
        auto reader_res = parse::detail::SfntReader::open(base, base_size, request.face_index);
        if (!reader_res) return reader_res.error();
        const parse::detail::SfntReader& reader = *reader_res;
        const std::uint32_t flavor = reader.flavor();
        const bool is_otto = flavor == font_tag("OTTO");
        if (!is_otto && flavor != 0x00010000u && flavor != font_tag("true")) {
            return ErrorCode::Unsupported;
        }
        if (rep.source_format.empty()) {
            rep.source_format = is_otto ? "OpenType-CFF" : "TrueType";
        }

        const bool has_glyf = find_src_table(src, font_tag("glyf")) != nullptr &&
                              find_src_table(src, font_tag("loca")) != nullptr;
        const bool has_cff2 = find_src_table(src, font_tag("CFF2")) != nullptr;
        const bool has_cff = find_src_table(src, font_tag("CFF ")) != nullptr;
        int outline = 0;  // 0=none 1=TrueType 2=CFF1 3=CFF2
        if (is_otto) {
            outline = has_cff2 ? 3 : (has_cff ? 2 : 0);
        } else {
            outline = has_glyf ? 1 : 0;
        }
        if (outline == 0) return ErrorCode::Unsupported;

        const std::uint16_t n = reader.glyph_count();
        if (n == 0) return ErrorCode::ParseError;
        std::vector<GlyphCurve> curves;
        curves.reserve(n);
        if (outline == 1) {
            auto ttf_res = parse::TtfFont::load(base, base_size, request.face_index);
            if (!ttf_res) return ttf_res.error();
            for (std::uint16_t g = 0; g < n; ++g) {
                auto cr = ttf_res->glyph_curve_by_id(g);
                if (!cr) return cr.error();
                curves.push_back(std::move(*cr));
            }
        } else {
            parse::detail::CffBackend backend(reader);
            if (!backend.valid()) {
                const ErrorCode ec = backend.last_error();
                return ec == ErrorCode::Ok ? ErrorCode::ParseError : ec;
            }
            for (std::uint16_t g = 0; g < n; ++g) {
                auto cr = backend.outline_curve(g);
                if (!cr) return cr.error();
                curves.push_back(std::move(*cr));
            }
        }

        // 字体度量：度量以 em 归一化存储，乘回 upem 得字体单位。
        const double upem = reader.units_per_em() > 0.0 ? reader.units_per_em() : 1000.0;
        const parse::TtfMetrics m = reader.metrics();
        double ascender = m.ascent * upem;
        double descender = m.descent * upem;
        if (!std::isfinite(ascender) || !std::isfinite(descender) ||
            (ascender == 0.0 && descender == 0.0)) {
            ascender = 0.8 * upem;
            descender = -0.2 * upem;
        }

        // 码点反向映射（支持一个字形对多码点）。
        std::vector<std::vector<char32_t>> unicodes(n);
        for (const auto& [cp, gid] : reader.cmap_map()) {
            if (gid < n && cp <= 0x10FFFFu) {
                unicodes[gid].push_back(static_cast<char32_t>(cp));
            }
        }
        for (std::vector<char32_t>& list : unicodes) {
            std::sort(list.begin(), list.end());
            list.erase(std::unique(list.begin(), list.end()), list.end());
        }

        // 字形名：post v2 名字优先，其次 uniXXXX / uXXXXX，再次 glyphNNNNN。
        std::vector<std::string> post_names = read_post_glyph_names(src, n);
        std::vector<UfoGlyphData> glyphs;
        glyphs.reserve(n);
        std::unordered_set<std::string> used_names;
        for (std::uint16_t g = 0; g < n; ++g) {
            std::string name;
            if (g == 0) {
                name = ".notdef";
            } else if (g < post_names.size() && !post_names[g].empty()) {
                name = post_names[g];
            } else if (!unicodes[g].empty()) {
                char buf[16];
                const char32_t cp = unicodes[g].front();
                if (cp <= 0xFFFFu) {
                    std::snprintf(buf, sizeof(buf), "uni%04X", static_cast<unsigned>(cp));
                } else {
                    std::snprintf(buf, sizeof(buf), "u%05X", static_cast<unsigned>(cp));
                }
                name = buf;
            } else {
                char buf[16];
                std::snprintf(buf, sizeof(buf), "glyph%05u", static_cast<unsigned>(g));
                name = buf;
            }
            const std::string base_name = name;
            int suffix = 1;
            while (!used_names.insert(name).second) {
                name = base_name + "." + std::to_string(suffix++);
            }
            UfoGlyphData gd;
            gd.name = std::move(name);
            gd.unicodes = std::move(unicodes[g]);
            gd.advance = static_cast<double>(reader.advance_units(g));
            gd.outline = std::move(curves[g]);
            glyphs.push_back(std::move(gd));
        }

        UfoFontInfo info;
        info.units_per_em = upem;
        info.ascender = ascender;
        info.descender = descender;
        const std::string family = read_family_name(src);
        info.family_name = family.empty() ? "Converted" : family;
        info.format_version = 3;
        rep.target_format = "UFO";

        const Status st = write_ufo(directory, info, glyphs);
        if (st != ErrorCode::Ok) return st;
        return ErrorCode::Ok;
    } catch (...) {
        return ErrorCode::ParseError;
    }
}

}  // namespace termchart::font::transform
