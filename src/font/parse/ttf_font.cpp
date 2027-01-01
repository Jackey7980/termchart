// ttf_font.cpp —— 自主 TTF 解析实现（sfnt / cmap / loca / glyf / hmtx / hhea）
//
// sfnt 全大端。load 时整份数据拷进 Impl，各表指针直接指进去（调用方释放原
// 缓冲无影响）。所有读取做边界检查：畸形字体返回 ParseError，不越界读。
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "termchart/math/interpolate/interpolate.hpp"  // 二次贝塞尔求值（与 canvas/Path 共用唯一真源）
#include "src/font/parse/glyph_rasterizer.hpp"
#include "src/font/parse/variation_font.hpp"
#include "src/font/parse/sfnt_reader.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::font::parse {
namespace {

// ── 大端读取 ────────────────────────────────────────────────────────────────
std::uint16_t u16at(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}
std::int16_t i16at(const std::uint8_t* p) noexcept {
    return static_cast<std::int16_t>(u16at(p));
}
std::uint32_t u32at(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

// 像素空间二维点（y 向下为正）。解析阶段为字体单位（y 向上），光栅化前翻转。
struct Vec2 {
    double x = 0.0;
    double y = 0.0;
};

// 标准化轮廓：闭合二次贝塞尔序列。on_off = [on, ctrl, on, ctrl, on, ...]，
// 长度奇数；每 (ctrl[i], on[i+1]) 相对 on[i-1] 组成一段二次曲线。
struct Contour {
    std::vector<Vec2> on_off;
};

// ── cmap ────────────────────────────────────────────────────────────────────
using Cmap = std::unordered_map<char32_t, std::uint16_t>;

bool parse_cmap4(const std::uint8_t* p, std::size_t len, Cmap& out) noexcept {
    if (len < 16) {
        return false;
    }
    const std::uint16_t seg_x2 = u16at(p + 6);
    if (seg_x2 == 0 || seg_x2 % 2 != 0) {
        return false;
    }
    const std::size_t seg_count = seg_x2 / 2;
    if (16 + static_cast<std::size_t>(seg_x2) * 4 > len) {
        return false;
    }
    const std::uint8_t* end_codes = p + 14;
    const std::uint8_t* start_codes = end_codes + seg_x2 + 2;
    const std::uint8_t* id_deltas = start_codes + seg_x2;
    const std::uint8_t* id_range_offsets = id_deltas + seg_x2;
    for (std::size_t s = 0; s < seg_count; ++s) {
        const std::uint32_t start = u16at(start_codes + s * 2);
        const std::uint32_t end = u16at(end_codes + s * 2);
        const std::int32_t delta = i16at(id_deltas + s * 2);
        const std::uint16_t range_offset = u16at(id_range_offsets + s * 2);
        if (start > end) {
            return false;
        }
        for (std::uint32_t c = start; c <= end; ++c) {
            std::uint32_t glyph = 0;
            if (range_offset == 0) {
                glyph = (c + static_cast<std::uint32_t>(delta)) & 0xFFFFu;
            } else {
                // 字槽地址 = &idRangeOffset[s] + range_offset + 2*(c - start)。
                const std::size_t slot = static_cast<std::size_t>(range_offset) / 2 +
                                         (c - start) + s;
                const std::size_t byte =
                    static_cast<std::size_t>(id_range_offsets - p) + slot * 2;
                if (byte + 2 > len) {
                    return false;
                }
                glyph = u16at(p + byte);
                if (glyph != 0) {
                    glyph = (glyph + static_cast<std::uint32_t>(delta)) & 0xFFFFu;
                }
            }
            if (glyph != 0) {
                out[static_cast<char32_t>(c)] = static_cast<std::uint16_t>(glyph);
            }
        }
    }
    return true;
}

bool parse_cmap12(const std::uint8_t* p, std::size_t len, Cmap& out) noexcept {
    if (len < 16) {
        return false;
    }
    const std::uint32_t n_groups = u32at(p + 12);
    if (16 + static_cast<std::uint64_t>(n_groups) * 12 > len) {
        return false;
    }
    for (std::uint32_t g = 0; g < n_groups; ++g) {
        const std::uint8_t* e = p + 16 + static_cast<std::uint64_t>(g) * 12;
        const std::uint32_t start = u32at(e);
        const std::uint32_t end = u32at(e + 4);
        const std::uint32_t start_glyph = u32at(e + 8);
        if (start > end) {
            return false;
        }
        for (std::uint64_t c = start; c <= end; ++c) {
            const std::uint64_t glyph = static_cast<std::uint64_t>(start_glyph) + (c - start);
            if (glyph > 0xFFFFu) {
                break;
            }
            if (glyph != 0) {
                out[static_cast<char32_t>(c)] = static_cast<std::uint16_t>(glyph);
            }
        }
    }
    return true;
}

bool parse_cmap0(const std::uint8_t* p, std::size_t len, Cmap& out) noexcept {
    if (len < 262 || u16at(p) != 0) {
        return false;
    }
    const std::uint16_t table_len = u16at(p + 2);
    if (table_len > len || table_len < 262) {
        return false;
    }
    for (std::uint32_t c = 0; c < 256; ++c) {
        const std::uint8_t glyph = p[6 + c];
        if (glyph != 0) {
            out[static_cast<char32_t>(c)] = glyph;
        }
    }
    return true;
}

bool parse_cmap6(const std::uint8_t* p, std::size_t len, Cmap& out) noexcept {
    if (len < 10 || u16at(p) != 6) {
        return false;
    }
    const std::uint16_t table_len = u16at(p + 2);
    const std::uint16_t first = u16at(p + 6);
    const std::uint16_t count = u16at(p + 8);
    if (table_len > len || table_len < 10 + 2ULL * count) {
        return false;
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint16_t glyph = u16at(p + 10 + 2 * i);
        if (glyph != 0) {
            out[static_cast<char32_t>(first + i)] = glyph;
        }
    }
    return true;
}

bool parse_cmap13(const std::uint8_t* p, std::size_t len, Cmap& out) noexcept {
    if (len < 16) {
        return false;
    }
    const std::uint32_t n_groups = u32at(p + 12);
    if (16 + static_cast<std::uint64_t>(n_groups) * 12 > len) {
        return false;
    }
    for (std::uint32_t g = 0; g < n_groups; ++g) {
        const std::uint8_t* e = p + 16 + static_cast<std::uint64_t>(g) * 12;
        const std::uint32_t start = u32at(e);
        const std::uint32_t end = u32at(e + 4);
        const std::uint32_t glyph = u32at(e + 8);
        if (start > end) {
            return false;
        }
        if (glyph > 0xFFFFu) {
            continue;
        }
        for (std::uint64_t c = start; c <= end; ++c) {
            if (glyph != 0) {
                out[static_cast<char32_t>(c)] = static_cast<std::uint16_t>(glyph);
            }
        }
    }
    return true;
}

// 子表选择：(3,10) > (3,1) > (0,x) > 任意 format 12/13 > 任意 format 4/6 > 任意 format 0。
bool parse_cmap_table(const std::uint8_t* p, std::size_t len, Cmap& out) noexcept {
    if (len < 4) {
        return false;
    }
    const std::uint16_t count = u16at(p + 2);
    if (4 + static_cast<std::size_t>(count) * 8 > len) {
        return false;
    }
    std::int32_t best_score = -1;
    std::uint32_t best_off = 0;
    std::uint16_t best_fmt = 0;
    struct Fallback {
        std::int32_t present = -1;
        std::uint32_t off = 0;
        std::uint16_t fmt = 0;
    };
    auto init_fallback = [](Fallback& f, std::uint16_t format, std::uint32_t offset) {
        if (f.present < 0) {
            f.present = 1;
            f.off = offset;
            f.fmt = format;
        }
    };
    Fallback any12;
    Fallback any4;
    Fallback any6;
    Fallback any0;
    auto parse_fmt = [&out](std::uint16_t fmt, const std::uint8_t* sub, std::size_t sub_len) {
        switch (fmt) {
            case 12: return parse_cmap12(sub, sub_len, out);
            case 13: return parse_cmap13(sub, sub_len, out);
            case 4: return parse_cmap4(sub, sub_len, out);
            case 6: return parse_cmap6(sub, sub_len, out);
            case 0: return parse_cmap0(sub, sub_len, out);
            default: return false;
        }
    };
    for (std::uint16_t i = 0; i < count; ++i) {
        const std::uint8_t* rec = p + 4 + static_cast<std::size_t>(i) * 8;
        const std::uint16_t platform = u16at(rec);
        const std::uint16_t encoding = u16at(rec + 2);
        const std::uint32_t offset = u32at(rec + 4);
        if (static_cast<std::uint64_t>(offset) + 2 > len) {
            continue;
        }
        const std::uint16_t format = u16at(p + offset);
        std::int32_t score = -1;
        if (platform == 3 && encoding == 10) {
            score = 4;
        } else if (platform == 3 && encoding == 1) {
            score = 3;
        } else if (platform == 0) {
            score = 2;
        }
        if (format == 12 || format == 13) {
            init_fallback(any12, format, offset);
            if (score > best_score) {
                best_score = score;
                best_off = offset;
                best_fmt = format;
            }
        } else if (format == 4 || format == 6) {
            init_fallback(any4, format, offset);
            if (score > best_score) {
                best_score = score;
                best_off = offset;
                best_fmt = format;
            }
        } else if (format == 0) {
            init_fallback(any0, format, offset);
            if (score > best_score) {
                best_score = score;
                best_off = offset;
                best_fmt = format;
            }
        }
    }
    if (best_score >= 0) {
        return parse_fmt(best_fmt, p + best_off, len - best_off);
    }
    for (const Fallback* f : {&any12, &any4, &any6, &any0}) {
        if (f->present >= 0 && parse_fmt(f->fmt, p + f->off, len - f->off)) {
            return true;
        }
    }
    return false;
}

// ── glyf：简单轮廓 ───────────────────────────────────────────────────────────
// 解析到"标准二次贝塞尔序列"（隐中点补齐）。cursor 前进到轮廓数据末尾。
bool load_simple_glyph(const std::uint8_t* p, std::size_t len, std::size_t& cursor,
                       std::vector<Contour>& out, std::uint16_t glyph_index,
                       const detail::VariationStore* variation,
                       std::vector<Vec2>* raw_points = nullptr) noexcept {
    if (cursor + 10 > len) {
        return false;
    }
    const std::int16_t num_contours = i16at(p + cursor);
    if (num_contours < 0) {
        return false;  // 复合轮廓不走这里
    }
    const auto nc = static_cast<std::size_t>(num_contours);
    if (nc == 0) {
        cursor += 10;
        return true;  // 空轮廓（SPACE / .notdef 常见）
    }
    const std::size_t end_pts_begin = cursor + 10;
    if (end_pts_begin + nc * 2 + 2 > len) {
        return false;
    }
    const std::uint32_t total =
        static_cast<std::uint32_t>(u16at(p + end_pts_begin + (nc - 1) * 2)) + 1;
    if (total == 0 || total > 65535u) {
        return false;
    }
    const std::uint16_t instr_len = u16at(p + end_pts_begin + nc * 2);
    std::size_t i = end_pts_begin + nc * 2 + 2 + instr_len;
    if (i > len) {
        return false;
    }
    // flags（含 REPEAT 展开）；i 随后前移到坐标区起点。
    std::vector<std::uint8_t> flags;
    flags.reserve(total);
    while (flags.size() < total) {
        if (i >= len) {
            return false;
        }
        const std::uint8_t f = p[i++];
        flags.push_back(f);
        if ((f & 0x08u) != 0) {  // REPEAT
            if (i >= len) {
                return false;
            }
            const std::uint8_t rep = p[i++];
            for (std::uint16_t r = 0; r < rep && flags.size() < total; ++r) {
                flags.push_back(f);
            }
        }
    }
    if (flags.size() != total) {
        return false;
    }
    std::vector<std::int32_t> xs(total, 0);
    std::vector<std::int32_t> ys(total, 0);
    std::int32_t x = 0;
    for (std::uint32_t k = 0; k < total; ++k) {
        const std::uint8_t f = flags[k];
        if ((f & 0x02u) != 0) {  // x 短向量
            if (i >= len) {
                return false;
            }
            const int dx = p[i++];
            x += (f & 0x10u) != 0 ? dx : -dx;
        } else if ((f & 0x10u) == 0) {  // x 长向量（2 字节）
            if (i + 2 > len) {
                return false;
            }
            x += i16at(p + i);
            i += 2;
        }
        xs[k] = x;
    }
    std::int32_t y = 0;
    for (std::uint32_t k = 0; k < total; ++k) {
        const std::uint8_t f = flags[k];
        if ((f & 0x04u) != 0) {  // y 短向量
            if (i >= len) {
                return false;
            }
            const int dy = p[i++];
            y += (f & 0x20u) != 0 ? dy : -dy;
        } else if ((f & 0x20u) == 0) {  // y 长向量（2 字节）
            if (i + 2 > len) {
                return false;
            }
            y += i16at(p + i);
            i += 2;
        }
        ys[k] = y;
    }
    cursor = i;

    // gvar 的点号指向原始 glyf 点；必须在 on/off 展开之前施加增量。
    if (variation != nullptr && variation->variable()) {
        std::vector<detail::VarPoint> points(total);
        for (std::size_t k = 0; k < total; ++k) {
            points[k] = {static_cast<double>(xs[k]), static_cast<double>(ys[k])};
        }
        std::vector<std::size_t> contour_ends;
        for (std::size_t c = 0; c < nc; ++c) {
            const std::size_t end = u16at(p + end_pts_begin + c * 2);
            if (end >= total) {
                return false;
            }
            contour_ends.push_back(end);
        }
        if (!variation->apply_gvar(glyph_index, points, contour_ends)) {
            return false;
        }
        for (std::size_t k = 0; k < total; ++k) {
            xs[k] = static_cast<std::int32_t>(points[k].x + (points[k].x >= 0 ? 0.5 : -0.5));
            ys[k] = static_cast<std::int32_t>(points[k].y + (points[k].y >= 0 ? 0.5 : -0.5));
        }
    }

    // 原始点列（供复合分量点匹配使用）：按 glyf 存储顺序，含 off-curve 点，
    // 已施加 gvar 增量；坐标在该字形自身坐标系。
    if (raw_points != nullptr) {
        raw_points->clear();
        raw_points->reserve(total);
        for (std::size_t k = 0; k < total; ++k) {
            raw_points->push_back({static_cast<double>(xs[k]), static_cast<double>(ys[k])});
        }
    }

    std::size_t begin = 0;
    for (std::size_t c = 0; c < nc; ++c) {
        const std::size_t end = static_cast<std::size_t>(u16at(p + end_pts_begin + c * 2));
        if (end + 1 < begin || end + 1 > total) {
            return false;
        }
        const std::size_t n = end + 1 - begin;
        const std::size_t base = begin;
        const auto on = [&](std::size_t k) { return (flags[base + k % n] & 0x01u) != 0; };
        const auto px = [&](std::size_t k) { return static_cast<double>(xs[base + k % n]); };
        const auto py = [&](std::size_t k) { return static_cast<double>(ys[base + k % n]); };

        // 起点取 on 点（首/末都 off 时取二者隐中点）。
        // 之后从起点顺时针走"候选点"游标：候选是 on → 直线段；是 off → 以它为
        // 控制点、终点取下一 on 点或两个 off 间的隐中点；游标绕回起点即收。
        // 注：连续 on 点也必须成段——纯直线轮廓（方形、.notdef 框）全靠它。
        Vec2 start{};
        std::size_t start_c = 0;
        if (on(0)) {
            start = {px(0), py(0)};
            start_c = 1;
        } else if (on(n - 1)) {
            start = {px(n - 1), py(n - 1)};
            start_c = 0;
        } else {
            start = {(px(n - 1) + px(0)) / 2.0, (py(n - 1) + py(0)) / 2.0};
            start_c = 0;
        }
        Contour contour;
        contour.on_off.push_back(start);
        Vec2 prev_on = start;
        std::size_t walk = start_c;
        for (std::size_t guard = 0; guard <= n; ++guard) {
            const std::size_t j = walk % n;
            if (j == start_c && guard > 0) {
                break;  // 绕回起点候选：轮廓闭合
            }
            if (on(j)) {
                contour.on_off.push_back({px(j), py(j)});  // 退化二次曲线 = 直线
                contour.on_off.push_back({px(j), py(j)});
                prev_on = {px(j), py(j)};
                ++walk;
                continue;
            }
            const std::size_t k = (j + 1) % n;
            Vec2 segment_end{};
            if (on(k)) {
                segment_end = {px(k), py(k)};
            } else {
                segment_end = {(px(j) + px(k)) / 2.0, (py(j) + py(k)) / 2.0};
            }
            contour.on_off.push_back({px(j), py(j)});  // 控制点
            contour.on_off.push_back(segment_end);     // 终点
            prev_on = segment_end;
            walk = on(k) ? k + 1 : k;  // off(k) 留作下一段控制点
        }
        (void)prev_on;
        // 单点/两点轮廓画不出东西（至少需要一段）。
        if (contour.on_off.size() >= 3) {
            out.push_back(std::move(contour));
        }
        begin = end + 1;
    }
    return true;
}

// 分量变换叠加：子轮廓经 (a b; c d) 线性变换 + (dx, dy) 平移后并入 out。
void append_transformed(const std::vector<Contour>& child, double dx, double dy, double a,
                        double b, double c, double d, std::vector<Contour>& out) noexcept {
    for (const Contour& contour : child) {
        Contour moved;
        moved.on_off.reserve(contour.on_off.size());
        for (const Vec2& v : contour.on_off) {
            moved.on_off.push_back({a * v.x + c * v.y + dx, b * v.x + d * v.y + dy});
        }
        out.push_back(std::move(moved));
    }
}

// 复合字形单个分量。ARGS_ARE_XY_VALUES 置位时用 dx/dy（已含符号）；
// 未置位时为点匹配：point_arg1 指父字形（此前已叠加的分量点集）点号，
// point_arg2 指子字形原始点号（均按 glyf 存储点序，含 off-curve 点）。
struct CompositeComponent {
    std::uint16_t child_index = 0;
    std::uint16_t flags = 0;
    bool xy_values = false;
    double dx = 0.0;
    double dy = 0.0;
    std::uint16_t point_arg1 = 0;
    std::uint16_t point_arg2 = 0;
    double m00 = 1.0;
    double m01 = 0.0;
    double m10 = 0.0;
    double m11 = 1.0;
};

// 解析复合字形分量表（glyf_start 指向字形数据起点；跳过 10 字节头）。
bool parse_composite_components(const std::uint8_t* glyf, std::size_t glyf_len,
                                std::size_t glyf_start,
                                std::vector<CompositeComponent>& out) noexcept {
    out.clear();
    std::size_t cursor = glyf_start + 10;
    for (int guard = 0; guard < 512; ++guard) {
        if (cursor + 4 > glyf_len) {
            return false;
        }
        CompositeComponent comp;
        comp.flags = u16at(glyf + cursor);
        comp.child_index = u16at(glyf + cursor + 2);
        cursor += 4;
        const bool xy = (comp.flags & 0x0002u) != 0;         // ARGS_ARE_XY_VALUES
        const bool long_args = (comp.flags & 0x0001u) != 0;  // ARG_1_AND_2_ARE_WORDS
        comp.xy_values = xy;
        if (long_args) {
            if (cursor + 4 > glyf_len) {
                return false;
            }
            if (xy) {
                comp.dx = static_cast<double>(i16at(glyf + cursor));
                comp.dy = static_cast<double>(i16at(glyf + cursor + 2));
            } else {
                comp.point_arg1 = u16at(glyf + cursor);
                comp.point_arg2 = u16at(glyf + cursor + 2);
            }
            cursor += 4;
        } else {
            if (cursor + 2 > glyf_len) {
                return false;
            }
            if (xy) {
                comp.dx = static_cast<double>(static_cast<std::int8_t>(glyf[cursor]));
                comp.dy = static_cast<double>(static_cast<std::int8_t>(glyf[cursor + 1]));
            } else {
                comp.point_arg1 = static_cast<std::uint16_t>(glyf[cursor]);
                comp.point_arg2 = static_cast<std::uint16_t>(glyf[cursor + 1]);
            }
            cursor += 2;
        }
        if ((comp.flags & 0x0008u) != 0) {  // WE_HAVE_A_SCALE
            if (cursor + 2 > glyf_len) {
                return false;
            }
            const double s = static_cast<double>(i16at(glyf + cursor)) / 16384.0;
            cursor += 2;
            comp.m00 = comp.m11 = s;
        } else if ((comp.flags & 0x0040u) != 0) {  // X_AND_Y_SCALE
            if (cursor + 4 > glyf_len) {
                return false;
            }
            comp.m00 = static_cast<double>(i16at(glyf + cursor)) / 16384.0;
            comp.m11 = static_cast<double>(i16at(glyf + cursor + 2)) / 16384.0;
            cursor += 4;
        } else if ((comp.flags & 0x0080u) != 0) {  // TWO_BY_TWO
            if (cursor + 8 > glyf_len) {
                return false;
            }
            comp.m00 = static_cast<double>(i16at(glyf + cursor)) / 16384.0;
            comp.m01 = static_cast<double>(i16at(glyf + cursor + 2)) / 16384.0;
            comp.m10 = static_cast<double>(i16at(glyf + cursor + 4)) / 16384.0;
            comp.m11 = static_cast<double>(i16at(glyf + cursor + 6)) / 16384.0;
            cursor += 8;
        }
        out.push_back(comp);
        if ((comp.flags & 0x0020u) == 0) {  // MORE_COMPONENTS 清零即收尾
            break;
        }
    }
    return true;
}

}  // namespace

}  // namespace termchart::font::parse

