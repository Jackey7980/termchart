// sfnt_reader.cpp —— sfnt 目录/公共表解析（font/parse 内部共享实现）
#include "src/font/parse/sfnt_reader.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kMaxCmapMappings = 1u << 20;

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

bool parse_cmap4(const std::uint8_t* p, std::size_t len,
                 std::unordered_map<std::uint32_t, std::uint16_t>& out) {
    if (len < 16) {
        return false;
    }
    const std::uint16_t format = be16(p);
    const std::uint32_t table_len = be16(p + 2);
    if (format != 4 || table_len > len || table_len < 16) {
        return false;
    }
    const std::uint16_t seg_x2 = be16(p + 6);
    if (seg_x2 == 0 || (seg_x2 & 1u) != 0) {
        return false;
    }
    const std::size_t segs = seg_x2 / 2;
    const std::size_t end_off = 14;
    const std::size_t start_off = end_off + seg_x2 + 2;
    const std::size_t delta_off = start_off + seg_x2;
    const std::size_t range_off = delta_off + seg_x2;
    if (range_off + seg_x2 > table_len) {
        return false;
    }
    std::size_t mapped = 0;
    for (std::size_t i = 0; i < segs; ++i) {
        const std::uint16_t end = be16(p + end_off + 2 * i);
        const std::uint16_t start = be16(p + start_off + 2 * i);
        if (start > end) {
            return false;
        }
        const std::int32_t delta = static_cast<std::int16_t>(be16(p + delta_off + 2 * i));
        const std::uint16_t range_offset = be16(p + range_off + 2 * i);
        for (std::uint32_t cp = start;; ++cp) {
            if (mapped++ >= kMaxCmapMappings) {
                return false;
            }
            std::uint16_t gid = 0;
            if (range_offset == 0) {
                gid = static_cast<std::uint16_t>((cp + static_cast<std::uint32_t>(delta)) & 0xFFFFu);
            } else {
                const std::size_t addr = range_off + 2 * i + range_offset + 2 * (cp - start);
                if (addr + 2 > table_len) {
                    return false;
                }
                gid = be16(p + addr);
                if (gid != 0) {
                    gid = static_cast<std::uint16_t>((gid + static_cast<std::uint32_t>(delta)) & 0xFFFFu);
                }
            }
            if (gid != 0) {
                out.emplace(cp, gid);
            }
            if (cp == end) {
                break;
            }
        }
        if (end == 0xFFFFu) {
            break;
        }
    }
    return true;
}

bool parse_cmap12(const std::uint8_t* p, std::size_t len,
                  std::unordered_map<std::uint32_t, std::uint16_t>& out) {
    if (len < 16) {
        return false;
    }
    const std::uint16_t format = be16(p);
    const std::uint64_t table_len = be32(p + 4);
    const std::uint64_t num_groups = be32(p + 12);
    if (format != 12 || table_len > len || table_len < 16 + 12 * num_groups) {
        return false;
    }
    std::size_t mapped = 0;
    for (std::uint64_t i = 0; i < num_groups; ++i) {
        const std::uint8_t* g = p + 16 + 12 * i;
        const std::uint32_t start = be32(g);
        const std::uint32_t end = be32(g + 4);
        const std::uint32_t glyph = be32(g + 8);
        if (start > end || end - start >= kMaxCmapMappings) {
            return false;
        }
        for (std::uint64_t cp = start; cp <= end; ++cp) {
            if (mapped++ >= kMaxCmapMappings) {
                return false;
            }
            const std::uint64_t gid = glyph + (cp - start);
            if (gid <= 0xFFFFu && gid != 0) {
                out.emplace(static_cast<std::uint32_t>(cp), static_cast<std::uint16_t>(gid));
            }
        }
    }
    return true;
}

bool parse_cmap0(const std::uint8_t* p, std::size_t len,
                 std::unordered_map<std::uint32_t, std::uint16_t>& out) {
    if (len < 262 || be16(p) != 0) {
        return false;
    }
    const std::uint16_t table_len = be16(p + 2);
    if (table_len > len || table_len < 262) {
        return false;
    }
    for (std::uint32_t cp = 0; cp < 256; ++cp) {
        const std::uint16_t gid = p[6 + cp];
        if (gid != 0) {
            out.emplace(cp, gid);
        }
    }
    return true;
}

bool parse_cmap6(const std::uint8_t* p, std::size_t len,
                 std::unordered_map<std::uint32_t, std::uint16_t>& out) {
    if (len < 10 || be16(p) != 6) {
        return false;
    }
    const std::uint16_t table_len = be16(p + 2);
    const std::uint16_t first = be16(p + 6);
    const std::uint16_t count = be16(p + 8);
    if (table_len > len || table_len < 10 + 2ULL * count) {
        return false;
    }
    if (count > kMaxCmapMappings) {
        return false;
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint16_t gid = be16(p + 10 + 2 * i);
        if (gid != 0) {
            out.emplace(static_cast<std::uint32_t>(first) + i, gid);
        }
    }
    return true;
}

