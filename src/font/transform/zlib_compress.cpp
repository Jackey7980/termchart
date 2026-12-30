// zlib_compress.cpp —— 固定 Huffman + LZ77 的 zlib 压缩（零依赖）
#include "src/font/transform/zlib_compress.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::font::transform::detail {
namespace {

constexpr int kWindow = 32768;
constexpr int kMinMatch = 3;
constexpr int kMaxMatch = 258;
constexpr int kMaxChain = 128;
constexpr int kHashBits = 15;
constexpr int kHashSize = 1 << kHashBits;

const std::uint16_t kLenBase[29] = {3,   4,   5,   6,   7,   8,   9,   10,  11,  13,
                                    15,  17,  19,  23,  27,  31,  35,  43,  51,  59,
                                    67,  83,  99,  115, 131, 163, 195, 227, 258};
const std::uint8_t kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                    2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const std::uint16_t kDistBase[30] = {1,     2,     3,     4,     5,     7,     9,     13,
                                     17,    25,    33,    49,    65,    97,    129,   193,
                                     257,   385,   513,   769,   1025,  1537,  2049,  3073,
                                     4097,  6145,  8193,  12289, 16385, 24577};
const std::uint8_t kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                     6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

class BitWriter {
public:
    explicit BitWriter(std::vector<std::uint8_t>& out) : out_(out) {}

    // 普通数据位：低位先入流。
    void put(std::uint32_t value, int nbits) {
        bits_ |= value << count_;
        count_ += nbits;
        while (count_ >= 8) {
            out_.push_back(static_cast<std::uint8_t>(bits_ & 0xFFu));
            bits_ >>= 8;
            count_ -= 8;
        }
    }

    // Huffman 码：高位先入流（RFC 1951 §3.1.1）。
    void put_code(std::uint32_t code, int nbits) {
        for (int i = nbits - 1; i >= 0; --i) {
            put((code >> i) & 1u, 1);
        }
    }

    void flush() {
        if (count_ > 0) {
            out_.push_back(static_cast<std::uint8_t>(bits_ & 0xFFu));
            bits_ = 0;
            count_ = 0;
        }
    }

private:
    std::vector<std::uint8_t>& out_;
    std::uint32_t bits_ = 0;
    int count_ = 0;
};

void put_literal(BitWriter& bw, unsigned symbol) {
    if (symbol <= 143) {
        bw.put_code(0x30u + symbol, 8);
    } else if (symbol <= 255) {
        bw.put_code(0x190u + (symbol - 144), 9);
    } else if (symbol <= 279) {
        bw.put_code(symbol - 256, 7);
    } else {
        bw.put_code(0xC0u + (symbol - 280), 8);
    }
}

int length_code_index(int length) {
    for (int i = 28; i >= 0; --i) {
        if (length >= kLenBase[i]) {
            return i;
        }
    }
    return 0;
}

int dist_code_index(int dist) {
    for (int i = 29; i >= 0; --i) {
        if (dist >= kDistBase[i]) {
            return i;
        }
    }
    return 0;
}

void put_length_distance(BitWriter& bw, int length, int distance) {
    const int li = length_code_index(length);
    put_literal(bw, static_cast<unsigned>(257 + li));
    if (kLenExtra[li] != 0) {
        bw.put(static_cast<std::uint32_t>(length - kLenBase[li]), kLenExtra[li]);
    }
    const int di = dist_code_index(distance);
    // 距离码用 5 位定长码，按 Huffman（高位先）写出。
    bw.put_code(static_cast<std::uint32_t>(di), 5);
    if (kDistExtra[di] != 0) {
        bw.put(static_cast<std::uint32_t>(distance - kDistBase[di]), kDistExtra[di]);
    }
}

std::uint32_t adler32(const std::uint8_t* data, std::size_t size) {
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    constexpr std::uint32_t kMod = 65521u;
    std::size_t i = 0;
    while (i < size) {
        const std::size_t chunk = std::min<std::size_t>(size - i, 5552);
        for (std::size_t k = 0; k < chunk; ++k) {
            a += data[i + k];
            b += a;
        }
        a %= kMod;
        b %= kMod;
        i += chunk;
    }
    return (b << 16) | a;
}

}  // namespace