namespace termchart::font::parse {

// ── Impl ────────────────────────────────────────────────────────────────────
struct TtfFont::Impl {
    std::vector<std::uint8_t> data;
    std::uint32_t sfnt_base = 0;
    std::unordered_map<std::uint32_t, std::pair<std::uint32_t, std::uint32_t>> tables;
    Cmap cmap;
    std::vector<std::uint16_t> advances;  // hmtx（按 numGlyphs 补齐后）
    double units_per_em = 1000.0;
    double ascent = 0.0;
    double descent = 0.0;
    double line_gap = 0.0;
    std::uint16_t num_glyphs = 0;
    bool loca_long = false;
    std::unordered_map<std::uint64_t, TtfGlyph> cache;
    std::unique_ptr<detail::VariationStore> variation{};

    // 取表体指针（越界声明返回 nullptr）；length 出参。
    [[nodiscard]] const std::uint8_t* table_ptr(std::uint32_t tag, std::uint32_t& length)
        const noexcept {
        const auto it = tables.find(tag);
        if (it == tables.end()) {
            return nullptr;
        }
        const std::uint64_t begin = static_cast<std::uint64_t>(sfnt_base) + it->second.first;
        const std::uint64_t end = begin + it->second.second;
        if (begin > data.size() || end > data.size()) {
            return nullptr;
        }
        length = it->second.second;
        return data.data() + begin;
    }

