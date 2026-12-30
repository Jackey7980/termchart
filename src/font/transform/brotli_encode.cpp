// brotli_encode.cpp —— 合法 brotli 流写出（未压缩 meta-block）
#include "src/font/transform/brotli_encode.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::font::transform::detail {
namespace {

constexpr std::size_t kMaxMetaBlock = 65536;

class BitWriter {
public:
    explicit BitWriter(std::vector<std::uint8_t>& out) : out_(out) {}

    void put(std::uint32_t value, int nbits) {
        bits_ |= value << count_;
        count_ += nbits;
        while (count_ >= 8) {
            out_.push_back(static_cast<std::uint8_t>(bits_ & 0xFFu));
            bits_ >>= 8;
            count_ -= 8;
        }
    }

    // 以 0 位补齐到字节边界。
    void align_zero() {
        if (count_ > 0) {
            out_.push_back(static_cast<std::uint8_t>(bits_ & 0xFFu));
            bits_ = 0;
            count_ = 0;
        }
    }

    void append_raw(const std::uint8_t* data, std::size_t n) {
        out_.insert(out_.end(), data, data + n);
    }

private:
    std::vector<std::uint8_t>& out_;
    std::uint32_t bits_ = 0;
    int count_ = 0;
};

}  // namespace

std::vector<std::uint8_t> brotli_encode_uncompressed(const std::uint8_t* data, std::size_t size) {
    std::vector<std::uint8_t> out;
    out.reserve(size + size / kMaxMetaBlock * 4 + 8);
    BitWriter bw(out);

    // 流头：WBITS=16 编码为单个 0 位（RFC 7932 §9.1）。
    bw.put(0, 1);

    std::size_t pos = 0;
    while (pos < size) {
        const std::size_t chunk = size - pos < kMaxMetaBlock ? size - pos : kMaxMetaBlock;
        // MNIBBLES=0 → 4 nibbles（MLEN 16 位字段），MLEN-1 存 16 位。
        bw.put(0, 1);                             // ISLAST = 0
        bw.put(0, 2);                             // MNIBBLES = 00b（4 nibbles）
        bw.put(static_cast<std::uint32_t>(chunk - 1), 16);  // MLEN - 1
        bw.put(1, 1);                             // ISUNCOMPRESSED = 1
        bw.align_zero();
        bw.append_raw(data + pos, chunk);
        pos += chunk;
    }

    // 终止块：ISLAST=1 且 ISLASTEMPTY=1，随后补零对齐。
    bw.put(1, 1);
    bw.put(1, 1);
    bw.align_zero();
    return out;
}

}  // namespace termchart::font::transform::detail
