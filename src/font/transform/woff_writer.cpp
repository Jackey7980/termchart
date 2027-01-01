// woff_writer.cpp —— WOFF 1.0 / WOFF2 编码（WOFF2 glyf/loca 变换版 + null 回退）
#include "termchart/font/transform/woff_writer.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <utility>
#include <vector>

#include "src/font/transform/brotli_encode.hpp"
#include "src/font/transform/zlib_compress.hpp"

namespace termchart::font::transform {
namespace {

constexpr std::uint32_t kHeadTag = font_tag('h', 'e', 'a', 'd');
constexpr std::uint32_t kGlyfTag = font_tag('g', 'l', 'y', 'f');
constexpr std::uint32_t kLocaTag = font_tag('l', 'o', 'c', 'a');
constexpr std::uint32_t kHmtxTag = font_tag('h', 'm', 't', 'x');
constexpr std::uint32_t kMaxpTag = font_tag('m', 'a', 'x', 'p');
constexpr std::uint32_t kTtcfTag = font_tag('t', 't', 'c', 'f');
constexpr std::uint32_t kWoff1Signature = 0x774F4646u;  // 'wOFF'
constexpr std::uint32_t kWoff2Signature = 0x774F4632u;  // 'wOF2'

constexpr std::uint32_t kKnownTags[63] = {
    font_tag('c', 'm', 'a', 'p'), font_tag('h', 'e', 'a', 'd'), font_tag('h', 'h', 'e', 'a'),
    font_tag('h', 'm', 't', 'x'), font_tag('m', 'a', 'x', 'p'), font_tag('n', 'a', 'm', 'e'),
    font_tag('O', 'S', '/', '2'), font_tag('p', 'o', 's', 't'), font_tag('c', 'v', 't', ' '),
    font_tag('f', 'p', 'g', 'm'), font_tag('g', 'l', 'y', 'f'), font_tag('l', 'o', 'c', 'a'),
    font_tag('p', 'r', 'e', 'p'), font_tag('C', 'F', 'F', ' '), font_tag('V', 'O', 'R', 'G'),
    font_tag('E', 'B', 'D', 'T'), font_tag('E', 'B', 'L', 'C'), font_tag('g', 'a', 's', 'p'),
    font_tag('h', 'd', 'm', 'x'), font_tag('k', 'e', 'r', 'n'), font_tag('L', 'T', 'S', 'H'),
    font_tag('P', 'C', 'L', 'T'), font_tag('V', 'D', 'M', 'X'), font_tag('v', 'h', 'e', 'a'),
    font_tag('v', 'm', 't', 'x'), font_tag('B', 'A', 'S', 'E'), font_tag('G', 'D', 'E', 'F'),
    font_tag('G', 'P', 'O', 'S'), font_tag('G', 'S', 'U', 'B'), font_tag('E', 'B', 'S', 'C'),
    font_tag('J', 'S', 'T', 'F'), font_tag('M', 'A', 'T', 'H'), font_tag('C', 'B', 'D', 'T'),
    font_tag('C', 'B', 'L', 'C'), font_tag('C', 'O', 'L', 'R'), font_tag('C', 'P', 'A', 'L'),
    font_tag('S', 'V', 'G', ' '), font_tag('s', 'b', 'i', 'x'), font_tag('a', 'c', 'n', 't'),
    font_tag('a', 'v', 'a', 'r'), font_tag('b', 'd', 'a', 't'), font_tag('b', 'l', 'o', 'c'),
    font_tag('b', 's', 'l', 'n'), font_tag('c', 'v', 'a', 'r'), font_tag('f', 'd', 's', 'c'),
    font_tag('f', 'e', 'a', 't'), font_tag('f', 'm', 't', 'x'), font_tag('f', 'v', 'a', 'r'),
    font_tag('g', 'v', 'a', 'r'), font_tag('h', 's', 't', 'y'), font_tag('j', 'u', 's', 't'),
    font_tag('l', 'c', 'a', 'r'), font_tag('m', 'o', 'r', 't'), font_tag('m', 'o', 'r', 'x'),
    font_tag('o', 'p', 'b', 'd'), font_tag('p', 'r', 'o', 'p'), font_tag('t', 'r', 'a', 'k'),
    font_tag('Z', 'a', 'p', 'f'), font_tag('S', 'i', 'l', 'f'), font_tag('G', 'l', 'a', 't'),
    font_tag('G', 'l', 'o', 'c'), font_tag('F', 'e', 'a', 't'), font_tag('S', 'i', 'l', 'l'),
};

std::uint16_t be16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::uint32_t be32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

void put16(std::vector<std::uint8_t>& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v >> 8));
    out.push_back(static_cast<std::uint8_t>(v));
}

void put32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>(v >> 24));
    out.push_back(static_cast<std::uint8_t>(v >> 16));
    out.push_back(static_cast<std::uint8_t>(v >> 8));
    out.push_back(static_cast<std::uint8_t>(v));
}

void write16_at(std::vector<std::uint8_t>& out, std::size_t pos, std::uint16_t v) {
    out[pos] = static_cast<std::uint8_t>(v >> 8);
    out[pos + 1] = static_cast<std::uint8_t>(v);
}

