// zlib_inflate.cpp —— 零依赖 zlib/DEFLATE 解码实现
#include "src/font/parse/zlib_inflate.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace termchart::font::parse::detail {
namespace {

class BitReader {
public:
    BitReader(const std::uint8_t* data, std::size_t size) noexcept : data_(data), size_(size) {}

    [[nodiscard]] unsigned bit() noexcept {
        if (byte_pos_ >= size_) {
            ok_ = false;
            return 0;
        }
        const unsigned value = (data_[byte_pos_] >> bit_pos_) & 1u;
        if (++bit_pos_ == 8) {
            bit_pos_ = 0;
            ++byte_pos_;
        }
        return value;
    }

    [[nodiscard]] std::uint32_t bits(unsigned count) noexcept {
        std::uint32_t out = 0;
        for (unsigned i = 0; i < count; ++i) {
            out |= static_cast<std::uint32_t>(bit()) << i;
        }
        return out;
    }

    void align_byte() noexcept {
        if (bit_pos_ != 0) {
            ++byte_pos_;
            bit_pos_ = 0;
        }
    }
    [[nodiscard]] bool ok() const noexcept { return ok_; }
    [[nodiscard]] bool eof() const noexcept { return byte_pos_ >= size_; }
    [[nodiscard]] std::size_t consumed_bytes() const noexcept {
        return byte_pos_ + (bit_pos_ != 0 ? 1u : 0u);
    }
    [[nodiscard]] std::uint8_t byte() noexcept {
        if (byte_pos_ >= size_) {
            ok_ = false;
            return 0;
        }
        return data_[byte_pos_++];
    }

private:
    const std::uint8_t* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t byte_pos_ = 0;
    unsigned bit_pos_ = 0;
    bool ok_ = true;
};

class Huffman {
public:
    bool build(const std::vector<std::uint8_t>& lengths) noexcept {
        entries_.clear();
        std::array<unsigned, 16> counts{};
        for (std::uint8_t len : lengths) {
            if (len > 15) {
                return false;
            }
            if (len != 0) {
                ++counts[len];
            }
        }
        std::array<unsigned, 16> next{};
        unsigned code = 0;
        for (unsigned len = 1; len <= 15; ++len) {
            code = (code + counts[len - 1]) << 1;
            next[len] = code;
        }
        for (std::size_t sym = 0; sym < lengths.size(); ++sym) {
            const unsigned len = lengths[sym];
            if (len == 0) {
                continue;
            }
            entries_.push_back(Entry{len, next[len]++, static_cast<unsigned>(sym)});
        }
        return !entries_.empty();
    }

