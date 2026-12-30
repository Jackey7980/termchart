// woff2_font.cpp —— WOFF 2.0（wOF2）解包器实现
#include "src/font/parse/woff2_font.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "src/font/parse/brotli_decode.hpp"
#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::parse::detail {
namespace {

constexpr std::size_t kMaxTableOutput = 256u * 1024u * 1024u;
constexpr std::size_t kMaxTotalStream = 512u * 1024u * 1024u;
constexpr std::uint32_t kNoIndex = 0xFFFFFFFFu;

constexpr std::uint32_t make_tag(char a, char b, char c, char d) noexcept {
    return (static_cast<std::uint32_t>(static_cast<unsigned char>(a)) << 24) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(b)) << 16) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(c)) << 8) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(d));
}

constexpr std::uint32_t kTagCmap = make_tag('c', 'm', 'a', 'p');
constexpr std::uint32_t kTagGlyf = make_tag('g', 'l', 'y', 'f');
constexpr std::uint32_t kTagHead = make_tag('h', 'e', 'a', 'd');
constexpr std::uint32_t kTagHhea = make_tag('h', 'h', 'e', 'a');
constexpr std::uint32_t kTagHmtx = make_tag('h', 'm', 't', 'x');
constexpr std::uint32_t kTagLoca = make_tag('l', 'o', 'c', 'a');
constexpr std::uint32_t kTagMaxp = make_tag('m', 'a', 'x', 'p');
constexpr std::uint32_t kTagTtcf = make_tag('t', 't', 'c', 'f');

constexpr std::uint32_t kKnownTags[63] = {
    make_tag('c', 'm', 'a', 'p'), make_tag('h', 'e', 'a', 'd'), make_tag('h', 'h', 'e', 'a'),
    make_tag('h', 'm', 't', 'x'), make_tag('m', 'a', 'x', 'p'), make_tag('n', 'a', 'm', 'e'),
    make_tag('O', 'S', '/', '2'), make_tag('p', 'o', 's', 't'), make_tag('c', 'v', 't', ' '),
    make_tag('f', 'p', 'g', 'm'), make_tag('g', 'l', 'y', 'f'), make_tag('l', 'o', 'c', 'a'),
    make_tag('p', 'r', 'e', 'p'), make_tag('C', 'F', 'F', ' '), make_tag('V', 'O', 'R', 'G'),
    make_tag('E', 'B', 'D', 'T'), make_tag('E', 'B', 'L', 'C'), make_tag('g', 'a', 's', 'p'),
    make_tag('h', 'd', 'm', 'x'), make_tag('k', 'e', 'r', 'n'), make_tag('L', 'T', 'S', 'H'),
    make_tag('P', 'C', 'L', 'T'), make_tag('V', 'D', 'M', 'X'), make_tag('v', 'h', 'e', 'a'),
    make_tag('v', 'm', 't', 'x'), make_tag('B', 'A', 'S', 'E'), make_tag('G', 'D', 'E', 'F'),
    make_tag('G', 'P', 'O', 'S'), make_tag('G', 'S', 'U', 'B'), make_tag('E', 'B', 'S', 'C'),
    make_tag('J', 'S', 'T', 'F'), make_tag('M', 'A', 'T', 'H'), make_tag('C', 'B', 'D', 'T'),
    make_tag('C', 'B', 'L', 'C'), make_tag('C', 'O', 'L', 'R'), make_tag('C', 'P', 'A', 'L'),
    make_tag('S', 'V', 'G', ' '), make_tag('s', 'b', 'i', 'x'), make_tag('a', 'c', 'n', 't'),
    make_tag('a', 'v', 'a', 'r'), make_tag('b', 'd', 'a', 't'), make_tag('b', 'l', 'o', 'c'),
    make_tag('b', 's', 'l', 'n'), make_tag('c', 'v', 'a', 'r'), make_tag('f', 'd', 's', 'c'),
    make_tag('f', 'e', 'a', 't'), make_tag('f', 'm', 't', 'x'), make_tag('f', 'v', 'a', 'r'),
    make_tag('g', 'v', 'a', 'r'), make_tag('h', 's', 't', 'y'), make_tag('j', 'u', 's', 't'),
    make_tag('l', 'c', 'a', 'r'), make_tag('m', 'o', 'r', 't'), make_tag('m', 'o', 'r', 'x'),
    make_tag('o', 'p', 'b', 'd'), make_tag('p', 'r', 'o', 'p'), make_tag('t', 'r', 'a', 'k'),
    make_tag('Z', 'a', 'p', 'f'), make_tag('S', 'i', 'l', 'f'), make_tag('G', 'l', 'a', 't'),
    make_tag('G', 'l', 'o', 'c'), make_tag('F', 'e', 'a', 't'), make_tag('S', 'i', 'l', 'l'),
};

struct Cursor {
    const std::uint8_t* p = nullptr;
    const std::uint8_t* end = nullptr;

    [[nodiscard]] std::size_t remaining() const noexcept {
        return static_cast<std::size_t>(end - p);
    }
    bool read_u8(std::uint8_t& v) noexcept {
        if (p >= end) return false;
        v = *p++;
        return true;
    }
    bool read_u16(std::uint16_t& v) noexcept {
        if (remaining() < 2) return false;
        v = be16(p);
        p += 2;
        return true;
    }
    bool read_i16(std::int16_t& v) noexcept {
        std::uint16_t u = 0;
        if (!read_u16(u)) return false;
        v = static_cast<std::int16_t>(u);
        return true;
    }
    bool read_u32(std::uint32_t& v) noexcept {
        if (remaining() < 4) return false;
        v = be32(p);
        p += 4;
        return true;
    }
    bool read_bytes(std::size_t n, const std::uint8_t*& out) noexcept {
        if (n > remaining()) return false;
        out = p;
        p += static_cast<std::ptrdiff_t>(n);
        return true;
    }
    // UIntBase128（WOFF2 §4.1）：最多 5 字节，首字节不得为 0x80，不能溢出 32 位。
    bool read_u128(std::uint32_t& out) noexcept {
        std::uint32_t accum = 0;
        for (int i = 0; i < 5; ++i) {
            std::uint8_t b = 0;
            if (!read_u8(b)) return false;
            if (i == 0 && b == 0x80u) return false;
            if ((accum & 0xFE000000u) != 0) return false;
            accum = (accum << 7) | static_cast<std::uint32_t>(b & 0x7Fu);
            if ((b & 0x80u) == 0) {
                out = accum;
                return true;
            }
        }
        return false;
    }
    // 255UInt16（WOFF2 §4.1）。
    bool read_255u16(std::uint16_t& out) noexcept {
        std::uint8_t code = 0;
        if (!read_u8(code)) return false;
        if (code == 253) {
            std::uint16_t v = 0;
            if (!read_u16(v)) return false;
            out = v;
            return true;
        }
        if (code == 255) {
            std::uint8_t b = 0;
            if (!read_u8(b)) return false;
            out = static_cast<std::uint16_t>(253u + b);
            return true;
        }
        if (code == 254) {
            std::uint8_t b = 0;
            if (!read_u8(b)) return false;
            out = static_cast<std::uint16_t>(506u + b);
            return true;
        }
        out = code;
        return true;
    }
};