void write32_at(std::vector<std::uint8_t>& out, std::size_t pos, std::uint32_t v) {
    out[pos] = static_cast<std::uint8_t>(v >> 24);
    out[pos + 1] = static_cast<std::uint8_t>(v >> 16);
    out[pos + 2] = static_cast<std::uint8_t>(v >> 8);
    out[pos + 3] = static_cast<std::uint8_t>(v);
}

std::size_t align4(std::size_t n) noexcept { return (n + 3u) & ~static_cast<std::size_t>(3u); }

int known_tag_index(std::uint32_t tag) noexcept {
    for (int i = 0; i < 63; ++i) {
        if (kKnownTags[i] == tag) {
            return i;
        }
    }
    return -1;
}

struct OutTable {
    std::uint32_t tag = 0;
    std::uint32_t checksum = 0;
    std::vector<std::uint8_t> data{};
};

// 解析 write_sfnt / write_ttc 产出的规范 sfnt 目录（已排序）。仅用于读取刚写出的字节。
Result<std::vector<OutTable>> parse_generated_sfnt(const std::vector<std::uint8_t>& sfnt,
                                                   std::size_t base) {
    if (sfnt.size() < base + 12) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint16_t n = be16(sfnt.data() + base + 4);
    if (sfnt.size() < base + 12 + 16u * n) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<OutTable> out;
    out.reserve(n);
    for (std::uint32_t i = 0; i < n; ++i) {
        const std::uint8_t* rec = sfnt.data() + base + 12 + 16u * i;
        const std::uint32_t tag = be32(rec);
        const std::uint32_t checksum = be32(rec + 4);
        const std::uint32_t off = be32(rec + 8);
        const std::uint32_t len = be32(rec + 12);
        if (len != 0 && (off > sfnt.size() || len > sfnt.size() - off)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        OutTable t;
        t.tag = tag;
        t.checksum = checksum;
        if (len != 0) {
            t.data.assign(sfnt.begin() + static_cast<std::ptrdiff_t>(off),
                          sfnt.begin() + static_cast<std::ptrdiff_t>(off + len));
        }
        out.push_back(std::move(t));
    }
    return out;
}

void font_version_from_tables(const std::vector<OutTable>& tables, std::uint16_t& major,
                              std::uint16_t& minor) noexcept {
    major = 0;
    minor = 0;
    for (const OutTable& t : tables) {
        if (t.tag == kHeadTag && t.data.size() >= 8) {
            major = be16(t.data.data() + 4);
            minor = be16(t.data.data() + 6);
            return;
        }
    }
}

}  // namespace

Result<std::vector<std::uint8_t>> write_woff(std::uint32_t flavor,
                                             const std::vector<SfntTable>& tables,
                                             const SfntWriteOptions& options) noexcept {
    try {
        auto sfnt = write_sfnt(flavor, tables, options);
        if (!sfnt.has_value()) {
            return Unexpected<ErrorCode>(sfnt.error());
        }
        auto parsed = parse_generated_sfnt(*sfnt, 0);
        if (!parsed.has_value()) {
            return Unexpected<ErrorCode>(parsed.error());
        }
        const std::vector<OutTable>& out_tables = *parsed;
        const std::size_t n = out_tables.size();
        if (n == 0 || n > 0xFFFFu) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }
        for (const OutTable& t : out_tables) {
            if (t.data.empty()) {
                return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
            }
        }
        struct EncEntry {
            std::uint32_t tag = 0;
            std::uint32_t checksum = 0;
            std::uint32_t offset = 0;
            std::uint32_t comp_length = 0;
            std::uint32_t orig_length = 0;
            std::vector<std::uint8_t> stored{};
        };
        std::vector<EncEntry> entries;
        entries.reserve(n);
        std::size_t cursor = 44 + 20 * n;
        for (const OutTable& t : out_tables) {
            EncEntry e;
            e.tag = t.tag;
            e.checksum = t.checksum;
            e.orig_length = static_cast<std::uint32_t>(t.data.size());
            auto compressed = detail::zlib_compress(t.data.data(), t.data.size());
            if (compressed.size() < t.data.size()) {
                e.comp_length = static_cast<std::uint32_t>(compressed.size());
                e.stored = std::move(compressed);
            } else {
                e.comp_length = e.orig_length;
                e.stored = t.data;
            }
            if (cursor > 0xFFFFFFFFu) {
                return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
            }
            e.offset = static_cast<std::uint32_t>(cursor);
            cursor += align4(e.stored.size());
            entries.push_back(std::move(e));
        }
        if (cursor > 0xFFFFFFFFu) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }
        std::vector<std::uint8_t> out(cursor, 0);
        std::uint16_t major = 0;
        std::uint16_t minor = 0;
        font_version_from_tables(out_tables, major, minor);
        write32_at(out, 0, kWoff1Signature);
        write32_at(out, 4, flavor);
        write32_at(out, 8, static_cast<std::uint32_t>(cursor));
        write16_at(out, 12, static_cast<std::uint16_t>(n));
        write16_at(out, 14, 0);
        write32_at(out, 16, static_cast<std::uint32_t>(sfnt->size()));
        write16_at(out, 20, major);
        write16_at(out, 22, minor);
        // 24..43：metaOffset/metaLength/metaOrigLength/privOffset/privLength 全 0。
        for (std::size_t i = 0; i < n; ++i) {
            const EncEntry& e = entries[i];
            const std::size_t rec = 44 + 20 * i;
            write32_at(out, rec, e.tag);
            write32_at(out, rec + 4, e.offset);
            write32_at(out, rec + 8, e.comp_length);
            write32_at(out, rec + 12, e.orig_length);
            write32_at(out, rec + 16, e.checksum);
            if (!e.stored.empty()) {
                std::memcpy(out.data() + e.offset, e.stored.data(), e.stored.size());
            }
        }
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> to_woff(const std::uint8_t* data, std::size_t size,
                                          std::uint32_t face_index,
                                          const SfntWriteOptions& options) noexcept {
    std::uint32_t flavor = 0;
    auto tables = read_tables(data, size, face_index, &flavor);
    if (!tables.has_value()) {
        return Unexpected<ErrorCode>(tables.error());
    }
    return write_woff(flavor, *tables, options);
}

