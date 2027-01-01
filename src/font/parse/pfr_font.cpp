// pfr_font.cpp —— PFR0 字体后端实现
#include "src/font/parse/pfr_font.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "src/font/parse/glyph_rasterizer.hpp"
#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kMaxPointsPerGlyph = 65536;
constexpr std::uint32_t kMaxChars = 65535;
constexpr int kMaxCompoundDepth = 16;

// be16 复用 sfnt_reader.hpp 的 detail::be16。
[[nodiscard]] std::int16_t s16(const std::uint8_t* p) noexcept {
    return static_cast<std::int16_t>(be16(p));
}
[[nodiscard]] std::uint32_t be24(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 16) |
           (static_cast<std::uint32_t>(p[1]) << 8) | p[2];
}

struct Header {
    std::uint16_t version = 0;
    std::uint16_t header_size = 0;
    std::uint16_t log_dir_size = 0;
    std::uint16_t log_dir_offset = 0;
    std::uint32_t log_font_section_size = 0;
    std::uint32_t log_font_section_offset = 0;
    std::uint32_t phy_font_section_size = 0;
    std::uint32_t phy_font_section_offset = 0;
    std::uint32_t gps_section_size = 0;
    std::uint32_t gps_section_offset = 0;
    std::uint8_t max_blue_values = 0;
    std::uint8_t max_x_orus = 0;
    std::uint8_t max_y_orus = 0;
    std::uint16_t num_phy_fonts = 0;
};

struct Span {
    const std::uint8_t* p = nullptr;
    const std::uint8_t* end = nullptr;
    [[nodiscard]] bool need(std::size_t n) const noexcept {
        return p <= end && static_cast<std::size_t>(end - p) >= n;
    }
};
[[nodiscard]] std::uint8_t take8(Span& s) noexcept { return *s.p++; }
[[nodiscard]] std::uint16_t take16(Span& s) noexcept {
    const std::uint16_t v = be16(s.p);
    s.p += 2;
    return v;
}
[[nodiscard]] std::uint32_t take24(Span& s) noexcept {
    const std::uint32_t v = be24(s.p);
    s.p += 3;
    return v;
}

struct ExtraItem {
    std::uint8_t type = 0;
    const std::uint8_t* data = nullptr;
    std::size_t size = 0;
};

// extra items 编码：count(1)；每项 size(1)、type(1)、data(size)。
bool parse_extra_items(Span& s, std::vector<ExtraItem>& out) noexcept {
    if (!s.need(1)) return false;
    const std::uint8_t count = take8(s);
    for (std::uint8_t i = 0; i < count; ++i) {
        if (!s.need(2)) return false;
        const std::uint8_t size = take8(s);
        const std::uint8_t type = take8(s);
        if (!s.need(size)) return false;
        out.push_back(ExtraItem{type, s.p, size});
        s.p += size;
    }
    return true;
}

void flatten_cubic_rec(const Point& p0, const Point& p1, const Point& p2, const Point& p3,
                       int depth, std::vector<Point>& out) {
    if (depth <= 0) {
        out.push_back(p3);
        return;
    }
    const Point p01 = (p0 + p1) * 0.5;
    const Point p12 = (p1 + p2) * 0.5;
    const Point p23 = (p2 + p3) * 0.5;
    const Point p012 = (p01 + p12) * 0.5;
    const Point p123 = (p12 + p23) * 0.5;
    const Point mid = (p012 + p123) * 0.5;
    flatten_cubic_rec(p0, p01, p012, mid, depth - 1, out);
    flatten_cubic_rec(mid, p123, p23, p3, depth - 1, out);
}

struct GpsContext {
    const std::uint8_t* base = nullptr;
    const std::uint8_t* end = nullptr;
    std::uint32_t budget = 0;
};

bool parse_compound_gps(GpsContext& ctx, Span& s, int depth,
                        std::vector<std::vector<Point>>& contours) noexcept;