    // 进程内唯一标识：上层字形缓存的键，字体实例换了旧缓存必须失效。
    std::uint64_t id = 0;

    [[nodiscard]] double scale(double pixel_size) const noexcept {
        if (pixel_size <= 0.0 || units_per_em <= 0.0) {
            return 0.0;
        }
        return pixel_size / units_per_em;
    }

    [[nodiscard]] std::uint16_t glyph_for(char32_t cp) const noexcept {
        const auto it = cmap.find(cp);
        return it != cmap.end() ? it->second : static_cast<std::uint16_t>(0);
    }

    // 0.25px 量化：更细的尺寸差对渲染无意义，纯省 cache。
    [[nodiscard]] static std::uint32_t quantize(double pixel_size) noexcept {
        const double q = pixel_size * 4.0;
        if (!(q > 0.0)) {
            return 0;
        }
        return static_cast<std::uint32_t>(q + 0.5);
    }

    // glyf 轮廓（含复合展开）。失败：Unsupported（无 glyf）/ ParseError /
    // OutOfRange（下标越界或递归过深）。
    [[nodiscard]] ErrorCode outline(std::uint16_t glyph_index, std::vector<Contour>& out,
                                    int depth = 0) const noexcept {
        if (depth > 8 || glyph_index >= num_glyphs) {
            return ErrorCode::OutOfRange;
        }
        std::uint32_t loca_len = 0;
        const std::uint8_t* loca = table_ptr(0x6C6F6361u /* loca */, loca_len);
        std::uint32_t glyf_len = 0;
        const std::uint8_t* glyf = table_ptr(0x676C7966u /* glyf */, glyf_len);
        if (loca == nullptr || glyf == nullptr) {
            return ErrorCode::Unsupported;  // CFF 轮廓或表缺失
        }
        const std::size_t entry = loca_long ? 4u : 2u;
        if (static_cast<std::size_t>(glyph_index + 1) * entry > loca_len) {
            return ErrorCode::ParseError;
        }
        const std::uint8_t* loca_at = loca + static_cast<std::size_t>(glyph_index) * entry;
        std::uint64_t g0 = loca_long ? u32at(loca_at)
                                     : static_cast<std::uint64_t>(u16at(loca_at)) * 2;
        std::uint64_t g1 = loca_long ? u32at(loca_at + 4)
                                     : static_cast<std::uint64_t>(u16at(loca_at + 2)) * 2;
        if (g1 < g0 || g1 > glyf_len) {
            return ErrorCode::ParseError;
        }
        if (g0 == g1) {
            return ErrorCode::Ok;  // 空字形
        }
        std::size_t cursor = static_cast<std::size_t>(g0);
        if (cursor + 10 > glyf_len) {
            return ErrorCode::ParseError;
        }
        const std::int16_t num_contours = i16at(glyf + cursor);
        if (num_contours == 0) {
            return ErrorCode::Ok;  // 空字形（SPACE 等）——不是复合轮廓！
        }
        if (num_contours > 0) {
            return load_simple_glyph(glyf, glyf_len, cursor, out, glyph_index, variation.get())
                       ? ErrorCode::Ok
                       : ErrorCode::ParseError;
        }

        // 复合轮廓：先读全部分量，再按 gvar 复合语义对各分量偏移施加增量
        // （复合字形的 gvar 点 = 每个分量一个偏移点 + 4 phantom points），
        // 最后递归展开子字形并叠加变换；ARGS_ARE_XY_VALUES 未置位的分量按
        // 父子字形原始点索引求平移（匹配点偏移在分量缩放之后，与规范一致）。
        std::vector<CompositeComponent> components;
        if (!parse_composite_components(glyf, glyf_len, static_cast<std::size_t>(g0),
                                        components)) {
            return ErrorCode::ParseError;
        }
        std::vector<detail::VarPoint> offsets;
        offsets.reserve(components.size());
        for (const CompositeComponent& comp : components) {
            offsets.push_back(detail::VarPoint{comp.dx, comp.dy});
        }
        if (variation != nullptr && variation->variable() && !components.empty()) {
            std::array<detail::VarPoint, 4> phantom{};
            if (!variation->apply_gvar_ex(glyph_index, offsets, {}, &phantom, false)) {
                return ErrorCode::ParseError;
            }
        }
        bool needs_point_match = false;
        for (const CompositeComponent& comp : components) {
            if (!comp.xy_values) {
                needs_point_match = true;
            }
        }
        std::vector<Vec2> parent_points;
        for (std::size_t ci = 0; ci < components.size(); ++ci) {
            const CompositeComponent& comp = components[ci];
            double dx = offsets[ci].x;
            double dy = offsets[ci].y;
            if (needs_point_match) {
                std::vector<Vec2> child_raw;
                const ErrorCode raw_ec = raw_points(comp.child_index, child_raw, depth + 1);
                if (raw_ec != ErrorCode::Ok) {
                    return raw_ec;
                }
                for (Vec2& pt : child_raw) {
                    const double nx = comp.m00 * pt.x + comp.m01 * pt.y;
                    const double ny = comp.m10 * pt.x + comp.m11 * pt.y;
                    pt = {nx, ny};
                }
                if (!comp.xy_values) {
                    double match_dx = 0.0;
                    double match_dy = 0.0;
                    if (static_cast<std::size_t>(comp.point_arg1) < parent_points.size() &&
                        static_cast<std::size_t>(comp.point_arg2) < child_raw.size()) {
                        const Vec2& pp = parent_points[comp.point_arg1];
                        const Vec2& cp = child_raw[comp.point_arg2];
                        match_dx = pp.x - cp.x;
                        match_dy = pp.y - cp.y;
                    }
                    dx += match_dx;
                    dy += match_dy;
                }
                for (const Vec2& pt : child_raw) {
                    parent_points.push_back({pt.x + dx, pt.y + dy});
                }
            }
            std::vector<Contour> child_contours;
            const ErrorCode ec = outline(comp.child_index, child_contours, depth + 1);
            if (ec != ErrorCode::Ok) {
                return ec;
            }
            append_transformed(child_contours, dx, dy, comp.m00, comp.m01, comp.m10, comp.m11,
                               out);
        }
        return ErrorCode::Ok;
    }