std::vector<std::uint8_t> zlib_compress(const std::uint8_t* data, std::size_t size) {
    std::vector<std::uint8_t> out;
    out.reserve(size + (size >> 4) + 16);
    out.push_back(0x78);  // CMF：deflate，32K 窗口
    out.push_back(0x9C);  // FLG：默认压缩级别，校验和通过 (0x789C % 31 == 0)

    BitWriter bw(out);
    bw.put(1, 1);  // BFINAL = 1
    bw.put(1, 2);  // BTYPE = 01（固定 Huffman）

    if (size > 0) {
        std::vector<std::int32_t> head(kHashSize, -1);
        std::vector<std::int32_t> prev(kWindow, -1);
        auto hash3 = [data](std::size_t pos) -> int {
            return static_cast<int>(((static_cast<unsigned>(data[pos]) << 10) ^
                                     (static_cast<unsigned>(data[pos + 1]) << 5) ^
                                     static_cast<unsigned>(data[pos + 2])) &
                                    (kHashSize - 1));
        };
        auto insert = [&](std::size_t pos) {
            if (pos + 2 < size) {
                const int h = hash3(pos);
                prev[pos & (kWindow - 1)] = head[h];
                head[h] = static_cast<std::int32_t>(pos);
            }
        };
        std::size_t i = 0;
        while (i < size) {
            int best_len = 0;
            std::size_t best_dist = 0;
            if (i + kMinMatch <= size) {
                const int h = hash3(i);
                std::int32_t cand = head[h];
                int chain = 0;
                const std::size_t max_len = std::min<std::size_t>(kMaxMatch, size - i);
                while (cand >= 0 && chain < kMaxChain) {
                    const std::size_t c = static_cast<std::size_t>(cand);
                    const std::size_t dist = i - c;
                    if (dist == 0 || dist > static_cast<std::size_t>(kWindow)) {
                        break;
                    }
                    if (best_len == 0 || (c + static_cast<std::size_t>(best_len) < i &&
                                          data[c + static_cast<std::size_t>(best_len)] ==
                                              data[i + static_cast<std::size_t>(best_len)])) {
                        std::size_t len = 0;
                        while (len < max_len && data[c + len] == data[i + len]) {
                            ++len;
                        }
                        if (len >= static_cast<std::size_t>(kMinMatch) &&
                            len > static_cast<std::size_t>(best_len)) {
                            best_len = static_cast<int>(len);
                            best_dist = dist;
                            if (len == max_len) {
                                break;
                            }
                        }
                    }
                    const std::int32_t next = prev[c & (kWindow - 1)];
                    if (next >= cand) {
                        break;
                    }
                    cand = next;
                    ++chain;
                }
            }
            if (best_len >= kMinMatch) {
                put_length_distance(bw, best_len, static_cast<int>(best_dist));
                for (int k = 0; k < best_len; ++k) {
                    insert(i + static_cast<std::size_t>(k));
                }
                i += static_cast<std::size_t>(best_len);
            } else {
                put_literal(bw, data[i]);
                insert(i);
                ++i;
            }
        }
    }
    put_literal(bw, 256);  // 块结束
    bw.flush();

    const std::uint32_t sum = adler32(data, size);
    out.push_back(static_cast<std::uint8_t>(sum >> 24));
    out.push_back(static_cast<std::uint8_t>(sum >> 16));
    out.push_back(static_cast<std::uint8_t>(sum >> 8));
    out.push_back(static_cast<std::uint8_t>(sum));
    return out;
}

}  // namespace termchart::font::transform::detail