// 解析单个 gps（simple/compound）到轮廓（y 向上、字体单位）。
bool load_gps(GpsContext& ctx, std::uint32_t offset, std::uint32_t size, int depth,
              std::vector<std::vector<Point>>& contours) noexcept {
    if (depth > kMaxCompoundDepth) return false;
    if (offset > static_cast<std::uint32_t>(ctx.end - ctx.base)) return false;
    if (size == 0) return true;
    if (size > static_cast<std::uint32_t>(ctx.end - ctx.base) - offset) return false;
    const std::uint8_t* p = ctx.base + offset;
    const std::uint8_t* limit = p + size;
    Span s{p, limit};
    if (!s.need(1)) return false;
    const std::uint8_t flags = s.p[0];
    if ((flags & 0x80u) != 0) {
        return parse_compound_gps(ctx, s, depth, contours);
    }

    std::uint32_t x_count = 0;
    std::uint32_t y_count = 0;
    const std::uint8_t flags0 = take8(s);
    if ((flags0 & 0x04u) != 0) {
        if (!s.need(1)) return false;
        const std::uint8_t c = take8(s);
        x_count = c & 0x0Fu;
        y_count = c >> 4;
    } else {
        if ((flags0 & 0x02u) != 0) {
            if (!s.need(1)) return false;
            x_count = take8(s);
        }
        if ((flags0 & 0x01u) != 0) {
            if (!s.need(1)) return false;
            y_count = take8(s);
        }
    }
    if (x_count + y_count > 510) return false;
    std::vector<std::int32_t> xs;
    std::vector<std::int32_t> ys;
    xs.reserve(x_count);
    ys.reserve(y_count);
    std::int32_t cur = 0;
    std::uint32_t mask = 0;
    for (std::uint32_t i = 0; i < x_count + y_count; ++i) {
        if ((i & 7u) == 0) {
            if (!s.need(1)) return false;
            mask = take8(s);
        }
        if ((mask & 0x80u) != 0) {
            if (!s.need(2)) return false;
            cur = s16(s.p);
            s.p += 2;
        } else {
            if (!s.need(1)) return false;
            cur += take8(s);
        }
        mask <<= 1;
        if (i < x_count) {
            xs.push_back(cur);
        } else {
            ys.push_back(cur);
        }
    }
    if ((flags0 & 0x08u) != 0) {
        std::vector<ExtraItem> skip;
        if (!parse_extra_items(s, skip)) return false;
    }

    Point pos[4] = {{0.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}};
    bool active = false;
    std::vector<Point> contour;
    auto finish_contour = [&]() {
        if (contour.size() >= 2) {
            if (contour.back() == contour.front()) contour.pop_back();
            if (contour.size() >= 2) contours.push_back(std::move(contour));
        }
        contour.clear();
    };
    for (;;) {
        if (!s.need(1)) return false;
        const std::uint8_t format = take8(s);
        const std::uint8_t low = format & 0x0Fu;
        const std::uint8_t op = static_cast<std::uint8_t>(format >> 4);
        std::uint16_t args_format = 0;
        int args_count = 0;
        if (op == 2) {
            if (low >= xs.size()) return false;
            pos[0].x = xs[low];
            pos[0].y = pos[3].y;
            pos[3] = pos[0];
        } else if (op == 3) {
            if (low >= ys.size()) return false;
            pos[0].x = pos[3].x;
            pos[0].y = ys[low];
            pos[3] = pos[0];
        } else if (op == 1 || op == 4 || op == 5) {
            args_format = low;
            args_count = 1;
        } else if (op == 6) {
            args_format = 0xB8Eu;
            args_count = 3;
        } else if (op == 7) {
            args_format = 0xE2Bu;
            args_count = 3;
        } else if (op >= 8) {
            args_format = low;
            args_count = 4;
        }

        int n = 0;
        while (n < args_count) {
            Point* cp = &pos[n];
            switch (args_format & 3u) {
                case 0: {
                    if (!s.need(1)) return false;
                    const std::uint8_t idx = take8(s);
                    if (idx >= xs.size()) return false;
                    cp->x = xs[idx];
                    break;
                }
                case 1:
                    if (!s.need(2)) return false;
                    cp->x = s16(s.p);
                    s.p += 2;
                    break;
                case 2:
                    if (!s.need(1)) return false;
                    cp->x = pos[3].x + static_cast<std::int8_t>(take8(s));
                    break;
                default:
                    cp->x = pos[3].x;
                    break;
            }
            switch ((args_format >> 2) & 3u) {
                case 0: {
                    if (!s.need(1)) return false;
                    const std::uint8_t idx = take8(s);
                    if (idx >= ys.size()) return false;
                    cp->y = ys[idx];
                    break;
                }
                case 1:
                    if (!s.need(2)) return false;
                    cp->y = s16(s.p);
                    s.p += 2;
                    break;
                case 2:
                    if (!s.need(1)) return false;
                    cp->y = pos[3].y + static_cast<std::int8_t>(take8(s));
                    break;
                default:
                    cp->y = pos[3].y;
                    break;
            }
            if (n == 0 && args_count == 4) {
                if (!s.need(1)) return false;
                args_format = take8(s);
                args_count--;
            } else {
                args_format = static_cast<std::uint16_t>(args_format >> 4);
            }
            pos[3] = pos[n];
            ++n;
        }

        if (op == 0) {
            finish_contour();
            return true;
        }
        if (op == 4 || op == 5) {
            if (active) finish_contour();
            contour.push_back(pos[0]);
            if (++ctx.budget > kMaxPointsPerGlyph) return false;
            active = true;
            continue;
        }
        if (op == 1 || op == 2 || op == 3) {
            if (!active) return false;
            contour.push_back(pos[0]);
            if (++ctx.budget > kMaxPointsPerGlyph) return false;
            continue;
        }
        // 曲线（三次）
        if (!active) return false;
        const Point p0 = contour.back();
        std::vector<Point> pts;
        pts.push_back(p0);
        flatten_cubic_rec(p0, pos[0], pos[1], pos[2], 8, pts);
        for (std::size_t i = 1; i < pts.size(); ++i) {
            contour.push_back(pts[i]);
            if (++ctx.budget > kMaxPointsPerGlyph) return false;
        }
    }
}