    // 取字形原始点列（未归一化：按 glyf 存储顺序含 off-curve 点；gvar 与
    // 复合分量变换/点匹配均已施加，坐标在字形自身坐标系）。
    [[nodiscard]] ErrorCode raw_points(std::uint16_t glyph_index, std::vector<Vec2>& out,
                                       int depth = 0) const noexcept {
        if (depth > 8 || glyph_index >= num_glyphs) {
            return ErrorCode::OutOfRange;
        }
        std::uint32_t loca_len = 0;
        const std::uint8_t* loca = table_ptr(0x6C6F6361u /* loca */, loca_len);
        std::uint32_t glyf_len = 0;
        const std::uint8_t* glyf = table_ptr(0x676C7966u /* glyf */, glyf_len);
        if (loca == nullptr || glyf == nullptr) {
            return ErrorCode::Unsupported;
        }
        const std::size_t entry = loca_long ? 4u : 2u;
        if (static_cast<std::size_t>(glyph_index + 1) * entry > loca_len) {
            return ErrorCode::ParseError;
        }
        const std::uint8_t* loca_at = loca + static_cast<std::size_t>(glyph_index) * entry;
        std::uint64_t g0 = loca_long ? u32at(loca_at)
                                     : static_cast<std::uint64_t>(u16at(loca_at)) * 2;
        std::uint64_t g1 = loca_long ? u32at(loca_at + 4)
                                     : static_cast<std::uint64_t>(u16at(loca_at + 2)) * 2;
        if (g1 < g0 || g1 > glyf_len) {
            return ErrorCode::ParseError;
        }
        if (g0 == g1) {
            return ErrorCode::Ok;
        }
        std::size_t cursor = static_cast<std::size_t>(g0);
        if (cursor + 10 > glyf_len) {
            return ErrorCode::ParseError;
        }
        const std::int16_t num_contours = i16at(glyf + cursor);
        if (num_contours == 0) {
            return ErrorCode::Ok;
        }
        if (num_contours > 0) {
            std::vector<Contour> ignored;
            return load_simple_glyph(glyf, glyf_len, cursor, ignored, glyph_index,
                                     variation.get(), &out)
                       ? ErrorCode::Ok
                       : ErrorCode::ParseError;
        }
        std::vector<CompositeComponent> components;
        if (!parse_composite_components(glyf, glyf_len, static_cast<std::size_t>(g0),
                                        components)) {
            return ErrorCode::ParseError;
        }
        std::vector<detail::VarPoint> offsets;
        offsets.reserve(components.size());
        for (const CompositeComponent& comp : components) {
            offsets.push_back(detail::VarPoint{comp.dx, comp.dy});
        }
        if (variation != nullptr && variation->variable() && !components.empty()) {
            std::array<detail::VarPoint, 4> phantom{};
            if (!variation->apply_gvar_ex(glyph_index, offsets, {}, &phantom, false)) {
                return ErrorCode::ParseError;
            }
        }
        for (std::size_t ci = 0; ci < components.size(); ++ci) {
            const CompositeComponent& comp = components[ci];
            std::vector<Vec2> child;
            const ErrorCode ec = raw_points(comp.child_index, child, depth + 1);
            if (ec != ErrorCode::Ok) {
                return ec;
            }
            for (Vec2& pt : child) {
                const double nx = comp.m00 * pt.x + comp.m01 * pt.y;
                const double ny = comp.m10 * pt.x + comp.m11 * pt.y;
                pt = {nx, ny};
            }
            double dx = offsets[ci].x;
            double dy = offsets[ci].y;
            if (!comp.xy_values) {
                double match_dx = 0.0;
                double match_dy = 0.0;
                if (static_cast<std::size_t>(comp.point_arg1) < out.size() &&
                    static_cast<std::size_t>(comp.point_arg2) < child.size()) {
                    const Vec2& pp = out[comp.point_arg1];
                    const Vec2& cp = child[comp.point_arg2];
                    match_dx = pp.x - cp.x;
                    match_dy = pp.y - cp.y;
                }
                dx += match_dx;
                dy += match_dy;
            }
            for (const Vec2& pt : child) {
                out.push_back({pt.x + dx, pt.y + dy});
            }
        }
        return ErrorCode::Ok;
    }
};

TtfFont::TtfFont(std::shared_ptr<Impl> impl) noexcept : impl_(std::move(impl)) {}

std::uint32_t TtfFont::face_count(const std::uint8_t* data, std::size_t size) noexcept {
    if (data == nullptr || size < 12) {
        return 0;
    }
    if (u32at(data) != 0x74746366u /* ttcf */) {
        return 1;
    }
    if (size < 16) {
        return 0;
    }
    const std::uint32_t n = u32at(data + 8);
    return n > 0 && static_cast<std::uint64_t>(12) + 4ULL * n <= size ? n : 0;
}

Result<TtfFont> TtfFont::load(const std::uint8_t* data, std::size_t size) noexcept {
    return load(data, size, 0);
}

Result<TtfFont> TtfFont::load(const std::uint8_t* data, std::size_t size,
                              std::uint32_t face_index) noexcept {
    auto impl = std::make_shared<Impl>();
    impl->data.assign(data, data + size);

    // ── sfnt 目录（含 ttcf 解包）───────────────────────────────────────────
    {
        auto& d = impl->data;
        if (d.size() < 12) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        constexpr std::uint32_t kTrue = 0x00010000u;
        constexpr std::uint32_t kTrue2 = 0x74727565u;  // 'true'
        constexpr std::uint32_t kTtcf = 0x74746366u;   // 'ttcf'
        std::uint32_t base = 0;
        std::uint32_t num_tables = 0;
        const std::uint32_t tag = u32at(d.data());
        if (tag == kTrue || tag == kTrue2) {
            num_tables = u16at(d.data() + 4);
        } else if (tag == kTtcf) {
            const std::uint32_t nfaces = face_count(d.data(), d.size());
            if (nfaces == 0 || face_index >= nfaces) {
                return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
            }
            base = u32at(d.data() + 12 + 4 * face_index);
            if (static_cast<std::uint64_t>(base) + 12 > d.size()) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            num_tables = u16at(d.data() + base + 4);
        } else if (face_index != 0) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        } else {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);  // 'OTTO'/CFF 等
        }
        const std::uint64_t dir_begin = static_cast<std::uint64_t>(base) + 12;
        if (dir_begin + static_cast<std::uint64_t>(num_tables) * 16 > d.size()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        for (std::uint32_t i = 0; i < num_tables; ++i) {
            const std::uint8_t* e = d.data() + dir_begin + static_cast<std::uint64_t>(i) * 16;
            impl->tables[u32at(e)] = {u32at(e + 8), u32at(e + 12)};
        }
        // CFF/OTC 没有 glyf/loca：TtfFont 不能构造空壳，否则上层会把每个字形
        // 都当成 Unsupported 但 load 成功，渲染整页空白且无报错。
        if (impl->tables.find(0x676C7966u /* glyf */) == impl->tables.end() ||
            impl->tables.find(0x6C6F6361u /* loca */) == impl->tables.end()) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        // TTC 目录里的表偏移是从整个文件头算起的绝对偏移（不是相对 sfnt 子表头），
        // 故这里只把 base 用于定位目录；取表时不能再加一次 base。
        impl->sfnt_base = 0;
    }