bool parse_cmap13(const std::uint8_t* p, std::size_t len,
                  std::unordered_map<std::uint32_t, std::uint16_t>& out) {
    if (len < 16) {
        return false;
    }
    const std::uint16_t format = be16(p);
    const std::uint64_t table_len = be32(p + 4);
    const std::uint64_t num_groups = be32(p + 12);
    if (format != 13 || table_len > len || table_len < 16 + 12 * num_groups) {
        return false;
    }
    std::size_t mapped = 0;
    for (std::uint64_t i = 0; i < num_groups; ++i) {
        const std::uint8_t* g = p + 16 + 12 * i;
        const std::uint32_t start = be32(g);
        const std::uint32_t end = be32(g + 4);
        const std::uint32_t glyph = be32(g + 8);
        if (start > end || end - start >= kMaxCmapMappings) {
            return false;
        }
        if (glyph > 0xFFFFu) {
            continue;
        }
        for (std::uint64_t cp = start; cp <= end; ++cp) {
            if (mapped++ >= kMaxCmapMappings) {
                return false;
            }
            if (glyph != 0) {
                out.emplace(static_cast<std::uint32_t>(cp), static_cast<std::uint16_t>(glyph));
            }
        }
    }
    return true;
}

struct CmapRecord {
    std::uint16_t platform = 0;
    std::uint16_t encoding = 0;
    std::uint32_t offset = 0;
    int rank = 99;
};

bool parse_cmap_table(const std::uint8_t* p, std::size_t len,
                      std::unordered_map<std::uint32_t, std::uint16_t>& out) {
    if (len < 4 || be16(p) != 0) {
        return false;
    }
    const std::uint16_t count = be16(p + 2);
    if (count == 0 || 4ULL + 8ULL * count > len) {
        return false;
    }
    std::vector<CmapRecord> records;
    bool have_map = false;
    for (std::uint16_t i = 0; i < count; ++i) {
        const std::uint8_t* e = p + 4 + 8 * i;
        CmapRecord r{be16(e), be16(e + 2), be32(e + 4), 99};
        if (r.platform == 3 && r.encoding == 10) {
            r.rank = 0;
        } else if (r.platform == 3 && r.encoding == 1) {
            r.rank = 1;
        } else if (r.platform == 0) {
            r.rank = 2;
        }
        const std::uint64_t off = r.offset;
        if (off + 2 > len) {
            continue;
        }
        const std::uint16_t fmt = be16(p + off);
        if (fmt == 12 || fmt == 13) {
            r.rank = std::min<int>(r.rank, 3);
        } else if (fmt == 4 || fmt == 6) {
            r.rank = std::min<int>(r.rank, 4);
        } else if (fmt == 0) {
            r.rank = std::min<int>(r.rank, 5);
        } else {
            continue;
        }
        records.push_back(r);
    }
    std::stable_sort(records.begin(), records.end(),
                     [](const CmapRecord& a, const CmapRecord& b) { return a.rank < b.rank; });
    for (const auto& r : records) {
        const std::uint8_t* sub = p + r.offset;
        const std::size_t sub_len = len - r.offset;
        const std::uint16_t fmt = be16(sub);
        const bool ok =
            (fmt == 12 && parse_cmap12(sub, sub_len, out)) ||
            (fmt == 13 && parse_cmap13(sub, sub_len, out)) ||
            (fmt == 4 && parse_cmap4(sub, sub_len, out)) ||
            (fmt == 6 && parse_cmap6(sub, sub_len, out)) ||
            (fmt == 0 && parse_cmap0(sub, sub_len, out));
        if (ok) {
            have_map = true;
            break;
        }
    }
    return have_map;
}

}  // namespace

std::uint16_t be16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::uint32_t be32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

std::uint64_t next_backend_identity() noexcept {
    static std::atomic<std::uint64_t> next{0x1'0000'0000ULL};
    return next.fetch_add(1, std::memory_order_relaxed);
}

std::uint32_t SfntReader::face_count(const std::uint8_t* data, std::size_t size) noexcept {
    if (data == nullptr || size < 12) {
        return 0;
    }
    if (be32(data) != 0x74746366u /* ttcf */) {
        return 1;
    }
    if (size < 16) {
        return 0;
    }
    const std::uint32_t n = be32(data + 8);
    return n > 0 && 12ULL + 4ULL * n <= size ? n : 0;
}