void append_u16(std::vector<std::uint8_t>& v, std::uint16_t x) {
    v.push_back(static_cast<std::uint8_t>(x >> 8));
    v.push_back(static_cast<std::uint8_t>(x & 0xFFu));
}
void append_i16(std::vector<std::uint8_t>& v, std::int16_t x) {
    append_u16(v, static_cast<std::uint16_t>(x));
}
void write_u16(std::vector<std::uint8_t>& v, std::size_t at, std::uint16_t x) {
    v[at] = static_cast<std::uint8_t>(x >> 8);
    v[at + 1] = static_cast<std::uint8_t>(x & 0xFFu);
}
void write_u32(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    v[at] = static_cast<std::uint8_t>((x >> 24) & 0xFFu);
    v[at + 1] = static_cast<std::uint8_t>((x >> 16) & 0xFFu);
    v[at + 2] = static_cast<std::uint8_t>((x >> 8) & 0xFFu);
    v[at + 3] = static_cast<std::uint8_t>(x & 0xFFu);
}

struct Entry {
    std::uint32_t tag = 0;
    std::uint32_t orig_length = 0;
    bool transformed = false;
    std::uint32_t transform_length = 0;
    std::vector<std::uint8_t> data;
    // glyf 重建产出的 xMin 序列（供 hmtx 变换重建使用）
    bool xmins_valid = false;
    std::vector<std::int16_t> xmins;
};

struct FontEntry {
    std::uint32_t flavor = 0;
    std::vector<std::uint32_t> indices;
};

struct GlyfReconstruction {
    std::vector<std::uint8_t> glyf;
    std::vector<std::uint8_t> loca;
    std::vector<std::int16_t> xmins;
    std::uint16_t glyph_count = 0;
};

// 解码一个 (flag, coordinate bytes) 三元组为增量 (dx, dy)（WOFF2 §5.2）。
bool decode_triplet(Cursor& glyph_cur, std::uint8_t raw_flag, std::int32_t& dx,
                    std::int32_t& dy) {
    const std::uint32_t f = static_cast<std::uint32_t>(raw_flag & 0x7Fu);
    auto signed_mag = [](bool positive, std::int32_t mag) noexcept -> std::int32_t {
        return positive ? mag : -mag;
    };
    const bool x_pos = (f & 1u) != 0;
    const bool y_pos = ((f >> 1) & 1u) != 0;
    std::uint8_t b0 = 0;
    std::uint8_t b1 = 0;
    std::uint8_t b2 = 0;
    std::uint8_t b3 = 0;
    if (f < 10u) {
        if (!glyph_cur.read_u8(b0)) return false;
        dx = 0;
        dy = signed_mag(x_pos, static_cast<std::int32_t>(((f & 14u) << 7) + b0));
        return true;
    }
    if (f < 20u) {
        if (!glyph_cur.read_u8(b0)) return false;
        dx = signed_mag(x_pos, static_cast<std::int32_t>((((f - 10u) & 14u) << 7) + b0));
        dy = 0;
        return true;
    }
    if (f < 84u) {
        if (!glyph_cur.read_u8(b1)) return false;
        const std::uint32_t base = f - 20u;
        dx = signed_mag(x_pos, static_cast<std::int32_t>(1u + (base & 0x30u) + (b1 >> 4)));
        dy = signed_mag(y_pos,
                        static_cast<std::int32_t>(1u + ((base & 0x0Cu) << 2) + (b1 & 0x0Fu)));
        return true;
    }
    if (f < 120u) {
        if (!glyph_cur.read_u8(b1) || !glyph_cur.read_u8(b2)) return false;
        const std::uint32_t base = f - 84u;
        dx = signed_mag(x_pos, static_cast<std::int32_t>(
                                   1u + ((base / 12u) << 8) + static_cast<std::uint32_t>(b1)));
        dy = signed_mag(y_pos, static_cast<std::int32_t>(
                                   1u + (((base % 12u) >> 2) << 8) +
                                       static_cast<std::uint32_t>(b2)));
        return true;
    }
    if (f < 124u) {
        if (!glyph_cur.read_u8(b0) || !glyph_cur.read_u8(b1) || !glyph_cur.read_u8(b2)) {
            return false;
        }
        dx = signed_mag(x_pos, static_cast<std::int32_t>(
                                   (static_cast<std::uint32_t>(b0) << 4) +
                                   (static_cast<std::uint32_t>(b1) >> 4)));
        dy = signed_mag(y_pos, static_cast<std::int32_t>(
                                   ((static_cast<std::uint32_t>(b1) & 0x0Fu) << 8) +
                                   static_cast<std::uint32_t>(b2)));
        return true;
    }
    if (!glyph_cur.read_u8(b0) || !glyph_cur.read_u8(b1) || !glyph_cur.read_u8(b2) ||
        !glyph_cur.read_u8(b3)) {
        return false;
    }
    dx = signed_mag(x_pos, static_cast<std::int32_t>(
                               (static_cast<std::uint32_t>(b0) << 8) +
                               static_cast<std::uint32_t>(b1)));
    dy = signed_mag(y_pos, static_cast<std::int32_t>(
                               (static_cast<std::uint32_t>(b2) << 8) +
                               static_cast<std::uint32_t>(b3)));
    return true;
}