    // ── head ───────────────────────────────────────────────────────────────
    {
        std::uint32_t len = 0;
        const std::uint8_t* head = impl->table_ptr(0x68656164u /* head */, len);
        if (head == nullptr || len < 54) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        impl->units_per_em = u16at(head + 18);
        if (impl->units_per_em == 0) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        impl->loca_long = i16at(head + 50) != 0;
    }

    // ── maxp ───────────────────────────────────────────────────────────────
    {
        std::uint32_t len = 0;
        const std::uint8_t* maxp = impl->table_ptr(0x6D617870u /* maxp */, len);
        if (maxp == nullptr || len < 6) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        impl->num_glyphs = u16at(maxp + 4);
    }

    // ── hhea / hmtx ────────────────────────────────────────────────────────
    {
        std::uint32_t len = 0;
        const std::uint8_t* hhea = impl->table_ptr(0x68686561u /* hhea */, len);
        if (hhea == nullptr || len < 36) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        impl->ascent = i16at(hhea + 4);
        impl->descent = i16at(hhea + 6);
        impl->line_gap = i16at(hhea + 8);
        const std::uint16_t n_metrics = u16at(hhea + 34);
        std::uint32_t hlen = 0;
        const std::uint8_t* hmtx = impl->table_ptr(0x686D7478u /* hmtx */, hlen);
        if (hmtx == nullptr || hlen < 4) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::size_t rows = n_metrics == 0 ? 1 : n_metrics;
        if (hlen < rows * 4) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        impl->advances.clear();
        impl->advances.reserve(rows);
        for (std::size_t i = 0; i < rows; ++i) {
            impl->advances.push_back(u16at(hmtx + i * 4));
        }
        if (impl->num_glyphs > rows) {
            impl->advances.resize(impl->num_glyphs, impl->advances.back());
        }
    }