namespace {

// UIntBase128：大端 7 位分组，末字节最高位 0。
void put_u128(std::vector<std::uint8_t>& out, std::uint32_t v) {
    std::uint8_t buf[5];
    int n = 0;
    do {
        buf[n++] = static_cast<std::uint8_t>(v & 0x7Fu);
        v >>= 7;
    } while (v != 0);
    for (int i = n - 1; i >= 0; --i) {
        out.push_back(static_cast<std::uint8_t>(buf[i] | (i > 0 ? 0x80u : 0u)));
    }
}

// 255UInt16：WOFF2 压缩无符号 16 位整数编码。
void put_255u16(std::vector<std::uint8_t>& out, std::uint16_t v) {
    if (v < 253) {
        out.push_back(static_cast<std::uint8_t>(v));
    } else if (v < 506) {
        out.push_back(255);
        out.push_back(static_cast<std::uint8_t>(v - 253));
    } else if (v < 762) {
        out.push_back(254);
        out.push_back(static_cast<std::uint8_t>(v - 506));
    } else {
        out.push_back(253);
        out.push_back(static_cast<std::uint8_t>(v >> 8));
        out.push_back(static_cast<std::uint8_t>(v));
    }
}

// ── WOFF2 glyf/loca 变换版编码（W3C REC 2024-08-08 §5.1/§5.2）──────────────
//
// 输入原始 glyf/loca 表字节与 head.indexToLocFormat / maxp.numGlyphs；成功时
// 产出 transformVersion 0 的 glyf 变换流（loca 的 transformLength 固定为 0，
// 由调用方设置）。任何无法无损编码的结构（坏 loca / 坏字形头 / 坐标超限等）
// 返回 false，由调用方回退 null transform（version 3），不输出半成品坏表。
bool encode_glyf_transform(const std::vector<std::uint8_t>& glyf,
                           const std::vector<std::uint8_t>& loca,
                           std::uint16_t index_format,
                           std::uint16_t num_glyphs,
                           std::vector<std::uint8_t>& out_transform) noexcept {
    out_transform.clear();
    if (num_glyphs == 0 || glyf.empty() || loca.empty() || index_format > 1) {
        return false;
    }
    const std::size_t entries = static_cast<std::size_t>(num_glyphs) + 1;
    const std::size_t loca_need = entries * (index_format == 0 ? 2u : 4u);
    if (loca.size() < loca_need) {
        return false;
    }
    std::vector<std::uint64_t> offsets(entries, 0);
    for (std::size_t i = 0; i < entries; ++i) {
        offsets[i] = index_format == 0
                         ? static_cast<std::uint64_t>(be16(loca.data() + 2 * i)) * 2u
                         : static_cast<std::uint64_t>(be32(loca.data() + 4 * i));
        if (offsets[i] > glyf.size()) {
            return false;
        }
        if (i > 0 && offsets[i] < offsets[i - 1]) {
            return false;
        }
    }

    std::vector<std::uint8_t> n_contours;
    std::vector<std::uint8_t> n_points;
    std::vector<std::uint8_t> flag_stream;
    std::vector<std::uint8_t> glyph_stream;
    std::vector<std::uint8_t> comp_stream;
    std::vector<std::uint8_t> instr_stream;
    const std::size_t bbox_bitmap_size = ((static_cast<std::size_t>(num_glyphs) + 31) >> 5) << 2;
    std::vector<std::uint8_t> bbox_bitmap(bbox_bitmap_size, 0);
    std::vector<std::uint8_t> bbox_values;
    const std::size_t overlap_bitmap_size = (static_cast<std::size_t>(num_glyphs) + 7) >> 3;
    std::vector<std::uint8_t> overlap_bitmap(overlap_bitmap_size, 0);
    bool has_overlap = false;

    auto set_bit = [](std::vector<std::uint8_t>& bitmap, std::size_t index) {
        bitmap[index >> 3] |= static_cast<std::uint8_t>(0x80u >> (index & 7u));
    };

    for (std::size_t gi = 0; gi < num_glyphs; ++gi) {
        const std::size_t begin = static_cast<std::size_t>(offsets[gi]);
        const std::size_t end = static_cast<std::size_t>(offsets[gi + 1]);
        if (begin == end) {
            put16(n_contours, 0);
            continue;
        }
        if (end - begin < 10) {
            return false;
        }
        const std::uint8_t* p = glyf.data() + begin;
        const std::size_t len = end - begin;
        const std::int16_t nc = static_cast<std::int16_t>(be16(p));
        if (nc == 0) {
            put16(n_contours, 0);
            continue;
        }
        put16(n_contours, static_cast<std::uint16_t>(nc));
        const std::int16_t bbox[4] = {
            static_cast<std::int16_t>(be16(p + 2)), static_cast<std::int16_t>(be16(p + 4)),
            static_cast<std::int16_t>(be16(p + 6)), static_cast<std::int16_t>(be16(p + 8))};

        if (nc > 0) {
            const std::size_t nc_count = static_cast<std::size_t>(nc);
            if (10 + nc_count * 2 + 2 > len) {
                return false;
            }
            std::vector<std::uint16_t> end_pts(nc_count, 0);
            std::size_t cursor = 10;
            for (std::size_t c = 0; c < nc_count; ++c) {
                end_pts[c] = be16(p + cursor);
                cursor += 2;
                if (c > 0 && end_pts[c] <= end_pts[c - 1]) {
                    return false;
                }
            }
            const std::uint32_t n_pts =
                static_cast<std::uint32_t>(end_pts.back()) + 1u;
            if (n_pts == 0 || n_pts > 65535u) {
                return false;
            }
            const std::uint16_t instr_len = be16(p + cursor);
            cursor += 2;
            if (cursor + instr_len > len) {
                return false;
            }
            const std::uint8_t* instr = p + cursor;
            cursor += instr_len;
            // glyf flags（含 REPEAT）与坐标增量 -> 绝对坐标。
            std::vector<std::uint8_t> glyf_flags;
            glyf_flags.reserve(n_pts);
            while (glyf_flags.size() < n_pts) {
                if (cursor >= len) {
                    return false;
                }
                const std::uint8_t f = p[cursor++];
                glyf_flags.push_back(f);
                if ((f & 0x08u) != 0) {
                    if (cursor >= len) {
                        return false;
                    }
                    const std::uint8_t rep = p[cursor++];
                    for (std::uint16_t r = 0; r < rep && glyf_flags.size() < n_pts; ++r) {
                        glyf_flags.push_back(f);
                    }
                }
            }
            if (glyf_flags.size() != n_pts) {
                return false;
            }
            std::vector<std::int32_t> xs(n_pts, 0);
            std::vector<std::int32_t> ys(n_pts, 0);
            std::int32_t x = 0;
            for (std::uint32_t k = 0; k < n_pts; ++k) {
                const std::uint8_t f = glyf_flags[k];
                if ((f & 0x02u) != 0) {
                    if (cursor >= len) {
                        return false;
                    }
                    const int dx = p[cursor++];
                    x += (f & 0x10u) != 0 ? dx : -dx;
                } else if ((f & 0x10u) == 0) {
                    if (cursor + 2 > len) {
                        return false;
                    }
                    x += static_cast<std::int16_t>(be16(p + cursor));
                    cursor += 2;
                }
                xs[k] = x;
            }
            std::int32_t y = 0;
            for (std::uint32_t k = 0; k < n_pts; ++k) {
                const std::uint8_t f = glyf_flags[k];
                if ((f & 0x04u) != 0) {
                    if (cursor >= len) {
                        return false;
                    }
                    const int dy = p[cursor++];
                    y += (f & 0x20u) != 0 ? dy : -dy;
                } else if ((f & 0x20u) == 0) {
                    if (cursor + 2 > len) {
                        return false;
                    }
                    y += static_cast<std::int16_t>(be16(p + cursor));
                    cursor += 2;
                }
                ys[k] = y;
            }
            // nPointsStream：逐轮廓点数（255UInt16）。
            std::size_t prev_end = 0;
            for (std::size_t c = 0; c < nc_count; ++c) {
                const std::size_t cnt = static_cast<std::size_t>(end_pts[c]) + 1 - prev_end;
                if (cnt == 0 || cnt > 65535u) {
                    return false;
                }
                put_255u16(n_points, static_cast<std::uint16_t>(cnt));
                prev_end = static_cast<std::size_t>(end_pts[c]) + 1;
            }
            // flagStream + glyphStream：三元组增量编码（WOFF2 §5.2）。
            std::int32_t prev_x = 0;
            std::int32_t prev_y = 0;
            for (std::uint32_t k = 0; k < n_pts; ++k) {
                const std::int32_t dx = xs[k] - prev_x;
                const std::int32_t dy = ys[k] - prev_y;
                prev_x = xs[k];
                prev_y = ys[k];
                const std::uint8_t on_curve_bit =
                    (glyf_flags[k] & 0x01u) != 0 ? 0u : 0x80u;
                const std::uint32_t ax = static_cast<std::uint32_t>(dx < 0 ? -dx : dx);
                const std::uint32_t ay = static_cast<std::uint32_t>(dy < 0 ? -dy : dy);
                const std::uint8_t x_sign = dx < 0 ? 0u : 1u;
                const std::uint8_t y_sign = dy < 0 ? 0u : 1u;
                const std::uint8_t xy_sign = static_cast<std::uint8_t>(x_sign + 2u * y_sign);
                if (dx == 0 && ay < 1280) {
                    const std::uint8_t code =
                        static_cast<std::uint8_t>(((ay & 0xF00u) >> 7) + y_sign);
                    flag_stream.push_back(static_cast<std::uint8_t>(on_curve_bit | code));
                    glyph_stream.push_back(static_cast<std::uint8_t>(ay & 0xFFu));
                } else if (dy == 0 && ax < 1280) {
                    const std::uint8_t code =
                        static_cast<std::uint8_t>(10u + ((ax & 0xF00u) >> 7) + x_sign);
                    flag_stream.push_back(static_cast<std::uint8_t>(on_curve_bit | code));
                    glyph_stream.push_back(static_cast<std::uint8_t>(ax & 0xFFu));
                } else if (ax < 65 && ay < 65) {
                    const std::uint8_t code = static_cast<std::uint8_t>(
                        20u + ((ax - 1u) & 0x30u) + (((ay - 1u) & 0x30u) >> 2) + xy_sign);
                    flag_stream.push_back(static_cast<std::uint8_t>(on_curve_bit | code));
                    glyph_stream.push_back(static_cast<std::uint8_t>(
                        (((ax - 1u) & 0x0Fu) << 4) | ((ay - 1u) & 0x0Fu)));
                } else if (ax < 769 && ay < 769) {
                    const std::uint8_t code = static_cast<std::uint8_t>(
                        84u + 12u * (((ax - 1u) & 0x300u) >> 8) +
                        (((ay - 1u) & 0x300u) >> 6) + xy_sign);
                    flag_stream.push_back(static_cast<std::uint8_t>(on_curve_bit | code));
                    glyph_stream.push_back(static_cast<std::uint8_t>((ax - 1u) & 0xFFu));
                    glyph_stream.push_back(static_cast<std::uint8_t>((ay - 1u) & 0xFFu));
                } else if (ax < 4096 && ay < 4096) {
                    flag_stream.push_back(
                        static_cast<std::uint8_t>(on_curve_bit | (120u + xy_sign)));
                    glyph_stream.push_back(static_cast<std::uint8_t>(ax >> 4));
                    glyph_stream.push_back(
                        static_cast<std::uint8_t>(((ax & 0x0Fu) << 4) | (ay >> 8)));
                    glyph_stream.push_back(static_cast<std::uint8_t>(ay & 0xFFu));
                } else {
                    if (ax > 0xFFFFu || ay > 0xFFFFu) {
                        return false;
                    }
                    flag_stream.push_back(
                        static_cast<std::uint8_t>(on_curve_bit | (124u + xy_sign)));
                    glyph_stream.push_back(static_cast<std::uint8_t>(ax >> 8));
                    glyph_stream.push_back(static_cast<std::uint8_t>(ax & 0xFFu));
                    glyph_stream.push_back(static_cast<std::uint8_t>(ay >> 8));
                    glyph_stream.push_back(static_cast<std::uint8_t>(ay & 0xFFu));
                }
            }
            put_255u16(glyph_stream, instr_len);
            instr_stream.insert(instr_stream.end(), instr, instr + instr_len);
            // 简单字形：b 包围盒与点集不符时显式写 bboxStream；相等则省略
            // （解码端由点集重算，与 fontTools 行为一致）。
            std::int32_t min_x = xs[0], max_x = xs[0], min_y = ys[0], max_y = ys[0];
            for (std::uint32_t k = 1; k < n_pts; ++k) {
                min_x = std::min(min_x, xs[k]);
                max_x = std::max(max_x, xs[k]);
                min_y = std::min(min_y, ys[k]);
                max_y = std::max(max_y, ys[k]);
            }
            if (min_x != bbox[0] || min_y != bbox[1] || max_x != bbox[2] ||
                max_y != bbox[3]) {
                set_bit(bbox_bitmap, gi);
                put16(bbox_values, static_cast<std::uint16_t>(bbox[0]));
                put16(bbox_values, static_cast<std::uint16_t>(bbox[1]));
                put16(bbox_values, static_cast<std::uint16_t>(bbox[2]));
                put16(bbox_values, static_cast<std::uint16_t>(bbox[3]));
            }
            if ((glyf_flags[0] & 0x40u) != 0) {  // OVERLAP_SIMPLE
                set_bit(overlap_bitmap, gi);
                has_overlap = true;
            }
        } else {
            // 复合字形：分量记录原样写入 compositeStream（含 flags/gid/args/scale），
            // 指令长度入 glyphStream、指令字节入 instructionStream。
            std::size_t cursor = 10;
            bool have_instr = false;
            bool closed = false;
            for (int guard = 0; guard < 512; ++guard) {
                if (cursor + 4 > len) {
                    return false;
                }
                const std::uint16_t cflags = be16(p + cursor);
                const std::size_t rec_begin = cursor;
                cursor += 4;
                const bool words = (cflags & 0x0001u) != 0;
                cursor += words ? 4u : 2u;
                if ((cflags & 0x0008u) != 0) {
                    cursor += 2;
                } else if ((cflags & 0x0040u) != 0) {
                    cursor += 4;
                } else if ((cflags & 0x0080u) != 0) {
                    cursor += 8;
                }
                if (cursor > len) {
                    return false;
                }
                comp_stream.insert(comp_stream.end(), p + rec_begin, p + cursor);
                if ((cflags & 0x0100u) != 0) {
                    have_instr = true;
                }
                if ((cflags & 0x0020u) == 0) {
                    closed = true;
                    break;
                }
            }
            if (!closed) {
                return false;
            }
            if (have_instr) {
                if (cursor + 2 > len) {
                    return false;
                }
                const std::uint16_t instr_len = be16(p + cursor);
                cursor += 2;
                if (cursor + instr_len > len) {
                    return false;
                }
                put_255u16(glyph_stream, instr_len);
                instr_stream.insert(instr_stream.end(), p + cursor, p + cursor + instr_len);
            }
            set_bit(bbox_bitmap, gi);
            put16(bbox_values, static_cast<std::uint16_t>(bbox[0]));
            put16(bbox_values, static_cast<std::uint16_t>(bbox[1]));
            put16(bbox_values, static_cast<std::uint16_t>(bbox[2]));
            put16(bbox_values, static_cast<std::uint16_t>(bbox[3]));
        }
    }

    const std::size_t bbox_size = bbox_bitmap.size() + bbox_values.size();
    const std::size_t total = 36u + n_contours.size() + n_points.size() +
                              flag_stream.size() + glyph_stream.size() + comp_stream.size() +
                              bbox_size + instr_stream.size() +
                              (has_overlap ? overlap_bitmap.size() : 0u);
    out_transform.reserve(total);
    put16(out_transform, 0);  // version
    put16(out_transform, has_overlap ? 1u : 0u);  // optionFlags bit0 = overlapSimpleBitmap
    put16(out_transform, num_glyphs);
    put16(out_transform, index_format);
    put32(out_transform, static_cast<std::uint32_t>(n_contours.size()));
    put32(out_transform, static_cast<std::uint32_t>(n_points.size()));
    put32(out_transform, static_cast<std::uint32_t>(flag_stream.size()));
    put32(out_transform, static_cast<std::uint32_t>(glyph_stream.size()));
    put32(out_transform, static_cast<std::uint32_t>(comp_stream.size()));
    put32(out_transform, static_cast<std::uint32_t>(bbox_size));
    put32(out_transform, static_cast<std::uint32_t>(instr_stream.size()));
    out_transform.insert(out_transform.end(), n_contours.begin(), n_contours.end());
    out_transform.insert(out_transform.end(), n_points.begin(), n_points.end());
    out_transform.insert(out_transform.end(), flag_stream.begin(), flag_stream.end());
    out_transform.insert(out_transform.end(), glyph_stream.begin(), glyph_stream.end());
    out_transform.insert(out_transform.end(), comp_stream.begin(), comp_stream.end());
    out_transform.insert(out_transform.end(), bbox_bitmap.begin(), bbox_bitmap.end());
    out_transform.insert(out_transform.end(), bbox_values.begin(), bbox_values.end());
    out_transform.insert(out_transform.end(), instr_stream.begin(), instr_stream.end());
    if (has_overlap) {
        out_transform.insert(out_transform.end(), overlap_bitmap.begin(), overlap_bitmap.end());
    }
    return true;
}

struct W2Entry {
    std::uint32_t tag = 0;
    std::vector<std::uint8_t> data{};
    std::uint32_t orig_length = 0;  // 目录 origLength；变换版为原始表长度
    bool transformed = false;       // glyf/loca 变换版（transformVersion 0）
};

// 变换版 loca 必须紧跟 glyf 进入表目录（WOFF2 规范）。
void reorder_loca_after_glyf(std::vector<W2Entry>& entries) {
    std::size_t gi = entries.size();
    std::size_t li = entries.size();
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].tag == kGlyfTag) gi = i;
        if (entries[i].tag == kLocaTag) li = i;
    }
    if (gi == entries.size() || li == entries.size() || li == gi + 1) {
        return;
    }
    W2Entry loca_entry = std::move(entries[li]);
    entries.erase(entries.begin() + static_cast<std::ptrdiff_t>(li));
    if (li < gi) {
        --gi;
    }
    entries.insert(entries.begin() + static_cast<std::ptrdiff_t>(gi + 1),
                   std::move(loca_entry));
}