Result<SfntReader> SfntReader::open(const std::uint8_t* data, std::size_t size,
                                    std::uint32_t face_index) noexcept {
    if (data == nullptr || size < 12) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    SfntReader r;
    r.data_.assign(data, data + size);
    const std::uint8_t* d = r.data_.data();
    const std::uint32_t tag = be32(d);
    std::uint32_t base = 0;
    if (tag == 0x74746366u /* ttcf */) {
        const std::uint32_t nfaces = face_count(d, size);
        if (nfaces == 0 || face_index >= nfaces) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }
        base = be32(d + 12 + 4 * face_index);
        r.flavor_ = be32(d + base);
    } else if (tag == 0x00010000u || tag == 0x74727565u /* true */ ||
               tag == 0x4F54544Fu /* OTTO */ || tag == 0x74797031u /* typ1 */) {
        if (face_index != 0) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }
        r.flavor_ = tag;
    } else {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    if (static_cast<std::uint64_t>(base) + 12 > size) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint16_t num_tables = be16(d + base + 4);
    const std::uint64_t dir_begin = static_cast<std::uint64_t>(base) + 12;
    if (dir_begin + 16ULL * num_tables > size) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    for (std::uint32_t i = 0; i < num_tables; ++i) {
        const std::uint8_t* e = d + dir_begin + 16ULL * i;
        const std::uint32_t table_tag = be32(e);
        const std::uint32_t off = be32(e + 8);
        const std::uint32_t len = be32(e + 12);
        if (static_cast<std::uint64_t>(off) + len > size) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        r.tables_[table_tag] = {off, len};
        r.tags_.push_back(table_tag);
    }
    const SfntTable head = r.table(0x68656164u /* head */);
    if (!head.valid() || head.length < 54) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    r.units_per_em_ = be16(head.data + 18);
    if (r.units_per_em_ <= 0.0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const SfntTable maxp = r.table(0x6D617870u /* maxp */);
    if (!maxp.valid() || maxp.length < 6) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    r.glyph_count_ = be16(maxp.data + 4);
    const SfntTable hhea = r.table(0x68686561u /* hhea */);
    if (!hhea.valid() || hhea.length < 36) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const double scale = 1.0 / r.units_per_em_;
    r.metrics_ = TtfMetrics{static_cast<double>(static_cast<std::int16_t>(be16(hhea.data + 4))) * scale,
                            static_cast<double>(static_cast<std::int16_t>(be16(hhea.data + 6))) * scale,
                            static_cast<double>(static_cast<std::int16_t>(be16(hhea.data + 8))) * scale};
    const std::uint16_t n_metrics = be16(hhea.data + 34);
    const SfntTable hmtx = r.table(0x686D7478u /* hmtx */);
    const std::size_t rows = n_metrics == 0 ? 1 : n_metrics;
    if (!hmtx.valid() || rows > hmtx.length / 4) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    r.advances_.reserve(rows);
    for (std::size_t i = 0; i < rows; ++i) {
        r.advances_.push_back(be16(hmtx.data + 4 * i));
    }
    if (r.glyph_count_ > rows) {
        r.advances_.resize(r.glyph_count_, r.advances_.back());
    }
    const SfntTable cmap = r.table(0x636D6170u /* cmap */);
    if (!cmap.valid() || !parse_cmap_table(cmap.data, cmap.length, r.cmap_)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    return r;
}

SfntTable SfntReader::table(std::uint32_t tag) const noexcept {
    const auto it = tables_.find(tag);
    if (it == tables_.end()) {
        return {};
    }
    const std::uint64_t off = it->second.first;
    if (off > data_.size() || it->second.second > data_.size() - off) {
        return {};
    }
    return SfntTable{data_.data() + off, it->second.second};
}

std::uint16_t SfntReader::glyph_index(char32_t cp) const noexcept {
    const auto it = cmap_.find(static_cast<std::uint32_t>(cp));
    return it != cmap_.end() ? it->second : 0;
}

std::uint16_t SfntReader::advance_units(std::uint16_t glyph) const noexcept {
    return glyph < advances_.size() ? advances_[glyph] : 0;
}

Result<std::vector<std::uint8_t>> SfntReader::rebuild_sfnt() const {
    struct Entry {
        std::uint32_t tag;
        std::vector<std::uint8_t> bytes;
    };
    std::vector<Entry> entries;
    entries.reserve(tables_.size());
    for (const auto& [tag, loc] : tables_) {
        const SfntTable t = table(tag);
        if (!t.valid()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        entries.push_back(Entry{tag, std::vector<std::uint8_t>(t.data, t.data + t.length)});
    }
    std::sort(entries.begin(), entries.end(),
              [](const Entry& a, const Entry& b) { return a.tag < b.tag; });
    if (entries.size() > 0xFFFFu) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    std::vector<std::uint8_t> out;
    const std::uint16_t n = static_cast<std::uint16_t>(entries.size());
    unsigned selector = 0;
    while ((1u << (selector + 1)) <= n) {
        ++selector;
    }
    const std::uint16_t search_range = static_cast<std::uint16_t>(16u * (1u << selector));
    put32(out, flavor_);
    put16(out, n);
    put16(out, search_range);
    put16(out, static_cast<std::uint16_t>(selector));
    put16(out, static_cast<std::uint16_t>(16u * n - search_range));
    std::uint32_t offset = static_cast<std::uint32_t>(12 + 16 * n);
    for (const auto& e : entries) {
        put32(out, e.tag);
        put32(out, 0);  // checksum 由写侧 sfnt_writer 重算；读路径不校验。
        put32(out, offset);
        put32(out, static_cast<std::uint32_t>(e.bytes.size()));
        offset += static_cast<std::uint32_t>((e.bytes.size() + 3) & ~3u);
    }
    for (const auto& e : entries) {
        out.insert(out.end(), e.bytes.begin(), e.bytes.end());
        while (out.size() & 3u) {
            out.push_back(0);
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