    // ── cmap ───────────────────────────────────────────────────────────────
    {
        std::uint32_t len = 0;
        const std::uint8_t* cmap = impl->table_ptr(0x636D6170u /* cmap */, len);
        if (cmap == nullptr || !parse_cmap_table(cmap, len, impl->cmap)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
    }
    // 只有解析成功才分配标识：失败字体不入缓存体系。
    static std::atomic<std::uint64_t> next_identity{1};
    impl->id = next_identity.fetch_add(1, std::memory_order_relaxed);
    return TtfFont{std::move(impl)};
}

Result<TtfFont> TtfFont::load(const std::uint8_t* data, std::size_t size,
                              const LoadOptions& options) noexcept {
    auto font = load(data, size, options.face_index);
    if (!font) {
        return font;
    }
    auto reader = detail::SfntReader::open(data, size, options.face_index);
    if (!reader) {
        return Unexpected<ErrorCode>(reader.error());
    }
    auto variation = detail::VariationStore::load(*reader, options);
    if (!variation) {
        return Unexpected<ErrorCode>(variation.error());
    }
    if (variation->variable()) {
        TtfFont& loaded = font.value();
        loaded.impl_->variation = std::make_unique<detail::VariationStore>(std::move(*variation));
        loaded.impl_->id = detail::next_backend_identity();
    }
    return font;
}

Result<TtfFont> TtfFont::load(std::string_view bytes) noexcept {
    return load(reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size());
}

TtfMetrics TtfFont::metrics(double pixel_size) const noexcept {
    const double s = impl_->scale(pixel_size);
    return TtfMetrics{impl_->ascent * s, impl_->descent * s, impl_->line_gap * s};
}

double TtfFont::advance(char32_t codepoint, double pixel_size) const noexcept {
    const double s = impl_->scale(pixel_size);
    const std::uint16_t g = impl_->glyph_for(codepoint);
    if (g < impl_->advances.size()) {
        return static_cast<double>(impl_->advances[g]) * s;
    }
    return 0.0;
}

bool TtfFont::valid() const noexcept { return impl_ != nullptr && impl_->units_per_em > 0.0; }

double TtfFont::units_per_em() const noexcept { return impl_ != nullptr ? impl_->units_per_em : 0.0; }

std::uint16_t TtfFont::glyph_count() const noexcept {
    return impl_ != nullptr ? impl_->num_glyphs : static_cast<std::uint16_t>(0);
}

std::uint16_t TtfFont::glyph_index(char32_t codepoint) const noexcept {
    return impl_ != nullptr ? impl_->glyph_for(codepoint) : static_cast<std::uint16_t>(0);
}

std::uint16_t TtfFont::advance_units(std::uint16_t glyph_index) const noexcept {
    if (impl_ == nullptr || glyph_index >= impl_->advances.size()) {
        return 0;
    }
    const double delta = impl_->variation ? impl_->variation->advance_delta(glyph_index) : 0.0;
    const double value = static_cast<double>(impl_->advances[glyph_index]) + delta;
    return static_cast<std::uint16_t>(std::clamp(value, 0.0, 65535.0));
}

std::uint64_t TtfFont::identity() const noexcept { return impl_ != nullptr ? impl_->id : 0; }

namespace {
// 把 glyf 轮廓（on_off = [on, ctrl, on, ctrl, ...] 二次贝塞尔序列）展平成多边形，
// 并转换到像素空间（y 向下）。与 glyph() 光栅化同款展平，保证轮廓与位图同形。
void flatten_glyph_contour(const Contour& c, double s, std::vector<Point>& out) {
    const std::size_t n = c.on_off.size();
    if (n < 3) {
        return;
    }
    const auto to_px = [s](const Vec2& v) { return Point{v.x * s, -v.y * s}; };
    out.push_back(to_px(c.on_off.front()));
    Vec2 cur = c.on_off.front();
    for (std::size_t k = 1; k + 1 < n; k += 2) {
        const Vec2 p0 = cur;
        const Vec2 p1 = c.on_off[k];
        const Vec2 p2 = c.on_off[k + 1];
        const double diag2 = (p2.x - p1.x) * (p2.x - p1.x) + (p2.y - p1.y) * (p2.y - p1.y) +
                             (p1.x - p0.x) * (p1.x - p0.x) + (p1.y - p0.y) * (p1.y - p0.y);
        const int steps =
            std::clamp<int>(static_cast<int>(std::sqrt(diag2) * s / 8.0) + 2, 2, 32);
        for (int i = 1; i <= steps; ++i) {
            const double t = static_cast<double>(i) / steps;
            const Vec2 cp{math::quadratic_bezier(p0.x, p1.x, p2.x, t),
                          math::quadratic_bezier(p0.y, p1.y, p2.y, t)};
            out.push_back(to_px(cp));
        }
        cur = p2;
    }
}

// glyf 与 CFF 共用 rasterize_contours：先把二次贝塞尔在字体单位空间展平，
// y 翻转后交给同一个 16.16 定点扫描线实现，杜绝两条浮点/定点路径漂移。
void flatten_contours_font_units(const std::vector<Contour>& contours,
                                 std::vector<std::vector<Point>>& out) {
    for (const Contour& c : contours) {
        const std::size_t n = c.on_off.size();
        if (n < 3) {
            continue;
        }
        std::vector<Point> poly;
        const auto to_point = [](const Vec2& v) { return Point{v.x, -v.y}; };
        poly.push_back(to_point(c.on_off.front()));
        Vec2 cur = c.on_off.front();
        for (std::size_t k = 1; k + 1 < n; k += 2) {
            const Vec2 p0 = cur;
            const Vec2 p1 = c.on_off[k];
            const Vec2 p2 = c.on_off[k + 1];
            const double len = std::sqrt((p2.x - p1.x) * (p2.x - p1.x) +
                                         (p2.y - p1.y) * (p2.y - p1.y) +
                                         (p1.x - p0.x) * (p1.x - p0.x) +
                                         (p1.y - p0.y) * (p1.y - p0.y));
            const int steps = std::clamp<int>(static_cast<int>(len / 8.0) + 2, 2, 32);
            for (int i = 1; i <= steps; ++i) {
                const double t = static_cast<double>(i) / steps;
                const Vec2 cp{math::quadratic_bezier(p0.x, p1.x, p2.x, t),
                              math::quadratic_bezier(p0.y, p1.y, p2.y, t)};
                poly.push_back(to_point(cp));
            }
            cur = p2;
        }
        out.push_back(std::move(poly));
    }
}
}  // namespace

Result<GlyphOutline> TtfFont::glyph_outline(char32_t codepoint, double pixel_size) const noexcept {
    if (impl_ == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    return glyph_outline_by_id(impl_->glyph_for(codepoint), pixel_size);
}

Result<GlyphOutline> TtfFont::glyph_outline_by_id(std::uint16_t g,
                                                  double pixel_size) const noexcept {
    if (impl_ == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    if (!(pixel_size > 0.0)) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    std::vector<Contour> contours;
    const ErrorCode ec = impl_->outline(g, contours);
    if (ec != ErrorCode::Ok) {
        return Unexpected<ErrorCode>(ec);
    }
    GlyphOutline out;
    const double s = impl_->scale(pixel_size);
    if (g < impl_->advances.size()) {
        out.advance_x = static_cast<double>(advance_units(g)) * s;
    }
    if (contours.empty()) {
        return out;  // 空字形（空格等）：无轮廓，advance 仍有效
    }
    double min_x = std::numeric_limits<double>::max();
    double min_y = std::numeric_limits<double>::max();
    for (const Contour& c : contours) {
        std::vector<Point> poly;
        flatten_glyph_contour(c, s, poly);
        if (poly.size() < 3) {
            continue;
        }
        for (const Point& p : poly) {
            min_x = std::min(min_x, p.x);
            min_y = std::min(min_y, p.y);
        }
        out.contours.push_back(std::move(poly));
    }
    out.left = static_cast<std::int32_t>(std::floor(min_x)) - 1;
    out.top = static_cast<std::int32_t>(std::floor(min_y)) - 1;
    return out;
}

Result<GlyphCurve> TtfFont::glyph_curve_by_id(std::uint16_t g) const noexcept {
    if (impl_ == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    std::vector<Contour> contours;
    const ErrorCode ec = impl_->outline(g, contours);
    if (ec != ErrorCode::Ok) {
        return Unexpected<ErrorCode>(ec);
    }
    GlyphCurve out;
    out.contours.reserve(contours.size());
    for (const Contour& contour : contours) {
        if (contour.on_off.empty()) {
            continue;
        }
        CurveContour cc;
        auto add = [&cc](CurveSegmentKind kind, double x1, double y1, double x2, double y2,
                         double x, double y) {
            CurveSegment seg;
            seg.kind = kind;
            seg.x1 = x1;
            seg.y1 = y1;
            seg.x2 = x2;
            seg.y2 = y2;
            seg.x = x;
            seg.y = y;
            cc.segments.push_back(seg);
        };
        // on_off 规范形：[起点 on, 控制点, 终点 on, 控制点, 终点 on, ...]；
        // 控制点与终点重合表示退化二次曲线，等价于直线。
        const Vec2& start = contour.on_off[0];
        add(CurveSegmentKind::Move, 0.0, 0.0, 0.0, 0.0, start.x, start.y);
        for (std::size_t i = 1; i + 1 < contour.on_off.size(); i += 2) {
            const Vec2& ctrl = contour.on_off[i];
            const Vec2& end = contour.on_off[i + 1];
            if (ctrl.x == end.x && ctrl.y == end.y) {
                add(CurveSegmentKind::Line, 0.0, 0.0, 0.0, 0.0, end.x, end.y);
            } else {
                add(CurveSegmentKind::Quadratic, ctrl.x, ctrl.y, 0.0, 0.0, end.x, end.y);
            }
        }
        add(CurveSegmentKind::Close, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
        out.contours.push_back(std::move(cc));
    }
    return out;
}

Result<TtfGlyph> TtfFont::glyph(char32_t codepoint, double pixel_size) noexcept {
    if (impl_ == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    return glyph_by_id(impl_->glyph_for(codepoint), pixel_size);
}

Result<TtfGlyph> TtfFont::glyph_by_id(std::uint16_t g, double pixel_size) noexcept {
    if (impl_ == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    const std::uint64_t key = (static_cast<std::uint64_t>(g) << 32) |
                              static_cast<std::uint64_t>(impl_->quantize(pixel_size));
    if (const auto it = impl_->cache.find(key); it != impl_->cache.end()) {
        return it->second;
    }

    std::vector<Contour> contours;
    const ErrorCode ec = impl_->outline(g, contours);
    if (ec != ErrorCode::Ok) {
        return Unexpected<ErrorCode>(ec);
    }
    TtfGlyph entry;
    const double s = impl_->scale(pixel_size);
    if (g < impl_->advances.size()) {
        entry.advance_x = static_cast<double>(advance_units(g)) * s;
    }
    if (contours.empty()) {
        impl_->cache.emplace(key, entry);
        return impl_->cache.at(key);
    }

    std::vector<std::vector<Point>> paths;
    flatten_contours_font_units(contours, paths);
    auto raster = detail::rasterize_contours(paths, s, entry.advance_x);
    if (!raster) {
        return raster;
    }
    impl_->cache.emplace(key, std::move(*raster));
    return impl_->cache.at(key);
}

}  // namespace termchart::font::parse
