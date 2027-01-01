// sfnt_builders.cpp —— L06 字体写侧内部共享构建件实现（P6 从 font_convert 抽出）
//
// 唯一的 glyf/CFF/伴生表编码实现；font_convert 与 P6 各模块共用。
// 逐函数行为与抽取前 font_convert.cpp 完全一致（既有 transform 测试锁定）。
#include "src/font/transform/sfnt_builders.hpp"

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
using parse::CurveContour;
using parse::CurveSegment;
using parse::CurveSegmentKind;
using parse::GlyphCurve;

// ---------------------------------------------------------------------------
// 曲线换算：三次 → 二次（递归细分），二次 → 三次（精确）
// ---------------------------------------------------------------------------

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

std::vector<std::uint8_t> encode_simple_glyph(const std::vector<GContour>& contours,
                                              const std::vector<std::uint8_t>& instructions) {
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
    put16(out, static_cast<std::uint32_t>(instructions.size() & 0xFFFFu));
    out.insert(out.end(), instructions.begin(), instructions.end());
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

std::vector<std::uint8_t> to_utf16be_strict(std::string_view utf8, bool& ok) {
    ok = true;
    std::vector<std::uint8_t> out;
    out.reserve(utf8.size() * 2);
    const auto push_cp = [&out](char32_t cp) {
        if (cp >= 0x10000u) {
            const char32_t v = cp - 0x10000u;
            const char32_t hi = 0xD800u + (v >> 10);
            const char32_t lo = 0xDC00u + (v & 0x3FFu);
            out.push_back(static_cast<std::uint8_t>((hi >> 8) & 0xFFu));
            out.push_back(static_cast<std::uint8_t>(hi & 0xFFu));
            out.push_back(static_cast<std::uint8_t>((lo >> 8) & 0xFFu));
            out.push_back(static_cast<std::uint8_t>(lo & 0xFFu));
        } else {
            out.push_back(static_cast<std::uint8_t>((cp >> 8) & 0xFFu));
            out.push_back(static_cast<std::uint8_t>(cp & 0xFFu));
        }
    };
    std::size_t i = 0;
    while (i < utf8.size()) {
        const unsigned char c = static_cast<unsigned char>(utf8[i]);
        std::size_t len = 0;
        char32_t cp = 0;
        if (c < 0x80u) {
            len = 1;
            cp = c;
        } else if ((c & 0xE0u) == 0xC0u) {
            len = 2;
            cp = c & 0x1Fu;
        } else if ((c & 0xF0u) == 0xE0u) {
            len = 3;
            cp = c & 0x0Fu;
        } else if ((c & 0xF8u) == 0xF0u) {
            len = 4;
            cp = c & 0x07u;
        } else {
            ok = false;
            return out;
        }
        if (i + len > utf8.size()) {
            ok = false;
            return out;
        }
        for (std::size_t k = 1; k < len; ++k) {
            const unsigned char cc = static_cast<unsigned char>(utf8[i + k]);
            if ((cc & 0xC0u) != 0x80u) {
                ok = false;
                return out;
            }
            cp = (cp << 6) | (cc & 0x3Fu);
        }
        if ((len == 2 && cp < 0x80u) || (len == 3 && cp < 0x800u) ||
            (len == 4 && cp < 0x10000u) || cp > 0x10FFFFu ||
            (cp >= 0xD800u && cp <= 0xDFFFu)) {
            ok = false;
            return out;
        }
        push_cp(cp);
        i += len;
    }
    return out;
}

std::string from_utf16be(const std::uint8_t* data, std::size_t len, bool& ok) {
    ok = true;
    std::string out;
    out.reserve(len);
    if ((len & 1u) != 0) {
        ok = false;
        return out;
    }
    const auto push_utf8 = [&out](char32_t cp) {
        if (cp < 0x80u) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800u) {
            out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else if (cp < 0x10000u) {
            out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        }
    };
    for (std::size_t i = 0; i + 1 < len; i += 2) {
        const char32_t u = (static_cast<char32_t>(data[i]) << 8) | data[i + 1];
        if (u >= 0xD800u && u <= 0xDBFFu) {
            if (i + 3 >= len) {
                ok = false;
                return out;
            }
            const char32_t lo = (static_cast<char32_t>(data[i + 2]) << 8) | data[i + 3];
            if (lo < 0xDC00u || lo > 0xDFFFu) {
                ok = false;
                return out;
            }
            push_utf8(0x10000u + ((u - 0xD800u) << 10) + (lo - 0xDC00u));
            i += 2;
        } else if (u >= 0xDC00u && u <= 0xDFFFu) {
            ok = false;
            return out;
        } else {
            push_utf8(u);
        }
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

std::vector<std::uint8_t> encode_cmap_format4(
    const std::vector<std::pair<std::uint32_t, std::uint16_t>>& pairs) {
    std::vector<std::uint8_t> sub;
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
    return sub;
}

std::vector<std::uint8_t> encode_cmap_format12(
    const std::vector<std::pair<std::uint32_t, std::uint16_t>>& pairs) {
    std::vector<std::uint8_t> sub;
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
    return sub;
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
        sub = encode_cmap_format12(pairs);
    } else {
        sub = encode_cmap_format4(pairs);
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

// ---------------------------------------------------------------------------
// glyf/loca 打包（TrueType 输出）
// ---------------------------------------------------------------------------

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

}  // namespace termchart::font::transform::detail