bool append_glyph_record(std::vector<std::uint8_t>& glyf,
                         const std::vector<std::uint8_t>& record) {
    if (record.size() > kMaxTableOutput || glyf.size() > kMaxTableOutput - record.size()) {
        return false;
    }
    glyf.insert(glyf.end(), record.begin(), record.end());
    if ((glyf.size() & 1u) != 0) {
        glyf.push_back(0);
    }
    return true;
}

// WOFF2 §5.1 glyf 反向变换：重建 glyf 与 loca。
bool reconstruct_glyf(const std::uint8_t* src, std::size_t size, std::uint32_t loca_orig_length,
                      GlyfReconstruction& out) {
    out = GlyfReconstruction{};
    if (src == nullptr || size < 36) return false;
    const std::uint16_t option_flags = be16(src + 2);
    const std::uint16_t num_glyphs = be16(src + 4);
    const std::uint16_t index_format = be16(src + 6);
    if (index_format > 1) return false;
    const std::uint32_t nc_size = be32(src + 8);
    const std::uint32_t np_size = be32(src + 12);
    const std::uint32_t fl_size = be32(src + 16);
    const std::uint32_t gs_size = be32(src + 20);
    const std::uint32_t comp_size = be32(src + 24);
    const std::uint32_t bbox_size = be32(src + 28);
    const std::uint32_t instr_size = be32(src + 32);

    const bool has_overlap = (option_flags & 1u) != 0;
    const std::size_t overlap_size =
        has_overlap ? ((static_cast<std::size_t>(num_glyphs) + 7) >> 3) : 0;
    std::uint64_t total = 36u;
    total += nc_size;
    total += np_size;
    total += fl_size;
    total += gs_size;
    total += comp_size;
    total += bbox_size;
    total += instr_size;
    total += overlap_size;
    if (total != static_cast<std::uint64_t>(size)) return false;
    if (nc_size != 2u * static_cast<std::uint32_t>(num_glyphs)) return false;

    const std::size_t bbox_bitmap_size =
        ((static_cast<std::size_t>(num_glyphs) + 31) >> 5) << 2;
    if (static_cast<std::size_t>(bbox_size) < bbox_bitmap_size) return false;

    const std::uint8_t* p = src + 36;
    Cursor nc{p, p + nc_size};
    p += nc_size;
    Cursor np{p, p + np_size};
    p += np_size;
    Cursor fl{p, p + fl_size};
    p += fl_size;
    Cursor glyph_cur{p, p + gs_size};
    p += gs_size;
    Cursor comp{p, p + comp_size};
    p += comp_size;
    const std::uint8_t* bbox_bitmap = p;
    Cursor bbox_cur{p + bbox_bitmap_size, p + bbox_size};
    p += bbox_size;
    Cursor instr_cur{p, p + instr_size};
    p += instr_size;
    const std::uint8_t* overlap_bitmap = has_overlap ? p : nullptr;

    out.glyf.reserve(std::min<std::size_t>(size * 2u + 64u, kMaxTableOutput));
    out.xmins.assign(num_glyphs, 0);
    std::vector<std::uint32_t> loca_offsets;
    loca_offsets.reserve(static_cast<std::size_t>(num_glyphs) + 1);
    loca_offsets.push_back(0);

    for (std::uint32_t gi = 0; gi < num_glyphs; ++gi) {
        std::int16_t n_contours = 0;
        if (!nc.read_i16(n_contours)) return false;
        const bool have_bbox =
            (bbox_bitmap[gi >> 3] & static_cast<std::uint8_t>(0x80u >> (gi & 7u))) != 0;
        if (n_contours == 0) {
            if (have_bbox) return false;
            out.xmins[gi] = 0;
            loca_offsets.push_back(static_cast<std::uint32_t>(out.glyf.size()));
            continue;
        }
        if (n_contours < -1) return false;

        std::int16_t bbox[4] = {0, 0, 0, 0};
        std::vector<std::uint8_t> record;
        if (n_contours == -1) {
            if (!have_bbox) return false;
            for (int k = 0; k < 4; ++k) {
                if (!bbox_cur.read_i16(bbox[k])) return false;
            }
            record.reserve(32);
            append_i16(record, -1);
            for (int k = 0; k < 4; ++k) {
                append_i16(record, bbox[k]);
            }
            bool more = true;
            bool have_instr = false;
            while (more) {
                std::uint16_t flags = 0;
                std::uint16_t gid = 0;
                if (!comp.read_u16(flags) || !comp.read_u16(gid)) return false;
                std::size_t extra = (flags & 0x0001u) != 0 ? 4u : 2u;
                if ((flags & 0x0008u) != 0) {
                    extra += 2u;
                } else if ((flags & 0x0040u) != 0) {
                    extra += 4u;
                } else if ((flags & 0x0080u) != 0) {
                    extra += 8u;
                }
                const std::uint8_t* raw = nullptr;
                if (!comp.read_bytes(extra, raw)) return false;
                append_u16(record, flags);
                append_u16(record, gid);
                record.insert(record.end(), raw, raw + extra);
                if ((flags & 0x0100u) != 0) have_instr = true;
                more = (flags & 0x0020u) != 0;
            }
            if (have_instr) {
                std::uint16_t instr_len = 0;
                if (!glyph_cur.read_255u16(instr_len)) return false;
                const std::uint8_t* instr = nullptr;
                if (!instr_cur.read_bytes(instr_len, instr)) return false;
                append_u16(record, instr_len);
                record.insert(record.end(), instr, instr + instr_len);
            }
        } else {
            std::vector<std::uint16_t> end_pts;
            end_pts.reserve(static_cast<std::size_t>(n_contours));
            std::uint32_t total_points = 0;
            for (std::int32_t c = 0; c < n_contours; ++c) {
                std::uint16_t pts = 0;
                if (!np.read_255u16(pts) || pts == 0) return false;
                total_points += pts;
                if (total_points > 65535u) return false;
                end_pts.push_back(static_cast<std::uint16_t>(total_points - 1u));
            }
            const std::size_t n_points = total_points;
            const std::uint8_t* flag_bytes = nullptr;
            if (!fl.read_bytes(n_points, flag_bytes)) return false;

            std::vector<std::int16_t> xs(n_points, 0);
            std::vector<std::int16_t> ys(n_points, 0);
            std::vector<std::uint8_t> on_curve(n_points, 0);
            std::int32_t cx = 0;
            std::int32_t cy = 0;
            for (std::size_t i = 0; i < n_points; ++i) {
                const std::uint8_t raw_flag = flag_bytes[i];
                on_curve[i] = (raw_flag & 0x80u) == 0 ? 1u : 0u;
                std::int32_t dx = 0;
                std::int32_t dy = 0;
                if (!decode_triplet(glyph_cur, raw_flag, dx, dy)) return false;
                cx += dx;
                cy += dy;
                if (cx < -32768 || cx > 32767 || cy < -32768 || cy > 32767) return false;
                xs[i] = static_cast<std::int16_t>(cx);
                ys[i] = static_cast<std::int16_t>(cy);
            }
            std::uint16_t instr_len = 0;
            if (!glyph_cur.read_255u16(instr_len)) return false;
            const std::uint8_t* instr = nullptr;
            if (!instr_cur.read_bytes(instr_len, instr)) return false;

            if (have_bbox) {
                for (int k = 0; k < 4; ++k) {
                    if (!bbox_cur.read_i16(bbox[k])) return false;
                }
            } else if (n_points == 0) {
                for (int k = 0; k < 4; ++k) bbox[k] = 0;
            } else {
                std::int16_t xmin = xs[0], xmax = xs[0], ymin = ys[0], ymax = ys[0];
                for (std::size_t i = 1; i < n_points; ++i) {
                    xmin = std::min(xmin, xs[i]);
                    xmax = std::max(xmax, xs[i]);
                    ymin = std::min(ymin, ys[i]);
                    ymax = std::max(ymax, ys[i]);
                }
                bbox[0] = xmin;
                bbox[1] = ymin;
                bbox[2] = xmax;
                bbox[3] = ymax;
            }
            bool overlap = false;
            if (overlap_bitmap != nullptr && n_points > 0) {
                overlap = (overlap_bitmap[gi >> 3] &
                           static_cast<std::uint8_t>(0x80u >> (gi & 7u))) != 0;
            }

            record.reserve(10u + end_pts.size() * 2u + 2u + instr_len + n_points * 5u);
            append_i16(record, n_contours);
            for (int k = 0; k < 4; ++k) append_i16(record, bbox[k]);
            for (std::uint16_t ep : end_pts) append_u16(record, ep);
            append_u16(record, instr_len);
            record.insert(record.end(), instr, instr + instr_len);

            std::vector<std::uint8_t> out_flags(n_points, 0);
            std::vector<std::uint8_t> x_bytes;
            std::vector<std::uint8_t> y_bytes;
            x_bytes.reserve(n_points * 2u);
            y_bytes.reserve(n_points * 2u);
            std::int32_t px = 0;
            std::int32_t py = 0;
            for (std::size_t i = 0; i < n_points; ++i) {
                std::uint8_t f = on_curve[i] != 0 ? 0x01u : 0x00u;
                if (i == 0 && overlap) f |= 0x40u;
                const std::int32_t dx = static_cast<std::int32_t>(xs[i]) - px;
                const std::int32_t dy = static_cast<std::int32_t>(ys[i]) - py;
                px = xs[i];
                py = ys[i];
                if (dx == 0) {
                    f |= 0x10u;
                } else if (dx >= -255 && dx <= 255) {
                    f |= 0x02u;
                    if (dx > 0) f |= 0x10u;
                    x_bytes.push_back(static_cast<std::uint8_t>(dx > 0 ? dx : -dx));
                } else {
                    if (dx < -32768 || dx > 32767) return false;
                    const std::uint16_t u = static_cast<std::uint16_t>(static_cast<std::int16_t>(dx));
                    x_bytes.push_back(static_cast<std::uint8_t>(u >> 8));
                    x_bytes.push_back(static_cast<std::uint8_t>(u & 0xFFu));
                }
                if (dy == 0) {
                    f |= 0x20u;
                } else if (dy >= -255 && dy <= 255) {
                    f |= 0x04u;
                    if (dy > 0) f |= 0x20u;
                    y_bytes.push_back(static_cast<std::uint8_t>(dy > 0 ? dy : -dy));
                } else {
                    if (dy < -32768 || dy > 32767) return false;
                    const std::uint16_t u = static_cast<std::uint16_t>(static_cast<std::int16_t>(dy));
                    y_bytes.push_back(static_cast<std::uint8_t>(u >> 8));
                    y_bytes.push_back(static_cast<std::uint8_t>(u & 0xFFu));
                }
                out_flags[i] = f;
            }
            record.insert(record.end(), out_flags.begin(), out_flags.end());
            record.insert(record.end(), x_bytes.begin(), x_bytes.end());
            record.insert(record.end(), y_bytes.begin(), y_bytes.end());
        }
        if (!append_glyph_record(out.glyf, record)) return false;
        out.xmins[gi] = bbox[0];
        loca_offsets.push_back(static_cast<std::uint32_t>(out.glyf.size()));
    }

    const std::uint64_t expected_loca =
        (static_cast<std::uint64_t>(num_glyphs) + 1u) * (index_format == 0 ? 2u : 4u);
    if (expected_loca != static_cast<std::uint64_t>(loca_orig_length)) return false;
    if (index_format == 0 && out.glyf.size() > 131070u) return false;
    out.loca.reserve(static_cast<std::size_t>(expected_loca));
    for (std::uint32_t off : loca_offsets) {
        if (index_format == 0) {
            append_u16(out.loca, static_cast<std::uint16_t>(off / 2u));
        } else {
            out.loca.push_back(static_cast<std::uint8_t>((off >> 24) & 0xFFu));
            out.loca.push_back(static_cast<std::uint8_t>((off >> 16) & 0xFFu));
            out.loca.push_back(static_cast<std::uint8_t>((off >> 8) & 0xFFu));
            out.loca.push_back(static_cast<std::uint8_t>(off & 0xFFu));
        }
    }
    out.glyph_count = num_glyphs;
    return true;
}