    [[nodiscard]] int decode(BitReader& br) const noexcept {
        unsigned code = 0;
        for (unsigned len = 1; len <= 15; ++len) {
            code = (code << 1) | br.bit();
            for (const Entry& e : entries_) {
                if (e.length == len && e.code == code) {
                    return static_cast<int>(e.symbol);
                }
            }
        }
        return -1;
    }

private:
    struct Entry {
        unsigned length;
        unsigned code;
        unsigned symbol;
    };
    std::vector<Entry> entries_{};
};

constexpr std::array<std::uint16_t, 29> kLenBase{
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43,
    51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr std::array<std::uint8_t, 29> kLenExtra{
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr std::array<std::uint16_t, 30> kDistBase{
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385,
    513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr std::array<std::uint8_t, 30> kDistExtra{
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
constexpr std::array<unsigned, 19> kCodeLenOrder{
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

bool build_fixed(Huffman& lit, Huffman& dist) noexcept {
    std::vector<std::uint8_t> lit_lengths(288);
    for (unsigned i = 0; i <= 143; ++i) lit_lengths[i] = 8;
    for (unsigned i = 144; i <= 255; ++i) lit_lengths[i] = 9;
    for (unsigned i = 256; i <= 279; ++i) lit_lengths[i] = 7;
    for (unsigned i = 280; i <= 287; ++i) lit_lengths[i] = 8;
    return lit.build(lit_lengths) && dist.build(std::vector<std::uint8_t>(30, 5));
}

bool read_dynamic(BitReader& br, Huffman& lit, Huffman& dist) noexcept {
    const unsigned hlit = br.bits(5) + 257;
    const unsigned hdist = br.bits(5) + 1;
    const unsigned hclen = br.bits(4) + 4;
    if (hlit > 286 || hdist > 32 || hclen > 19) {
        return false;  // RFC 1951 上界：257..286 / 1..32 / 4..19
    }
    std::vector<std::uint8_t> code_lengths(19, 0);
    for (unsigned i = 0; i < hclen; ++i) {
        code_lengths[kCodeLenOrder[i]] = static_cast<std::uint8_t>(br.bits(3));
    }
    Huffman code_tree;
    if (!code_tree.build(code_lengths)) {
        return false;
    }
    std::vector<std::uint8_t> lengths;
    lengths.reserve(hlit + hdist);
    while (lengths.size() < hlit + hdist) {
        const int sym = code_tree.decode(br);
        if (sym < 0) {
            return false;
        }
        if (sym < 16) {
            lengths.push_back(static_cast<std::uint8_t>(sym));
        } else if (sym == 16) {
            if (lengths.empty()) {
                return false;
            }
            const unsigned repeat = 3 + br.bits(2);
            const std::uint8_t prev = lengths.back();
            for (unsigned i = 0; i < repeat; ++i) lengths.push_back(prev);
        } else if (sym == 17) {
            const unsigned repeat = 3 + br.bits(3);
            for (unsigned i = 0; i < repeat; ++i) lengths.push_back(0);
        } else {
            const unsigned repeat = 11 + br.bits(7);
            for (unsigned i = 0; i < repeat; ++i) lengths.push_back(0);
        }
    }
    if (lengths.size() != hlit + hdist) {
        return false;
    }
    return lit.build(std::vector<std::uint8_t>(lengths.begin(), lengths.begin() + hlit)) &&
           dist.build(std::vector<std::uint8_t>(lengths.begin() + hlit, lengths.end()));
}

bool decode_block(BitReader& br, Huffman& lit, Huffman& dist,
                  std::vector<std::uint8_t>& out, std::size_t max_output) noexcept {
    while (br.ok()) {
        const int sym = lit.decode(br);
        if (sym < 0) {
            return false;
        }
        if (sym < 256) {
            if (out.size() >= max_output) {
                return false;
            }
            out.push_back(static_cast<std::uint8_t>(sym));
            continue;
        }
        if (sym == 256) {
            return true;
        }
        if (sym > 285) {
            return false;
        }
        const std::size_t li = static_cast<std::size_t>(sym - 257);
        const std::size_t length = kLenBase[li] + br.bits(kLenExtra[li]);
        const int dsym = dist.decode(br);
        if (dsym < 0 || dsym >= 30) {
            return false;
        }
        const std::size_t distance = kDistBase[static_cast<std::size_t>(dsym)] +
                                     br.bits(kDistExtra[static_cast<std::size_t>(dsym)]);
        if (distance == 0 || distance > out.size() || length > max_output - out.size()) {
            return false;
        }
        for (std::size_t i = 0; i < length; ++i) {
            out.push_back(out[out.size() - distance]);
        }
    }
    return false;
}

std::uint32_t adler32(const std::vector<std::uint8_t>& bytes) noexcept {
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (std::uint8_t v : bytes) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

}  // namespace

bool inflate_deflate(BitReader& br, std::vector<std::uint8_t>& out,
                     std::size_t max_output) noexcept {
    Huffman lit;
    Huffman dist;
    while (br.ok()) {
        const bool final_block = br.bit() != 0;
        const unsigned type = br.bits(2);
        bool done = false;
        if (type == 0) {
            br.align_byte();
            const std::uint16_t len = static_cast<std::uint16_t>(br.byte()) |
                                      static_cast<std::uint16_t>(br.byte()) << 8;
            const std::uint16_t nlen = static_cast<std::uint16_t>(br.byte()) |
                                       static_cast<std::uint16_t>(br.byte()) << 8;
            if (!br.ok() || (len ^ 0xFFFFu) != nlen || len > max_output - out.size()) {
                return false;
            }
            for (std::uint32_t i = 0; i < len; ++i) {
                out.push_back(br.byte());
            }
            done = true;
        } else if (type == 1) {
            if (!build_fixed(lit, dist) || !decode_block(br, lit, dist, out, max_output)) {
                return false;
            }
            done = true;
        } else if (type == 2) {
            if (!read_dynamic(br, lit, dist) || !decode_block(br, lit, dist, out, max_output)) {
                return false;
            }
            done = true;
        } else {
            return false;
        }
        if (!br.ok() || !done) return false;
        if (final_block) break;
    }
    return br.ok();
}

std::uint32_t crc32_bytes(const std::uint8_t* p, std::size_t n) noexcept {
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < n; ++i) {
        c ^= p[i];
        for (int k = 0; k < 8; ++k) {
            c = (c >> 1) ^ ((c & 1u) ? 0xEDB88320u : 0u);
        }
    }
    return c ^ 0xFFFFFFFFu;
}

Result<std::vector<std::uint8_t>> zlib_inflate(const std::uint8_t* data, std::size_t size,
                                               std::size_t max_output) noexcept {
    if (data == nullptr || size < 6) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    const std::uint16_t header = (static_cast<std::uint16_t>(data[0]) << 8) | data[1];
    if ((data[0] & 0x0Fu) != 8 || (data[0] >> 4) > 7 || (header % 31) != 0 ||
        (data[1] & 0x20u) != 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    BitReader br(data + 2, size - 2);
    std::vector<std::uint8_t> out;
    out.reserve(max_output < 4096 ? max_output : 4096);
    if (!inflate_deflate(br, out, max_output)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    // Adler-32 紧跟压缩数据，按字节对齐读取。
    br.align_byte();
    const std::uint32_t expected = (static_cast<std::uint32_t>(br.byte()) << 24) |
                                   (static_cast<std::uint32_t>(br.byte()) << 16) |
                                   (static_cast<std::uint32_t>(br.byte()) << 8) |
                                   static_cast<std::uint32_t>(br.byte());
    if (!br.ok() || expected != adler32(out)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    return out;
}

Result<std::vector<std::uint8_t>> gzip_inflate(const std::uint8_t* data, std::size_t size,
                                               std::size_t max_output) noexcept {
    if (data == nullptr || size < 18 || data[0] != 0x1Fu || data[1] != 0x8Bu ||
        data[2] != 8) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint8_t flags = data[3];
    std::size_t pos = 10;
    if ((flags & 0x04u) != 0) {  // FEXTRA
        if (pos + 2 > size) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        const std::uint16_t xlen = static_cast<std::uint16_t>(data[pos]) |
                                   (static_cast<std::uint16_t>(data[pos + 1]) << 8);
        pos += 2 + xlen;
    }
    const auto skip_zstr = [&]() {
        while (pos < size && data[pos] != 0) ++pos;
        if (pos < size) ++pos;
    };
    if ((flags & 0x08u) != 0) skip_zstr();  // FNAME
    if ((flags & 0x10u) != 0) skip_zstr();  // FCOMMENT
    if ((flags & 0x02u) != 0) pos += 2;     // FHCRC
    if (pos + 8 > size) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    const std::size_t trailer = size - 8;
    if (pos > trailer) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    BitReader br(data + pos, trailer - pos);
    std::vector<std::uint8_t> out;
    out.reserve(max_output < 4096 ? max_output : 4096);
    if (!inflate_deflate(br, out, max_output)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    if (br.consumed_bytes() + pos > trailer) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    // gzip 尾部 CRC32 与 ISIZE 均为小端（RFC 1952）。
    const std::uint32_t expected_crc = static_cast<std::uint32_t>(data[trailer]) |
                                       (static_cast<std::uint32_t>(data[trailer + 1]) << 8) |
                                       (static_cast<std::uint32_t>(data[trailer + 2]) << 16) |
                                       (static_cast<std::uint32_t>(data[trailer + 3]) << 24);
    const std::uint32_t isize = static_cast<std::uint32_t>(data[trailer + 4]) |
                                (static_cast<std::uint32_t>(data[trailer + 5]) << 8) |
                                (static_cast<std::uint32_t>(data[trailer + 6]) << 16) |
                                (static_cast<std::uint32_t>(data[trailer + 7]) << 24);
    if (expected_crc != crc32_bytes(out.data(), out.size()) ||
        isize != static_cast<std::uint32_t>(out.size())) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    return out;
}

}  // namespace termchart::font::parse::detail