bool parse_compound_gps(GpsContext& ctx, Span& s, int depth,
                        std::vector<std::vector<Point>>& contours) noexcept {
    if (!s.need(1)) return false;
    const std::uint8_t flags = take8(s);
    const std::uint32_t count = flags & 0x3Fu;
    if ((flags & 0x40u) != 0) {
        std::vector<ExtraItem> skip;
        if (!parse_extra_items(s, skip)) return false;
    }
    if (count == 0 || count > 64) return false;
    for (std::uint32_t i = 0; i < count; ++i) {
        if (!s.need(1)) return false;
        const std::uint8_t fmt = take8(s);
        double x_scale = 1.0;
        double y_scale = 1.0;
        if ((fmt & 0x10u) != 0) {
            if (!s.need(2)) return false;
            // FreeType：short * 16 存为 16.16 定点，即实际比例 = short / 4096。
            x_scale = static_cast<double>(s16(s.p)) / 4096.0;
            s.p += 2;
        }
        if ((fmt & 0x20u) != 0) {
            if (!s.need(2)) return false;
            y_scale = static_cast<double>(s16(s.p)) / 4096.0;
            s.p += 2;
        }
        std::int32_t x_delta = 0;
        std::int32_t y_delta = 0;
        switch (fmt & 3u) {
            case 1:
                if (!s.need(2)) return false;
                x_delta = s16(s.p);
                s.p += 2;
                break;
            case 2:
                if (!s.need(1)) return false;
                x_delta = static_cast<std::int8_t>(take8(s));
                break;
            default:
                break;
        }
        switch ((fmt >> 2) & 3u) {
            case 1:
                if (!s.need(2)) return false;
                y_delta = s16(s.p);
                s.p += 2;
                break;
            case 2:
                if (!s.need(1)) return false;
                y_delta = static_cast<std::int8_t>(take8(s));
                break;
            default:
                break;
        }
        std::uint32_t gps_size = 0;
        if ((fmt & 0x40u) != 0) {
            if (!s.need(2)) return false;
            gps_size = take16(s);
        } else {
            if (!s.need(1)) return false;
            gps_size = take8(s);
        }
        std::uint32_t gps_offset = 0;
        if ((fmt & 0x80u) != 0) {
            if (!s.need(3)) return false;
            gps_offset = take24(s);
        } else {
            if (!s.need(2)) return false;
            gps_offset = take16(s);
        }
        std::vector<std::vector<Point>> sub;
        if (!load_gps(ctx, gps_offset, gps_size, depth + 1, sub)) return false;
        for (std::vector<Point>& c : sub) {
            for (Point& pt : c) {
                pt.x = pt.x * x_scale + x_delta;
                pt.y = pt.y * y_scale + y_delta;
            }
            contours.push_back(std::move(c));
        }
    }
    return true;
}