// WOFF2 §5.4 hmtx 反向变换。
bool reconstruct_hmtx(const std::uint8_t* src, std::size_t size, std::uint16_t num_hmetrics,
                      const std::vector<std::int16_t>& xmins, std::vector<std::uint8_t>& out) {
    out.clear();
    if (src == nullptr || size < 1) return false;
    const std::uint8_t flags = src[0];
    if ((flags & 0xFCu) != 0) return false;
    const bool has_lsb_array = (flags & 0x01u) == 0;
    const bool has_left_side_array = (flags & 0x02u) == 0;
    if (has_lsb_array && has_left_side_array) return false;
    const std::size_t num_glyphs = xmins.size();
    if (num_glyphs > 65535u) return false;
    std::size_t nh = num_hmetrics;
    if (nh > num_glyphs) nh = num_glyphs;
    if (nh == 0) return false;
    const std::size_t n_side = num_glyphs - nh;
    const std::size_t expected = 1u + 2u * nh + (has_lsb_array ? 2u * nh : 0u) +
                                 (has_left_side_array ? 2u * n_side : 0u);
    if (expected != size) return false;

    Cursor c{src + 1, src + size};
    std::vector<std::uint16_t> advances(nh, 0);
    for (std::size_t i = 0; i < nh; ++i) {
        if (!c.read_u16(advances[i])) return false;
    }
    std::vector<std::int16_t> lsbs(nh, 0);
    if (has_lsb_array) {
        for (std::size_t i = 0; i < nh; ++i) {
            if (!c.read_i16(lsbs[i])) return false;
        }
    } else {
        for (std::size_t i = 0; i < nh; ++i) lsbs[i] = xmins[i];
    }
    std::vector<std::int16_t> side_bearings(n_side, 0);
    if (has_left_side_array) {
        for (std::size_t i = 0; i < n_side; ++i) {
            if (!c.read_i16(side_bearings[i])) return false;
        }
    } else {
        for (std::size_t i = 0; i < n_side; ++i) side_bearings[i] = xmins[nh + i];
    }
    const std::size_t out_size = 4u * nh + 2u * n_side;
    if (out_size > kMaxTableOutput) return false;
    out.reserve(out_size);
    for (std::size_t i = 0; i < nh; ++i) {
        append_u16(out, advances[i]);
        append_u16(out, static_cast<std::uint16_t>(lsbs[i]));
    }
    for (std::size_t i = 0; i < n_side; ++i) {
        append_u16(out, static_cast<std::uint16_t>(side_bearings[i]));
    }
    return true;
}

