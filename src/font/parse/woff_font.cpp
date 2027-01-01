// woff_font.cpp —— WOFF 1.0 解包与 sfnt 重建
#include "src/font/parse/woff_font.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/zlib_inflate.hpp"

namespace termchart::font::parse::detail {
namespace {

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

struct WoffEntry {
    std::uint32_t tag = 0;
    std::uint32_t offset = 0;
    std::uint32_t comp_length = 0;
    std::uint32_t orig_length = 0;
    std::vector<std::uint8_t> bytes{};
};

constexpr std::size_t kMaxWoffOutput = 256u * 1024u * 1024u;

}  // namespace

Result<std::vector<std::uint8_t>> unwoff(const std::uint8_t* data,
                                         std::size_t size) noexcept {
    if (data == nullptr || size < 44) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    if (be32(data) != 0x774F4646u /* wOFF */ || be16(data + 14) != 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint32_t flavor = be32(data + 4);
    const std::uint32_t declared_length = be32(data + 8);
    const std::uint16_t num_tables = be16(data + 12);
    const std::uint32_t total_sfnt_size = be32(data + 16);
    if (declared_length > size || num_tables == 0 || 44ULL + 20ULL * num_tables > size) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<WoffEntry> entries;
    entries.reserve(num_tables);
    std::uint64_t expected_sfnt = 12ULL + 16ULL * num_tables;
    for (std::uint32_t i = 0; i < num_tables; ++i) {
        const std::uint8_t* e = data + 44 + 20 * i;
        WoffEntry entry;
        entry.tag = be32(e);
        entry.offset = be32(e + 4);
        entry.comp_length = be32(e + 8);
        entry.orig_length = be32(e + 12);
        if (entry.comp_length > entry.orig_length ||
            static_cast<std::uint64_t>(entry.offset) + entry.comp_length > size ||
            entry.orig_length == 0 || entry.orig_length > kMaxWoffOutput) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        expected_sfnt += (static_cast<std::uint64_t>(entry.orig_length) + 3) & ~3ULL;
        entries.push_back(std::move(entry));
    }
    if (expected_sfnt != total_sfnt_size || (total_sfnt_size & 3u) != 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::size_t budget = static_cast<std::size_t>(
        total_sfnt_size > size * 16 ? total_sfnt_size : size * 16);
    for (auto& entry : entries) {
        const std::uint8_t* src = data + entry.offset;
        if (entry.comp_length == entry.orig_length) {
            entry.bytes.assign(src, src + entry.orig_length);
        } else {
            auto inflated = zlib_inflate(src, entry.comp_length, entry.orig_length);
            if (!inflated) {
                return Unexpected<ErrorCode>(inflated.error());
            }
            if (inflated->size() != entry.orig_length) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            entry.bytes = std::move(*inflated);
        }
        if (entry.bytes.size() > budget) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }
    }
    std::sort(entries.begin(), entries.end(),
              [](const WoffEntry& a, const WoffEntry& b) { return a.tag < b.tag; });
    std::vector<std::uint8_t> out;
    out.reserve(total_sfnt_size);
    unsigned selector = 0;
    while ((1u << (selector + 1)) <= num_tables) {
        ++selector;
    }
    const std::uint16_t search_range = static_cast<std::uint16_t>(16u * (1u << selector));
    put32(out, flavor);
    put16(out, num_tables);
    put16(out, search_range);
    put16(out, static_cast<std::uint16_t>(selector));
    put16(out, static_cast<std::uint16_t>(16u * num_tables - search_range));
    std::uint32_t offset = static_cast<std::uint32_t>(12 + 16 * num_tables);
    for (const auto& entry : entries) {
        put32(out, entry.tag);
        put32(out, 0);
        put32(out, offset);
        put32(out, entry.orig_length);
        offset += (entry.orig_length + 3) & ~3u;
    }
    for (const auto& entry : entries) {
        out.insert(out.end(), entry.bytes.begin(), entry.bytes.end());
        while (out.size() & 3u) {
            out.push_back(0);
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