bool parse_header(const std::uint8_t* data, std::size_t size, Header& h) noexcept {
    if (size < 58) return false;
    if (data[0] != 'P' || data[1] != 'F' || data[2] != 'R' || data[3] != '0') return false;
    h.version = be16(data + 4);
    if (h.version > 4 || be16(data + 6) != 0x0D0A) return false;
    h.header_size = be16(data + 8);
    if (h.header_size < 58) return false;
    h.log_dir_size = be16(data + 10);
    h.log_dir_offset = be16(data + 12);
    h.log_font_section_size = be24(data + 16);
    h.log_font_section_offset = be24(data + 19);
    h.phy_font_section_size = be24(data + 24);
    h.phy_font_section_offset = be24(data + 27);
    h.gps_section_size = be24(data + 32);
    h.gps_section_offset = be24(data + 35);
    h.max_blue_values = data[38];
    h.max_x_orus = data[39];
    h.max_y_orus = data[40];
    h.num_phy_fonts = be16(data + 52);
    if (h.num_phy_fonts == 0) return false;
    auto fits = [size](std::uint64_t off, std::uint64_t len) {
        return off <= size && len <= size - off;
    };
    if (!fits(h.log_dir_offset, h.log_dir_size)) return false;
    if (!fits(h.log_font_section_offset, h.log_font_section_size)) return false;
    if (!fits(h.phy_font_section_offset, h.phy_font_section_size)) return false;
    if (!fits(h.gps_section_offset, h.gps_section_size)) return false;
    return true;
}

struct ParsedGlyph {
    std::vector<std::vector<Point>> contours;  // y 向下、字体单位
    std::uint16_t advance = 0;
};

// aux 名称：长度含末尾偶数对齐的 0 填充；仅接受可打印 ASCII，非法内容整段丢弃。
std::string decode_aux_name(const std::uint8_t* p, std::size_t len) {
    if (len > 0 && p[len - 1] == 0) --len;
    if (len == 0) return {};
    for (std::size_t i = 0; i < len; ++i) {
        if (p[i] < 32 || p[i] > 127) return {};
    }
    return std::string(reinterpret_cast<const char*>(p), len);
}