// 从未变换的 glyf/loca/head/maxp 直接读取每个字形的 xMin。
bool extract_xmins_untransformed(const std::vector<std::uint8_t>& glyf,
                                 const std::vector<std::uint8_t>& loca,
                                 const std::vector<std::uint8_t>& head,
                                 const std::vector<std::uint8_t>& maxp,
                                 std::vector<std::int16_t>& xmins) {
    xmins.clear();
    if (head.size() < 52 || maxp.size() < 6) return false;
    const std::uint16_t index_format = be16(head.data() + 50);
    if (index_format > 1) return false;
    const std::uint16_t num_glyphs = be16(maxp.data() + 4);
    const std::size_t need_loca =
        (static_cast<std::size_t>(num_glyphs) + 1u) * (index_format == 0 ? 2u : 4u);
    if (loca.size() < need_loca) return false;
    xmins.assign(num_glyphs, 0);
    auto loca_at = [&](std::size_t i) -> std::uint32_t {
        if (index_format == 0) return static_cast<std::uint32_t>(be16(loca.data() + 2 * i)) * 2u;
        return be32(loca.data() + 4 * i);
    };
    for (std::size_t g = 0; g < num_glyphs; ++g) {
        const std::uint32_t start = loca_at(g);
        const std::uint32_t stop = loca_at(g + 1);
        if (start > glyf.size() || stop > glyf.size() || stop < start) return false;
        if (start == stop) {
            xmins[g] = 0;
            continue;
        }
        if (glyf.size() - start < 10u || stop - start < 10u) return false;
        const std::uint16_t raw = be16(glyf.data() + start + 2);
        xmins[g] = static_cast<std::int16_t>(raw);
    }
    return true;
}

void write_search_params(std::vector<std::uint8_t>& out, std::size_t at, std::size_t num_tables) {
    std::uint16_t entry_selector = 0;
    while ((1u << (entry_selector + 1u)) <= num_tables) ++entry_selector;
    const std::uint16_t search_range =
        static_cast<std::uint16_t>(16u * (1u << entry_selector));
    const std::uint16_t range_shift =
        static_cast<std::uint16_t>(num_tables * 16u - search_range);
    write_u16(out, at, search_range);
    write_u16(out, at + 2, entry_selector);
    write_u16(out, at + 4, range_shift);
}

std::uint32_t table_checksum(const Entry& e) {
    std::uint32_t sum = 0;
    const std::size_t n = e.data.size();
    for (std::size_t p = 0; p < n; p += 4) {
        std::uint32_t word = 0;
        for (std::size_t k = 0; k < 4; ++k) {
            std::uint8_t b = 0;
            if (p + k < n) {
                b = e.data[p + k];
                if (e.tag == kTagHead && p + k >= 8 && p + k < 12) b = 0;
            }
            word = (word << 8) | b;
        }
        sum += word;
    }
    return sum;
}

