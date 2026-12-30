// sfnt_writer.cpp —— sfnt / TTC / OTC 写出与表读取（P5）
#include "termchart/font/transform/sfnt_writer.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"

namespace termchart::font::transform {
namespace {

constexpr std::uint32_t kHeadTag = font_tag('h', 'e', 'a', 'd');
constexpr std::uint32_t kDsigTag = font_tag('D', 'S', 'I', 'G');
constexpr std::uint32_t kCheckSumMagic = 0xB1B0AFBAu;
constexpr std::uint32_t kTtcHeaderTag = font_tag('t', 't', 'c', 'f');
constexpr std::uint32_t kTtcVersion10 = 0x00010000u;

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

// 大端 UInt32 累加校验和；末尾不足 4 字节按高位对齐补零。
std::uint32_t checksum32(const std::uint8_t* data, std::size_t len) noexcept {
    std::uint32_t sum = 0;
    std::size_t i = 0;
    for (; i + 4 <= len; i += 4) {
        sum += (static_cast<std::uint32_t>(data[i]) << 24) |
               (static_cast<std::uint32_t>(data[i + 1]) << 16) |
               (static_cast<std::uint32_t>(data[i + 2]) << 8) |
               static_cast<std::uint32_t>(data[i + 3]);
    }
    if (i < len) {
        std::uint32_t tail = 0;
        for (std::size_t k = 0; i + k < len; ++k) {
            tail |= static_cast<std::uint32_t>(data[i + k]) << (24 - 8 * k);
        }
        sum += tail;
    }
    return sum;
}

std::size_t align4(std::size_t n) noexcept { return (n + 3u) & ~static_cast<std::size_t>(3u); }

struct SearchParams {
    std::uint16_t search_range = 0;
    std::uint16_t entry_selector = 0;
    std::uint16_t range_shift = 0;
};

SearchParams search_params(std::size_t num_tables) noexcept {
    SearchParams p;
    if (num_tables == 0) {
        return p;
    }
    unsigned selector = 0;
    while ((1u << (selector + 1)) <= num_tables) {
        ++selector;
    }
    const std::size_t range = 16u * (1u << selector);
    p.search_range = static_cast<std::uint16_t>(range);
    p.entry_selector = static_cast<std::uint16_t>(selector);
    p.range_shift = static_cast<std::uint16_t>(16u * num_tables - range);
    return p;
}

struct PreparedTable {
    std::uint32_t tag = 0;
    std::vector<std::uint8_t> data{};
    std::uint32_t checksum = 0;
};

struct PreparedFace {
    std::uint32_t flavor = 0;
    std::vector<PreparedTable> tables{};
    std::size_t head_index = 0;
};

Result<PreparedFace> prepare_face(std::uint32_t flavor, const std::vector<SfntTable>& tables,
                                  const SfntWriteOptions& options) {
    if (tables.size() > 0xFFFFu) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    PreparedFace face;
    face.flavor = flavor;
    face.tables.reserve(tables.size());
    std::unordered_set<std::uint32_t> seen;
    seen.reserve(tables.size() * 2 + 1);
    for (const SfntTable& t : tables) {
        if (!seen.insert(t.tag).second) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
        if (t.tag == kDsigTag && options.drop_dsig) {
            continue;
        }
        PreparedTable pt;
        pt.tag = t.tag;
        pt.data = t.data;
        face.tables.push_back(std::move(pt));
    }
    std::sort(face.tables.begin(), face.tables.end(),
              [](const PreparedTable& a, const PreparedTable& b) { return a.tag < b.tag; });
    bool have_head = false;
    for (std::size_t i = 0; i < face.tables.size(); ++i) {
        if (face.tables[i].tag == kHeadTag) {
            have_head = true;
            face.head_index = i;
            break;
        }
    }
    if (!have_head || face.tables[face.head_index].data.size() < 54) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    // head.checkSumAdjustment（偏移 8..11）先置 0，目录校验和按此状态计算。
    std::vector<std::uint8_t>& head = face.tables[face.head_index].data;
    head[8] = 0;
    head[9] = 0;
    head[10] = 0;
    head[11] = 0;
    for (PreparedTable& t : face.tables) {
        t.checksum = checksum32(t.data.data(), t.data.size());
    }
    return face;
}

void write_offset_table(std::vector<std::uint8_t>& out, std::size_t pos, std::uint32_t flavor,
                        std::size_t num_tables, const SearchParams& params) {
    write32_at(out, pos, flavor);
    write16_at(out, pos + 4, static_cast<std::uint16_t>(num_tables));
    write16_at(out, pos + 6, params.search_range);
    write16_at(out, pos + 8, params.entry_selector);
    write16_at(out, pos + 10, params.range_shift);
}

}  // namespace
Result<std::vector<std::uint8_t>> write_sfnt(std::uint32_t flavor,
                                             const std::vector<SfntTable>& tables,
                                             const SfntWriteOptions& options) noexcept {
    try {
        auto prepared = prepare_face(flavor, tables, options);
        if (!prepared.has_value()) {
            return Unexpected<ErrorCode>(prepared.error());
        }
        const PreparedFace& face = *prepared;
        const std::size_t n = face.tables.size();
        const std::size_t header = 12 + 16 * n;
        std::vector<std::uint32_t> offsets(n);
        std::uint64_t total = header;
        for (std::size_t i = 0; i < n; ++i) {
            if (total > 0xFFFFFFFFu) {
                return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
            }
            offsets[i] = static_cast<std::uint32_t>(total);
            total += align4(face.tables[i].data.size());
        }
        if (total > 0xFFFFFFFFu) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }
        std::vector<std::uint8_t> out;
        out.reserve(static_cast<std::size_t>(total));
        out.resize(12, 0);
        write_offset_table(out, 0, flavor, n, search_params(n));
        for (std::size_t i = 0; i < n; ++i) {
            const PreparedTable& t = face.tables[i];
            put32(out, t.tag);
            put32(out, t.checksum);
            put32(out, offsets[i]);
            put32(out, static_cast<std::uint32_t>(t.data.size()));
        }
        for (std::size_t i = 0; i < n; ++i) {
            const PreparedTable& t = face.tables[i];
            out.insert(out.end(), t.data.begin(), t.data.end());
            while ((out.size() & 3u) != 0) {
                out.push_back(0);
            }
        }
        const std::uint32_t sum = checksum32(out.data(), out.size());
        const std::uint32_t adjustment = kCheckSumMagic - sum;
        write32_at(out, static_cast<std::size_t>(offsets[face.head_index]) + 8, adjustment);
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> write_ttc(const std::vector<SfntFace>& faces,
                                            const SfntWriteOptions& options) noexcept {
    try {
        if (faces.empty() || faces.size() > 0xFFFFu) {
            return Unexpected<ErrorCode>(faces.empty() ? ErrorCode::InvalidArgument
                                                       : ErrorCode::OutOfRange);
        }
        std::vector<PreparedFace> prepared;
        prepared.reserve(faces.size());
        for (const SfntFace& input : faces) {
            auto p = prepare_face(input.flavor, input.tables, options);
            if (!p.has_value()) {
                return Unexpected<ErrorCode>(p.error());
            }
            prepared.push_back(std::move(*p));
        }

        struct PoolEntry {
            std::uint32_t tag = 0;
            std::vector<std::uint8_t> data{};
            std::uint32_t checksum = 0;
            std::uint32_t offset = 0;
        };
        std::vector<PoolEntry> pool;
        // 表体哈希桶：FNV-1a 64 位 → 池下标候选列表；逐字节比对避免碰撞误共享。
        std::unordered_map<std::uint64_t, std::vector<std::size_t>> buckets;
        auto content_hash = [](const PreparedTable& t) {
            std::uint64_t h = 1469598103934665603ULL;
            h ^= t.tag;
            h *= 1099511628211ULL;
            for (std::uint8_t b : t.data) {
                h ^= b;
                h *= 1099511628211ULL;
            }
            return h;
        };
        std::vector<std::vector<std::size_t>> face_refs(prepared.size());
        for (std::size_t fi = 0; fi < prepared.size(); ++fi) {
            const PreparedFace& face = prepared[fi];
            face_refs[fi].reserve(face.tables.size());
            for (const PreparedTable& t : face.tables) {
                std::size_t index = pool.size();
                bool reused = false;
                // head 永不共享：每个 face 的 checkSumAdjustment 不同。
                if (options.share_tables && t.tag != kHeadTag) {
                    const std::uint64_t h = content_hash(t);
                    auto it = buckets.find(h);
                    if (it != buckets.end()) {
                        for (std::size_t cand : it->second) {
                            if (pool[cand].tag == t.tag && pool[cand].data == t.data) {
                                index = cand;
                                reused = true;
                                break;
                            }
                        }
                    }
                }
                if (!reused) {
                    PoolEntry e;
                    e.tag = t.tag;
                    e.data = t.data;
                    e.checksum = t.checksum;
                    pool.push_back(std::move(e));
                    if (options.share_tables && t.tag != kHeadTag) {
                        buckets[content_hash(t)].push_back(index);
                    }
                }
                face_refs[fi].push_back(index);
            }
        }

        const std::size_t num_faces = prepared.size();
        std::vector<std::uint32_t> face_base(num_faces);
        std::size_t cursor = 12 + 4 * num_faces;
        for (std::size_t fi = 0; fi < num_faces; ++fi) {
            if (cursor > 0xFFFFFFFFu) {
                return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
            }
            face_base[fi] = static_cast<std::uint32_t>(cursor);
            cursor += 12 + 16 * prepared[fi].tables.size();
        }
        std::size_t data_cursor = cursor;
        for (PoolEntry& e : pool) {
            if (data_cursor > 0xFFFFFFFFu) {
                return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
            }
            e.offset = static_cast<std::uint32_t>(data_cursor);
            data_cursor += align4(e.data.size());
        }
        if (data_cursor > 0xFFFFFFFFu) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }

        std::vector<std::uint8_t> out(data_cursor, 0);
        write32_at(out, 0, kTtcHeaderTag);
        write32_at(out, 4, kTtcVersion10);
        write32_at(out, 8, static_cast<std::uint32_t>(num_faces));
        for (std::size_t fi = 0; fi < num_faces; ++fi) {
            write32_at(out, 12 + 4 * fi, face_base[fi]);
        }
        for (std::size_t fi = 0; fi < num_faces; ++fi) {
            const PreparedFace& face = prepared[fi];
            const std::size_t n = face.tables.size();
            const std::size_t base = face_base[fi];
            write_offset_table(out, base, face.flavor, n, search_params(n));
            for (std::size_t ti = 0; ti < n; ++ti) {
                const PreparedTable& t = face.tables[ti];
                const PoolEntry& e = pool[face_refs[fi][ti]];
                const std::size_t rec = base + 12 + 16 * ti;
                write32_at(out, rec, t.tag);
                write32_at(out, rec + 4, t.checksum);
                write32_at(out, rec + 8, e.offset);
                write32_at(out, rec + 12, static_cast<std::uint32_t>(t.data.size()));
            }
        }
        for (const PoolEntry& e : pool) {
            std::copy(e.data.begin(), e.data.end(), out.begin() + e.offset);
        }
        for (std::size_t fi = 0; fi < num_faces; ++fi) {
            const PreparedFace& face = prepared[fi];
            const std::size_t n = face.tables.size();
            const std::size_t base = face_base[fi];
            std::uint32_t sum = checksum32(out.data() + base, 12 + 16 * n);
            for (std::size_t ti = 0; ti < n; ++ti) {
                sum += face.tables[ti].checksum;
            }
            const std::uint32_t adjustment = kCheckSumMagic - sum;
            const std::size_t head_pool = face_refs[fi][face.head_index];
            write32_at(out, static_cast<std::size_t>(pool[head_pool].offset) + 8, adjustment);
        }
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<SfntTable>> read_tables(const std::uint8_t* data, std::size_t size,
                                           std::uint32_t face_index,
                                           std::uint32_t* flavor_out) noexcept {
    try {
        auto reader = font::parse::detail::SfntReader::open(data, size, face_index);
        if (!reader.has_value()) {
            return Unexpected<ErrorCode>(reader.error());
        }
        if (flavor_out != nullptr) {
            *flavor_out = reader->flavor();
        }
        std::unordered_set<std::uint32_t> seen;
        std::vector<SfntTable> out;
        out.reserve(reader->tags().size());
        for (std::uint32_t tag : reader->tags()) {
            if (!seen.insert(tag).second) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const auto view = reader->table(tag);
            if (!view.valid()) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            SfntTable t;
            t.tag = tag;
            t.data.assign(view.data, view.data + view.length);
            out.push_back(std::move(t));
        }
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> normalize_sfnt(const std::uint8_t* data, std::size_t size,
                                                 std::uint32_t face_index,
                                                 const SfntWriteOptions& options) noexcept {
    std::uint32_t flavor = 0;
    auto tables = read_tables(data, size, face_index, &flavor);
    if (!tables.has_value()) {
        return Unexpected<ErrorCode>(tables.error());
    }
    return write_sfnt(flavor, *tables, options);
}

}  // namespace termchart::font::transform