bool parse_one_font(const std::uint8_t* data, std::size_t size, const Header& h,
                    std::string& family, double& upem, double& asc, double& desc,
                    double& lead, std::vector<ParsedGlyph>& glyphs,
                    std::unordered_map<char32_t, std::uint16_t>& cmap,
                    ErrorCode& error) noexcept {
    error = ErrorCode::ParseError;
    if (static_cast<std::size_t>(h.log_dir_offset) + 2 > size) return false;
    const std::uint16_t num_log = be16(data + h.log_dir_offset);
    if (num_log == 0) return false;
    const std::size_t rec_pos = static_cast<std::size_t>(h.log_dir_offset) + 2;
    if (rec_pos + 5 > size) return false;
    const std::uint32_t rec_size = be16(data + rec_pos);
    const std::uint32_t rec_offset = be24(data + rec_pos + 2);
    if (rec_offset > size || rec_size > size - rec_offset || rec_size < 18) return false;

    // 1) logical font 记录：跳过 12 字节矩阵 → flags → stroke/bold → extra → phy 引用
    Span log{data + rec_offset, data + rec_offset + rec_size};
    log.p += 12;  // 4 × 24-bit 字体矩阵
    if (!log.need(1)) return false;
    const std::uint8_t lflags = take8(log);
    if ((lflags & 0x04u) != 0) {
        if (!log.need((lflags & 0x08u) != 0 ? 2 : 1)) return false;
        log.p += (lflags & 0x08u) != 0 ? 2 : 1;
    }
    if ((lflags & 0x10u) != 0) {
        if (!log.need((lflags & 0x20u) != 0 ? 2 : 1)) return false;
        log.p += (lflags & 0x20u) != 0 ? 2 : 1;
    }
    if ((lflags & 0x40u) != 0) {
        std::vector<ExtraItem> skip;
        if (!parse_extra_items(log, skip)) return false;
    }
    if (!log.need(5)) return false;
    const std::uint32_t phys_size = take16(log);
    const std::uint32_t phys_offset = take24(log);
    if (h.version > 2) {
        if (!log.need(1)) return false;
        log.p++;
    }
    if (phys_offset > size || phys_size > size - phys_offset || phys_size < 15) return false;

    // 2) physical font 头：分辨率、bbox、flags、非比例字体的标准步进
    Span q{data + phys_offset, data + phys_offset + phys_size};
    if (!q.need(15)) return false;
    (void)take16(q);  // font_ref_number
    const std::uint16_t outline_res = take16(q);
    const std::uint16_t metrics_res = take16(q);
    if (outline_res == 0 || metrics_res == 0) return false;
    const std::int16_t bx_min = s16(q.p);
    q.p += 2;
    const std::int16_t by_min = s16(q.p);
    q.p += 2;
    const std::int16_t bx_max = s16(q.p);
    q.p += 2;
    const std::int16_t by_max = s16(q.p);
    q.p += 2;
    (void)bx_min;
    (void)bx_max;
    if (!q.need(1)) return false;
    const std::uint8_t pflags = take8(q);

    std::int32_t standard_advance = 0;
    if ((pflags & 0x04u) == 0) {
        if (!q.need(2)) return false;
        standard_advance = s16(q.p);
        q.p += 2;
    }
    if ((pflags & 0x80u) != 0) {
        std::vector<ExtraItem> skip;
        if (!parse_extra_items(q, skip)) return false;
    }

    // 3) auxiliary data（3 字节长度）：提取家族名与升降部
    if (!q.need(3)) return false;
    const std::uint32_t num_aux = take24(q);
    if (num_aux > static_cast<std::size_t>(q.end - q.p)) return false;
    Span aux{q.p, q.p + num_aux};
    q.p += num_aux;
    std::int32_t ascender = by_max;
    std::int32_t descender = by_min;
    std::int32_t leading = 0;
    while (aux.p < aux.end) {
        if (!aux.need(4)) break;
        const std::uint16_t item_len = be16(aux.p);
        if (item_len < 4 || item_len > static_cast<std::size_t>(aux.end - aux.p)) break;
        Span item{aux.p + 4, aux.p + item_len};
        const std::uint16_t type = be16(aux.p + 2);
        if (type == 1) {
            const std::string name =
                decode_aux_name(item.p, static_cast<std::size_t>(item.end - item.p));
            if (!name.empty()) family = name;
        } else if (type == 2) {
            // 度量项：数据区至少 32 字节，ascent/descent/leading 在偏移 10/12/14。
            if (static_cast<std::size_t>(item.end - item.p) >= 32) {
                const std::uint8_t* m = item.p + 10;
                ascender = s16(m);
                descender = s16(m + 2);
                leading = s16(m + 4);
            }
        }
        aux.p += item_len;
    }

    // 4) blue values + blue 参数 + 垂直/水平标准尺寸
    if (!q.need(1)) return false;
    const std::uint8_t n_blue = take8(q);
    if (!q.need(static_cast<std::size_t>(n_blue) * 2)) return false;
    q.p += static_cast<std::size_t>(n_blue) * 2;
    if (!q.need(8)) return false;
    q.p += 2;  // blue_fuzz(1) + blue_scale(1)
    q.p += 4;  // vertical.standard(2) + horizontal.standard(2)
    const std::uint16_t num_chars = take16(q);
    if (num_chars == 0 || num_chars >= kMaxChars) return false;

    // 5) 字符表
    std::size_t entry_size = 4;
    if ((pflags & 0x02u) != 0) ++entry_size;
    if ((pflags & 0x04u) != 0) entry_size += 2;
    if ((pflags & 0x08u) != 0) ++entry_size;
    if ((pflags & 0x10u) != 0) ++entry_size;
    if ((pflags & 0x20u) != 0) ++entry_size;
    if (static_cast<std::size_t>(q.end - q.p) <
        static_cast<std::size_t>(num_chars) * entry_size) {
        return false;
    }
    if (h.gps_section_offset > size || h.gps_section_size > size - h.gps_section_offset) {
        return false;
    }
    GpsContext ctx{data + h.gps_section_offset,
                   data + h.gps_section_offset + h.gps_section_size, 0};

    upem = static_cast<double>(outline_res);
    asc = static_cast<double>(ascender);
    desc = static_cast<double>(descender);
    lead = static_cast<double>(leading);
    glyphs.clear();
    glyphs.reserve(static_cast<std::size_t>(num_chars) + 1);
    glyphs.push_back(ParsedGlyph{});  // gid 0：.notdef
    cmap.clear();
    cmap.reserve(num_chars);

    for (std::uint32_t i = 0; i < num_chars; ++i) {
        const std::uint8_t* e = q.p;
        std::uint32_t char_code = 0;
        if ((pflags & 0x02u) != 0) {
            char_code = be16(e);
            e += 2;
        } else {
            char_code = *e++;
        }
        std::int32_t advance = standard_advance;
        if ((pflags & 0x04u) != 0) {
            advance = s16(e);
            e += 2;
        }
        if ((pflags & 0x08u) != 0) e += 1;  // ascii code（忽略）
        std::uint32_t gps_size = 0;
        if ((pflags & 0x10u) != 0) {
            gps_size = be16(e);
            e += 2;
        } else {
            gps_size = *e++;
        }
        std::uint32_t gps_offset = 0;
        if ((pflags & 0x20u) != 0) {
            gps_offset = be24(e);
            e += 3;
        } else {
            gps_offset = be16(e);
            e += 2;
        }
        q.p += entry_size;

        double adv = static_cast<double>(advance);
        if (metrics_res != outline_res) {
            adv = adv * static_cast<double>(outline_res) / static_cast<double>(metrics_res);
        }
        if (!std::isfinite(adv) || adv < 0.0) adv = 0.0;
        if (adv > 65535.0) adv = 65535.0;
        ParsedGlyph g;
        g.advance = static_cast<std::uint16_t>(std::round(adv));
        ctx.budget = 0;
        std::vector<std::vector<Point>> contours;
        if (!load_gps(ctx, gps_offset, gps_size, 0, contours)) return false;
        for (const std::vector<Point>& c : contours) {
            std::vector<Point> flipped;
            flipped.reserve(c.size());
            for (const Point& pt : c) flipped.emplace_back(pt.x, -pt.y);  // y 向上 → 向下
            g.contours.push_back(std::move(flipped));
        }
        const std::uint16_t gid = static_cast<std::uint16_t>(glyphs.size());
        glyphs.push_back(std::move(g));
        cmap.emplace(char_code, gid);  // 同码点先到先得
    }
    return true;
}

}  // namespace