std::vector<std::uint8_t> build_sfnt(std::uint32_t flavor, const std::vector<Entry>& entries) {
    const std::size_t n = entries.size();
    std::size_t total = 12u + 16u * n;
    for (const Entry& e : entries) total += (e.data.size() + 3u) & ~std::size_t(3u);
    std::vector<std::uint8_t> out(total, 0);
    write_u32(out, 0, flavor);
    write_u16(out, 4, static_cast<std::uint16_t>(n));
    write_search_params(out, 6, n);
    std::size_t off = 12u + 16u * n;
    for (std::size_t i = 0; i < n; ++i) {
        const Entry& e = entries[i];
        const std::size_t rec = 12u + 16u * i;
        write_u32(out, rec, e.tag);
        write_u32(out, rec + 4, table_checksum(e));
        write_u32(out, rec + 8, static_cast<std::uint32_t>(off));
        write_u32(out, rec + 12, static_cast<std::uint32_t>(e.data.size()));
        if (!e.data.empty()) std::memcpy(out.data() + off, e.data.data(), e.data.size());
        off += (e.data.size() + 3u) & ~std::size_t(3u);
    }
    // head.checkSumAdjustment 重算
    for (std::size_t i = 0; i < n; ++i) {
        if (entries[i].tag == kTagHead && entries[i].data.size() >= 12) {
            const std::size_t head_off = static_cast<std::size_t>(be32(out.data() + 12u + 16u * i + 8u));
            write_u32(out, head_off + 8, 0);
            std::uint32_t sum = 0;
            for (std::size_t p = 0; p + 4 <= out.size(); p += 4) sum += be32(out.data() + p);
            write_u32(out, head_off + 8, 0xB1B0AFBAu - sum);
            break;
        }
    }
    return out;
}

std::vector<std::uint8_t> build_ttc(const std::vector<Entry>& entries,
                                    const std::vector<FontEntry>& fonts) {
    const std::size_t nf = fonts.size();
    std::size_t cursor = 12u + 4u * nf;
    std::vector<std::size_t> font_offsets(nf, 0);
    for (std::size_t f = 0; f < nf; ++f) {
        font_offsets[f] = cursor;
        cursor += 12u + 16u * fonts[f].indices.size();
    }
    std::vector<std::size_t> entry_offsets(entries.size(), 0);
    for (std::size_t i = 0; i < entries.size(); ++i) {
        entry_offsets[i] = cursor;
        cursor += (entries[i].data.size() + 3u) & ~std::size_t(3u);
    }
    std::vector<std::uint8_t> out(cursor, 0);
    write_u32(out, 0, kTagTtcf);
    write_u32(out, 4, 0x00010000u);
    write_u32(out, 8, static_cast<std::uint32_t>(nf));
    for (std::size_t f = 0; f < nf; ++f) {
        write_u32(out, 12u + 4u * f, static_cast<std::uint32_t>(font_offsets[f]));
    }
    for (std::size_t f = 0; f < nf; ++f) {
        const std::size_t fo = font_offsets[f];
        const std::vector<std::uint32_t>& indices = fonts[f].indices;
        const std::size_t nt = indices.size();
        // 重建出的 sfnt 目录按 tag 升序（WOFF2 目录内的 glyf/loca 相邻约束只在解码时检查）。
        std::vector<std::uint32_t> ordered = indices;
        std::stable_sort(ordered.begin(), ordered.end(),
                         [&entries](std::uint32_t a, std::uint32_t b) {
                             return entries[a].tag < entries[b].tag;
                         });
        write_u32(out, fo, fonts[f].flavor);
        write_u16(out, fo + 4, static_cast<std::uint16_t>(nt));
        write_search_params(out, fo + 6, nt);
        for (std::size_t j = 0; j < nt; ++j) {
            const std::uint32_t idx = ordered[j];
            const std::size_t rec = fo + 12u + 16u * j;
            write_u32(out, rec, entries[idx].tag);
            write_u32(out, rec + 4, table_checksum(entries[idx]));
            write_u32(out, rec + 8, static_cast<std::uint32_t>(entry_offsets[idx]));
            write_u32(out, rec + 12, static_cast<std::uint32_t>(entries[idx].data.size()));
        }
    }
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (!entries[i].data.empty()) {
            std::memcpy(out.data() + entry_offsets[i], entries[i].data.data(),
                        entries[i].data.size());
        }
    }
    // 每个 face 按"自身目录 + 引用表"独立重算 head.checkSumAdjustment。
    std::vector<bool> head_adjusted(entries.size(), false);
    for (std::size_t f = 0; f < nf; ++f) {
        const std::size_t fo = font_offsets[f];
        const std::vector<std::uint32_t>& indices = fonts[f].indices;
        const std::size_t nt = indices.size();
        std::uint32_t sum = 0;
        const std::size_t dir_size = 12u + 16u * nt;
        for (std::size_t p = 0; p < dir_size; p += 4) {
            sum += be32(out.data() + fo + p);
        }
        for (std::uint32_t idx : indices) {
            sum += table_checksum(entries[idx]);
        }
        const std::uint32_t adjustment = 0xB1B0AFBAu - sum;
        for (std::uint32_t idx : indices) {
            if (entries[idx].tag == kTagHead && !head_adjusted[idx] &&
                entries[idx].data.size() >= 12) {
                write_u32(out, entry_offsets[idx] + 8, adjustment);
                head_adjusted[idx] = true;
            }
        }
    }
    return out;
}

struct ParsedFont {
    std::uint32_t flavor = 0;
    std::vector<std::uint32_t> indices;
    std::uint32_t glyf_idx = kNoIndex;
    std::uint32_t loca_idx = kNoIndex;
    std::uint32_t head_idx = kNoIndex;
    std::uint32_t hhea_idx = kNoIndex;
    std::uint32_t maxp_idx = kNoIndex;
};

std::uint32_t find_tag(const std::vector<Entry>& entries,
                       const std::vector<std::uint32_t>& indices, std::uint32_t tag) {
    for (std::uint32_t idx : indices) {
        if (entries[idx].tag == tag) return idx;
    }
    return kNoIndex;
}

Result<std::vector<std::uint8_t>> fail_parse() {
    return Unexpected<ErrorCode>(ErrorCode::ParseError);
}
Result<std::vector<std::uint8_t>> fail_range() {
    return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
}

