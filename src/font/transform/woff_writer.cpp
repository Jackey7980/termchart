// woff_writer.cpp —— WOFF 1.0 / WOFF2 编码（null transform）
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

struct W2Entry {
    std::uint32_t tag = 0;
    std::vector<std::uint8_t> data{};
};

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
            version = 3;  // null transform
        }
        if (idx < 0) {
            dir.push_back(static_cast<std::uint8_t>((version << 6) | 63u));
            put32(dir, e.tag);
        } else {
            dir.push_back(static_cast<std::uint8_t>((version << 6) | static_cast<unsigned>(idx)));
        }
        put_u128(dir, static_cast<std::uint32_t>(e.data.size()));
        raw.insert(raw.end(), e.data.begin(), e.data.end());
    }
    auto compressed = detail::brotli_encode_uncompressed(raw.data(), raw.size());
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
            total_sfnt += stream_align4(e.data.size());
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