PfrBackend::PfrBackend(const std::uint8_t* data, std::size_t size) noexcept {
    build(data, size);
    if (error_ == ErrorCode::Ok) {
        valid_ = true;
        identity_ = next_backend_identity();
    }
}

void PfrBackend::build(const std::uint8_t* data, std::size_t size) noexcept {
    error_ = ErrorCode::Ok;
    if (data == nullptr || size == 0) {
        error_ = ErrorCode::ParseError;
        return;
    }
    // 版本号高于支持的 4 视为 Unsupported；其余结构问题按 ParseError。
    if (size >= 6 && data[0] == 'P' && data[1] == 'F' && data[2] == 'R' && data[3] == '0' &&
        be16(data + 4) > 4) {
        error_ = ErrorCode::Unsupported;
        return;
    }
    Header h;
    if (!parse_header(data, size, h)) {
        error_ = ErrorCode::ParseError;
        return;
    }
    std::string family;
    double upem = 1000.0;
    double asc = 800.0;
    double desc = -200.0;
    double lead = 0.0;
    std::vector<ParsedGlyph> glyphs;
    std::unordered_map<char32_t, std::uint16_t> cmap;
    ErrorCode err = ErrorCode::ParseError;
    if (!parse_one_font(data, size, h, family, upem, asc, desc, lead, glyphs, cmap, err)) {
        error_ = err;
        return;
    }
    if (upem <= 0.0 || glyphs.empty() || glyphs.size() > 65535u) {
        error_ = ErrorCode::ParseError;
        return;
    }
    upem_ = upem;
    ascender_ = asc;
    descender_ = desc;
    leading_ = lead;
    family_ = std::move(family);
    glyphs_.assign(glyphs.size(), GlyphData{});
    for (std::size_t i = 0; i < glyphs.size(); ++i) {
        glyphs_[i].advance = glyphs[i].advance;
        glyphs_[i].contours = std::move(glyphs[i].contours);
    }
    cmap_ = std::move(cmap);
    error_ = ErrorCode::Ok;
}