Result<std::vector<std::uint8_t>> unwoff2_impl(const std::uint8_t* data, std::size_t size) {
    if (data == nullptr || size < 48) return fail_parse();
    if (be32(data) != 0x774F4632u) return fail_parse();
    const std::uint32_t flavor = be32(data + 4);
    const std::uint32_t declared_length = be32(data + 8);
    const std::uint16_t num_tables = be16(data + 12);
    const std::uint16_t reserved = be16(data + 14);
    const std::uint32_t total_compressed_size = be32(data + 20);
    const std::uint32_t meta_offset = be32(data + 28);
    const std::uint32_t meta_length = be32(data + 32);
    const std::uint32_t priv_offset = be32(data + 40);
    const std::uint32_t priv_length = be32(data + 44);
    if (reserved != 0 || num_tables == 0) return fail_parse();
    if (declared_length < 48 || declared_length > size) return fail_parse();
    if (meta_offset != 0 &&
        static_cast<std::uint64_t>(meta_offset) + meta_length > declared_length) {
        return fail_parse();
    }
    if (priv_offset != 0 &&
        static_cast<std::uint64_t>(priv_offset) + priv_length > declared_length) {
        return fail_parse();
    }

    Cursor dir{data + 48, data + declared_length};
    std::vector<Entry> entries;
    entries.reserve(num_tables);
    std::unordered_map<std::uint32_t, std::uint32_t> seen_tags;
    std::uint64_t total_stream = 0;
    for (std::uint16_t i = 0; i < num_tables; ++i) {
        std::uint8_t flag_byte = 0;
        if (!dir.read_u8(flag_byte)) return fail_parse();
        const std::uint8_t index = flag_byte & 0x3Fu;
        const std::uint8_t version = flag_byte >> 6;
        std::uint32_t tag_value = 0;
        if (index == 63) {
            const std::uint8_t* tp = nullptr;
            if (!dir.read_bytes(4, tp)) return fail_parse();
            tag_value = be32(tp);
        } else {
            tag_value = kKnownTags[index];
        }
        Entry e;
        e.tag = tag_value;
        if (!dir.read_u128(e.orig_length)) return fail_parse();
        if (tag_value == kTagGlyf || tag_value == kTagLoca) {
            if (version == 0) {
                e.transformed = true;
            } else if (version == 3) {
                e.transformed = false;
            } else {
                return fail_parse();
            }
        } else if (tag_value == kTagHmtx) {
            if (version == 0) {
                e.transformed = false;
            } else if (version == 1) {
                e.transformed = true;
            } else {
                return fail_parse();
            }
        } else {
            if (version != 0) return fail_parse();
        }
        if (e.transformed) {
            if (!dir.read_u128(e.transform_length)) return fail_parse();
        }
        if (tag_value == kTagLoca && e.transformed && e.transform_length != 0) return fail_parse();
        if (seen_tags.find(tag_value) != seen_tags.end()) return fail_parse();
        seen_tags.emplace(tag_value, i);
        const std::uint64_t stream_len = e.transformed ? e.transform_length : e.orig_length;
        if (stream_len > kMaxTotalStream) return fail_range();
        total_stream += stream_len;
        if (total_stream > kMaxTotalStream) return fail_range();
        entries.push_back(std::move(e));
    }
    const std::size_t dir_end = static_cast<std::size_t>(dir.p - data);

    bool is_collection = false;
    std::vector<FontEntry> raw_fonts;
    std::size_t comp_offset = dir_end;
    if (flavor == kTagTtcf) {
        is_collection = true;
        Cursor c{data + dir_end, data + declared_length};
        std::uint32_t ttc_version = 0;
        if (!c.read_u32(ttc_version)) return fail_parse();
        if (ttc_version != 0x00010000u && ttc_version != 0x00020000u) return fail_parse();
        std::uint16_t num_fonts = 0;
        if (!c.read_255u16(num_fonts) || num_fonts == 0) return fail_parse();
        for (std::uint32_t f = 0; f < num_fonts; ++f) {
            std::uint16_t font_num_tables = 0;
            if (!c.read_255u16(font_num_tables) || font_num_tables == 0) return fail_parse();
            FontEntry fe;
            if (!c.read_u32(fe.flavor)) return fail_parse();
            fe.indices.reserve(font_num_tables);
            std::unordered_set<std::uint32_t> used_indices;
            used_indices.reserve(font_num_tables);
            for (std::uint32_t j = 0; j < font_num_tables; ++j) {
                std::uint16_t tidx = 0;
                if (!c.read_255u16(tidx) || tidx >= num_tables) return fail_parse();
                if (!used_indices.insert(tidx).second) return fail_parse();
                fe.indices.push_back(tidx);
            }
            raw_fonts.push_back(std::move(fe));
        }
        if (ttc_version == 0x00020000u) {
            std::uint32_t dsig_tag = 0;
            std::uint32_t dsig_len = 0;
            std::uint32_t dsig_off = 0;
            if (!c.read_u32(dsig_tag) || !c.read_u32(dsig_len) || !c.read_u32(dsig_off)) {
                return fail_parse();
            }
            if (dsig_tag != 0 || dsig_len != 0 || dsig_off != 0) return fail_parse();
        }
        comp_offset = static_cast<std::size_t>(c.p - data);
        for (std::size_t i = 0; i < entries.size(); ++i) {
            if (entries[i].tag == kTagGlyf) {
                if (i + 1 >= entries.size() || entries[i + 1].tag != kTagLoca) return fail_parse();
                if (entries[i].transformed != entries[i + 1].transformed) return fail_parse();
            } else if (entries[i].tag == kTagLoca) {
                if (i == 0 || entries[i - 1].tag != kTagGlyf) return fail_parse();
            }
        }
    }

    if (total_compressed_size == 0) return fail_parse();
    if (static_cast<std::uint64_t>(comp_offset) + total_compressed_size > declared_length) {
        return fail_parse();
    }
    auto decomp_result = brotli_decode(data + comp_offset, total_compressed_size,
                                       static_cast<std::size_t>(total_stream));
    if (!decomp_result) {
        if (decomp_result.error() == ErrorCode::OutOfRange) return fail_range();
        return fail_parse();
    }
    std::vector<std::uint8_t> decompressed = std::move(*decomp_result);
    if (decompressed.size() != static_cast<std::size_t>(total_stream)) return fail_parse();

    std::size_t slice_off = 0;
    for (Entry& e : entries) {
        const std::size_t len = e.transformed ? static_cast<std::size_t>(e.transform_length)
                                              : static_cast<std::size_t>(e.orig_length);
        e.data.assign(decompressed.begin() + static_cast<std::ptrdiff_t>(slice_off),
                      decompressed.begin() + static_cast<std::ptrdiff_t>(slice_off + len));
        slice_off += len;
    }

    std::vector<ParsedFont> fonts;
    if (is_collection) {
        fonts.reserve(raw_fonts.size());
        for (FontEntry& fe : raw_fonts) {
            ParsedFont pf;
            pf.flavor = fe.flavor;
            pf.indices = std::move(fe.indices);
            fonts.push_back(std::move(pf));
        }
    } else {
        ParsedFont pf;
        pf.flavor = flavor;
        pf.indices.reserve(entries.size());
        for (std::uint32_t i = 0; i < entries.size(); ++i) pf.indices.push_back(i);
        fonts.push_back(std::move(pf));
    }
    for (ParsedFont& pf : fonts) {
        pf.glyf_idx = find_tag(entries, pf.indices, kTagGlyf);
        pf.loca_idx = find_tag(entries, pf.indices, kTagLoca);
        pf.head_idx = find_tag(entries, pf.indices, kTagHead);
        pf.hhea_idx = find_tag(entries, pf.indices, kTagHhea);
        pf.maxp_idx = find_tag(entries, pf.indices, kTagMaxp);
        const bool has_glyf = pf.glyf_idx != kNoIndex;
        const bool has_loca = pf.loca_idx != kNoIndex;
        if (has_glyf != has_loca) return fail_parse();
        if (has_glyf) {
            if (is_collection) {
                if (pf.loca_idx != pf.glyf_idx + 1u) return fail_parse();
            } else if (pf.loca_idx <= pf.glyf_idx) {
                return fail_parse();
            }
            if (entries[pf.glyf_idx].transformed != entries[pf.loca_idx].transformed) {
                return fail_parse();
            }
        }
    }

    std::vector<bool> glyf_done(entries.size(), false);
    for (const ParsedFont& pf : fonts) {
        if (pf.glyf_idx == kNoIndex || glyf_done[pf.glyf_idx]) continue;
        Entry& ge = entries[pf.glyf_idx];
        if (!ge.transformed) continue;
        Entry& le = entries[pf.loca_idx];
        GlyfReconstruction gr;
        if (!reconstruct_glyf(ge.data.data(), ge.data.size(), le.orig_length, gr)) {
            return fail_parse();
        }
        ge.data = std::move(gr.glyf);
        le.data = std::move(gr.loca);
        ge.xmins = std::move(gr.xmins);
        ge.xmins_valid = true;
        glyf_done[pf.glyf_idx] = true;
    }

    for (std::size_t hi = 0; hi < entries.size(); ++hi) {
        Entry& he = entries[hi];
        if (he.tag != kTagHmtx || !he.transformed) continue;
        const ParsedFont* ctx = nullptr;
        for (const ParsedFont& pf : fonts) {
            if (std::find(pf.indices.begin(), pf.indices.end(), static_cast<std::uint32_t>(hi)) ==
                pf.indices.end()) {
                continue;
            }
            if (pf.glyf_idx != kNoIndex) {
                ctx = &pf;
                break;
            }
            if (ctx == nullptr) ctx = &pf;
        }
        if (ctx == nullptr || ctx->glyf_idx == kNoIndex || ctx->hhea_idx == kNoIndex ||
            ctx->maxp_idx == kNoIndex || ctx->loca_idx == kNoIndex) {
            return fail_parse();
        }
        Entry& ge = entries[ctx->glyf_idx];
        if (!ge.xmins_valid) {
            if (ge.transformed || ctx->head_idx == kNoIndex) return fail_parse();
            if (!extract_xmins_untransformed(ge.data, entries[ctx->loca_idx].data,
                                             entries[ctx->head_idx].data,
                                             entries[ctx->maxp_idx].data, ge.xmins)) {
                return fail_parse();
            }
            ge.xmins_valid = true;
        }
        const std::vector<std::uint8_t>& hhea = entries[ctx->hhea_idx].data;
        const std::vector<std::uint8_t>& maxp = entries[ctx->maxp_idx].data;
        if (hhea.size() < 36 || maxp.size() < 6) return fail_parse();
        const std::uint16_t num_glyphs = be16(maxp.data() + 4);
        const std::uint16_t num_hmetrics = be16(hhea.data() + 34);
        if (ge.xmins.size() != num_glyphs) return fail_parse();
        std::vector<std::uint8_t> reconstructed;
        if (!reconstruct_hmtx(he.data.data(), he.data.size(), num_hmetrics, ge.xmins,
                              reconstructed)) {
            return fail_parse();
        }
        he.data = std::move(reconstructed);
    }

    std::vector<std::uint8_t> output;
    if (is_collection) {
        std::vector<FontEntry> build_fonts;
        build_fonts.reserve(fonts.size());
        for (const ParsedFont& pf : fonts) {
            FontEntry fe;
            fe.flavor = pf.flavor;
            fe.indices = pf.indices;
            build_fonts.push_back(std::move(fe));
        }
        output = build_ttc(entries, build_fonts);
    } else {
        output = build_sfnt(flavor, entries);
    }
    if (output.empty()) return fail_parse();
    return output;
}

}  // namespace

Result<std::vector<std::uint8_t>> unwoff2(const std::uint8_t* data,
                                          std::size_t size) noexcept {
    try {
        return unwoff2_impl(data, size);
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

}  // namespace termchart::font::parse::detail