// 对表集合尝试 glyf/loca 变换版编码（就地为 glyf 条目写入变换流、loca 条目清空
// 数据并保留原始长度）；缺表/不可编码时保持 null transform（version 3）。
void apply_glyf_loca_transform(std::vector<W2Entry>& entries) {
    std::size_t gi = entries.size();
    std::size_t li = entries.size();
    const W2Entry* head = nullptr;
    const W2Entry* maxp = nullptr;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].tag == kGlyfTag) {
            gi = i;
        } else if (entries[i].tag == kLocaTag) {
            li = i;
        } else if (entries[i].tag == kHeadTag) {
            head = &entries[i];
        } else if (entries[i].tag == kMaxpTag) {
            maxp = &entries[i];
        }
    }
    if (gi == entries.size() || li == entries.size() || head == nullptr ||
        maxp == nullptr || entries[gi].transformed || entries[li].transformed) {
        return;
    }
    if (head->data.size() < 54 || maxp->data.size() < 6) {
        return;
    }
    const std::int16_t index_format = static_cast<std::int16_t>(be16(head->data.data() + 50));
    if (index_format < 0 || index_format > 1) {
        return;
    }
    const std::uint16_t num_glyphs = be16(maxp->data.data() + 4);
    std::vector<std::uint8_t> transform;
    if (!encode_glyf_transform(entries[gi].data, entries[li].data,
                               static_cast<std::uint16_t>(index_format), num_glyphs,
                               transform)) {
        return;
    }
    entries[gi].orig_length = static_cast<std::uint32_t>(entries[gi].data.size());
    entries[gi].data = std::move(transform);
    entries[gi].transformed = true;
    entries[li].orig_length = static_cast<std::uint32_t>(entries[li].data.size());
    entries[li].data.clear();
    entries[li].transformed = true;
    reorder_loca_after_glyf(entries);
}