std::uint16_t PfrBackend::glyph_index(char32_t codepoint) const noexcept {
    if (!valid_) return 0;
    const auto it = cmap_.find(codepoint);
    return it == cmap_.end() ? 0 : it->second;
}

std::uint16_t PfrBackend::advance_units(std::uint16_t glyph) const noexcept {
    if (!valid_ || glyph >= glyphs_.size()) return 0;
    return glyphs_[glyph].advance;
}

TtfMetrics PfrBackend::metrics(double pixel_size) const noexcept {
    if (!valid_ || !(pixel_size > 0.0) || !(upem_ > 0.0)) return TtfMetrics{};
    const double s = pixel_size / upem_;
    return TtfMetrics{ascender_ * s, descender_ * s, leading_ * s};
}

Result<TtfGlyph> PfrBackend::glyph(char32_t codepoint, double pixel_size) const noexcept {
    return glyph_id(glyph_index(codepoint), pixel_size);
}

Result<TtfGlyph> PfrBackend::glyph_id(std::uint16_t gid, double pixel_size) const noexcept {
    if (!valid_) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    if (gid >= glyphs_.size()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    const double s = pixel_size > 0.0 ? pixel_size / upem_ : 0.0;
    const double advance_px = static_cast<double>(glyphs_[gid].advance) * s;
    return rasterize_contours(glyphs_[gid].contours, s > 0.0 ? s : 1.0, advance_px);
}

Result<GlyphOutline> PfrBackend::glyph_outline(char32_t codepoint,
                                               double pixel_size) const noexcept {
    return glyph_outline_id(glyph_index(codepoint), pixel_size);
}

Result<GlyphOutline> PfrBackend::glyph_outline_id(std::uint16_t gid,
                                                  double pixel_size) const noexcept {
    if (!valid_) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    if (gid >= glyphs_.size()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    const double s = pixel_size > 0.0 ? pixel_size / upem_ : 0.0;
    GlyphOutline out;
    out.advance_x = static_cast<double>(glyphs_[gid].advance) * s;
    out.contours = glyphs_[gid].contours;
    for (std::vector<Point>& contour : out.contours) {
        for (Point& p : contour) {
            p.x *= s;
            p.y *= s;
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