std::uint32_t w2_orig_length(const W2Entry& e) noexcept {
    return e.orig_length != 0 ? e.orig_length : static_cast<std::uint32_t>(e.data.size());
}

std::uint32_t stream_align4(std::size_t n) noexcept {
    return static_cast<std::uint32_t>((n + 3u) & ~static_cast<std::size_t>(3u));
}

Result<std::vector<std::uint8_t>> assemble_woff2(std::uint32_t flavor,
                                                 const std::vector<W2Entry>& entries,
                                                 const std::vector<std::uint8_t>& collection_blob,
                                                 std::uint32_t total_sfnt_size) {
    if (entries.empty() || entries.size() > 0xFFFFu) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    std::vector<std::uint8_t> dir;
    std::vector<std::uint8_t> raw;
    std::size_t raw_size = 0;
    for (const W2Entry& e : entries) {
        raw_size += e.data.size();
    }
    raw.reserve(raw_size);
    dir.reserve(entries.size() * 6);
    for (const W2Entry& e : entries) {
        const int idx = known_tag_index(e.tag);
        std::uint8_t version = 0;
        if (e.tag == kGlyfTag || e.tag == kLocaTag) {
            version = e.transformed ? 0 : 3;  // 变换版 / null transform
        }
        if (idx < 0) {
            dir.push_back(static_cast<std::uint8_t>((version << 6) | 63u));
            put32(dir, e.tag);
        } else {
            dir.push_back(static_cast<std::uint8_t>((version << 6) | static_cast<unsigned>(idx)));
        }
        put_u128(dir, w2_orig_length(e));
        if (e.transformed) {
            // 变换版表：origLength 之后写 transformLength（loca 恒 0）。
            put_u128(dir, static_cast<std::uint32_t>(e.data.size()));
        }
        raw.insert(raw.end(), e.data.begin(), e.data.end());
    }
    auto compressed = detail::brotli_encode(raw.data(), raw.size());
    if (compressed.empty() || compressed.size() > 0xFFFFFFFFu) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    std::uint16_t major = 0;
    std::uint16_t minor = 0;
    for (const W2Entry& e : entries) {
        if (e.tag == kHeadTag && e.data.size() >= 8) {
            major = be16(e.data.data() + 4);
            minor = be16(e.data.data() + 6);
            break;
        }
    }
    const std::size_t total_len =
        48u + dir.size() + collection_blob.size() + compressed.size();
    if (total_len > 0xFFFFFFFFu) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    std::vector<std::uint8_t> out;
    out.reserve(total_len);
    put32(out, kWoff2Signature);
    put32(out, flavor);
    put32(out, static_cast<std::uint32_t>(total_len));
    put16(out, static_cast<std::uint16_t>(entries.size()));
    put16(out, 0);  // reserved
    put32(out, total_sfnt_size);
    put32(out, static_cast<std::uint32_t>(compressed.size()));
    put16(out, major);
    put16(out, minor);
    put32(out, 0);  // metaOffset
    put32(out, 0);  // metaLength
    put32(out, 0);  // metaOrigLength
    put32(out, 0);  // privOffset
    put32(out, 0);  // privLength
    out.insert(out.end(), dir.begin(), dir.end());
    out.insert(out.end(), collection_blob.begin(), collection_blob.end());
    out.insert(out.end(), compressed.begin(), compressed.end());
    return out;
}

}  // namespace

Result<std::vector<std::uint8_t>> write_woff2(std::uint32_t flavor,
                                              const std::vector<SfntTable>& tables,
                                              const SfntWriteOptions& options) noexcept {
    try {
        auto sfnt = write_sfnt(flavor, tables, options);
        if (!sfnt.has_value()) {
            return Unexpected<ErrorCode>(sfnt.error());
        }
        auto parsed = parse_generated_sfnt(*sfnt, 0);
        if (!parsed.has_value()) {
            return Unexpected<ErrorCode>(parsed.error());
        }
        std::vector<W2Entry> entries;
        entries.reserve(parsed->size());
        for (OutTable& t : *parsed) {
            W2Entry e;
            e.tag = t.tag;
            e.data = std::move(t.data);
            entries.push_back(std::move(e));
        }
        apply_glyf_loca_transform(entries);
        return assemble_woff2(flavor, entries, {}, static_cast<std::uint32_t>(sfnt->size()));
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> write_woff2_collection(
    const std::vector<SfntFace>& faces, const SfntWriteOptions& options) noexcept {
    try {
        if (faces.empty() || faces.size() > 0xFFFFu) {
            return Unexpected<ErrorCode>(faces.empty() ? ErrorCode::InvalidArgument
                                                       : ErrorCode::OutOfRange);
        }
        struct FaceTables {
            std::uint32_t flavor = 0;
            std::vector<std::uint32_t> tags{};
        };
        std::vector<FaceTables> face_tables;
        face_tables.reserve(faces.size());
        std::vector<W2Entry> entries;
        // tag → 全局唯一条目下标（WOFF2 表目录 tag 必须唯一；同 tag 异内容无法编码）。
        std::unordered_map<std::uint32_t, std::size_t> tag_to_entry;
        for (const SfntFace& face : faces) {
            auto sfnt = write_sfnt(face.flavor, face.tables, options);
            if (!sfnt.has_value()) {
                return Unexpected<ErrorCode>(sfnt.error());
            }
            auto parsed = parse_generated_sfnt(*sfnt, 0);
            if (!parsed.has_value()) {
                return Unexpected<ErrorCode>(parsed.error());
            }
            FaceTables ft;
            ft.flavor = face.flavor;
            for (OutTable& t : *parsed) {
                auto it = tag_to_entry.find(t.tag);
                if (it == tag_to_entry.end()) {
                    W2Entry e;
                    e.tag = t.tag;
                    e.data = std::move(t.data);
                    tag_to_entry.emplace(t.tag, entries.size());
                    entries.push_back(std::move(e));
                } else {
                    // 同 tag 多 face：内容必须一致才能共享唯一条目；否则显式报错。
                    if (entries[it->second].data != t.data) {
                        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
                    }
                }
                ft.tags.push_back(t.tag);
            }
            face_tables.push_back(std::move(ft));
        }
        // 集合要求：glyf 后必须紧跟 loca（全局目录与各 face 索引均如此）。
        bool has_glyf = false;
        bool has_loca = false;
        for (const W2Entry& e : entries) {
            has_glyf = has_glyf || e.tag == kGlyfTag;
            has_loca = has_loca || e.tag == kLocaTag;
        }
        if (has_glyf != has_loca) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        if (has_glyf && has_loca) {
            std::size_t gi = 0;
            std::size_t li = 0;
            for (std::size_t i = 0; i < entries.size(); ++i) {
                if (entries[i].tag == kGlyfTag) gi = i;
                if (entries[i].tag == kLocaTag) li = i;
            }
            if (li != gi + 1) {
                W2Entry loca_entry = std::move(entries[li]);
                entries.erase(entries.begin() + static_cast<std::ptrdiff_t>(li));
                if (li < gi) {
                    --gi;
                }
                entries.insert(entries.begin() + static_cast<std::ptrdiff_t>(gi + 1),
                               std::move(loca_entry));
            }
        }
        // 重建 tag → 新下标映射。
        apply_glyf_loca_transform(entries);
        std::unordered_map<std::uint32_t, std::size_t> new_index;
        for (std::size_t i = 0; i < entries.size(); ++i) {
            new_index.emplace(entries[i].tag, i);
        }
        // CollectionHeader + FontEntry 列表。
        std::vector<std::uint8_t> blob;
        put32(blob, 0x00010000u);  // TTC version 1.0
        put_255u16(blob, static_cast<std::uint16_t>(faces.size()));
        std::uint32_t total_sfnt = static_cast<std::uint32_t>(12u + 4u * faces.size());
        for (const FaceTables& ft : face_tables) {
            std::vector<std::uint16_t> indices;
            indices.reserve(ft.tags.size());
            bool face_has_loca = false;
            for (std::uint32_t tag : ft.tags) {
                if (tag == kLocaTag && has_glyf) {
                    face_has_loca = true;
                    continue;
                }
                indices.push_back(static_cast<std::uint16_t>(new_index[tag]));
            }
            if (face_has_loca) {
                std::size_t gi_pos = 0;
                for (std::size_t i = 0; i < indices.size(); ++i) {
                    if (entries[indices[i]].tag == kGlyfTag) {
                        gi_pos = i;
                        break;
                    }
                }
                indices.insert(indices.begin() + static_cast<std::ptrdiff_t>(gi_pos + 1),
                               static_cast<std::uint16_t>(new_index[kLocaTag]));
            }
            put_255u16(blob, static_cast<std::uint16_t>(indices.size()));
            put32(blob, ft.flavor);
            for (std::uint16_t idx : indices) {
                put_255u16(blob, idx);
            }
            // 解码后 TTC 总大小：TTC 头 + 各 face 目录 + 各表对齐后数据。
            total_sfnt += static_cast<std::uint32_t>(12u + 16u * indices.size());
        }
        for (const W2Entry& e : entries) {
            total_sfnt += stream_align4(w2_orig_length(e));
        }
        return assemble_woff2(kTtcfTag, entries, blob, total_sfnt);
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> to_woff2(const std::uint8_t* data, std::size_t size,
                                           std::uint32_t face_index,
                                           const SfntWriteOptions& options) noexcept {
    std::uint32_t flavor = 0;
    auto tables = read_tables(data, size, face_index, &flavor);
    if (!tables.has_value()) {
        return Unexpected<ErrorCode>(tables.error());
    }
    return write_woff2(flavor, *tables, options);
}

}  // namespace termchart::font::transform
