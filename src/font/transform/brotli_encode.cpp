// brotli_encode.cpp —— RFC 7932 brotli 流写出（LZ77 + 规范 Huffman 压缩 meta-block）
#include "src/font/transform/brotli_encode.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <queue>
#include <utility>
#include <vector>

namespace termchart::font::transform::detail {
namespace {

constexpr std::size_t kMaxMetaBlock = 65536;
constexpr int kWindowBits = 16;
constexpr std::size_t kMaxDistance = (std::size_t(1) << kWindowBits) - 16;
constexpr int kMaxHuffmanBits = 15;
constexpr int kHashBits = 16;
constexpr std::size_t kHashSize = std::size_t(1) << kHashBits;
constexpr int kMaxChain = 96;
constexpr std::size_t kMinMatch = 4;

constexpr std::array<std::uint8_t, 24> kInsExtra = {
    0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 7, 8, 9, 10, 12, 14, 24};
constexpr std::array<std::uint32_t, 24> kInsBase = {
    0, 1, 2, 3, 4, 5, 6, 8, 10, 14, 18, 26, 34, 50, 66, 98, 130,
    194, 322, 578, 1090, 2114, 6210, 22594};
constexpr std::array<std::uint8_t, 24> kCopyExtra = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 7, 8, 9, 10, 24};
constexpr std::array<std::uint32_t, 24> kCopyBase = {
    2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 18, 22, 30, 38, 54, 70,
    102, 134, 198, 326, 582, 1094, 2118};
constexpr std::array<std::uint8_t, 18> kCodeLengthOrder = {
    1, 2, 3, 4, 0, 5, 17, 6, 16, 7, 8, 9, 10, 11, 12, 13, 14, 15};

class BitWriter {
public:
    explicit BitWriter(std::vector<std::uint8_t>& out) : out_(out) {}
    void put(std::uint32_t value, int nbits) {
        if (nbits <= 0) return;
        bits_ |= static_cast<std::uint64_t>(value) << count_;
        count_ += nbits;
        while (count_ >= 8) {
            out_.push_back(static_cast<std::uint8_t>(bits_ & 0xFFu));
            bits_ >>= 8;
            count_ -= 8;
        }
    }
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
    [[nodiscard]] std::size_t bit_count() const noexcept {
        return out_.size() * 8 + static_cast<std::size_t>(count_);
    }

private:
    std::vector<std::uint8_t>& out_;
    std::uint64_t bits_ = 0;
    int count_ = 0;
};

int ceil_log2(std::uint32_t n) noexcept {
    int bits = 0;
    std::uint32_t v = n > 0 ? n - 1 : 0;
    while (v > 0) {
        ++bits;
        v >>= 1;
    }
    return bits;
}

std::uint32_t reverse_bits(std::uint32_t v, int len) noexcept {
    std::uint32_t r = 0;
    for (int i = 0; i < len; ++i) {
        r = (r << 1) | (v & 1u);
        v >>= 1;
    }
    return r;
}

struct PrefixCode {
    bool simple = false;
    std::uint32_t single_symbol = 0;
    std::vector<std::uint8_t> lens{};
    std::vector<std::uint32_t> codes{};
};

void assign_codes(PrefixCode& pc, std::uint32_t alphabet) {
    pc.codes.assign(alphabet, 0);
    std::array<std::uint32_t, 16> bl_count{};
    std::array<std::uint32_t, 16> next_code{};
    for (std::uint32_t s = 0; s < alphabet; ++s) {
        if (pc.lens[s] > 0) ++bl_count[pc.lens[s]];
    }
    std::uint32_t code = 0;
    for (std::size_t l = 1; l <= kMaxHuffmanBits; ++l) {
        code = (code + bl_count[l - 1]) << 1;
        next_code[l] = code;
    }
    for (std::uint32_t s = 0; s < alphabet; ++s) {
        const std::uint8_t l = pc.lens[s];
        if (l > 0) pc.codes[s] = next_code[l]++;
    }
}

PrefixCode build_prefix_code(const std::vector<std::uint32_t>& freq, std::uint32_t alphabet) {
    PrefixCode pc;
    pc.lens.assign(alphabet, 0);
    std::vector<std::uint32_t> used;
    for (std::uint32_t s = 0; s < alphabet; ++s) {
        if (freq[s] > 0) used.push_back(s);
    }
    if (used.size() <= 1) {
        pc.simple = true;
        pc.single_symbol = used.empty() ? 0 : used[0];
        return pc;
    }
    std::uint64_t bias = 0;
    for (int attempt = 0; attempt < 64; ++attempt) {
        struct Node {
            std::uint64_t weight = 0;
            int left = -1;
            int right = -1;
            int symbol = -1;
        };
        std::vector<Node> nodes;
        nodes.reserve(used.size() * 2);
        using Item = std::pair<std::uint64_t, int>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
        for (std::uint32_t s : used) {
            Node n;
            n.weight = static_cast<std::uint64_t>(freq[s]) + bias;
            n.symbol = static_cast<int>(s);
            nodes.push_back(n);
            pq.emplace(n.weight, static_cast<int>(nodes.size()) - 1);
        }
        while (pq.size() > 1) {
            const Item a = pq.top();
            pq.pop();
            const Item b = pq.top();
            pq.pop();
            Node n;
            n.weight = a.first + b.first;
            n.left = a.second;
            n.right = b.second;
            nodes.push_back(n);
            pq.emplace(n.weight, static_cast<int>(nodes.size()) - 1);
        }
        const int root = pq.top().second;
        int max_depth = 0;
        std::vector<std::pair<int, int>> stack;
        stack.emplace_back(root, 0);
        std::vector<std::uint8_t> lens(alphabet, 0);
        while (!stack.empty()) {
            const auto top = stack.back();
            stack.pop_back();
            const Node& n = nodes[static_cast<std::size_t>(top.first)];
            if (n.symbol >= 0) {
                lens[static_cast<std::size_t>(n.symbol)] = static_cast<std::uint8_t>(top.second);
                max_depth = std::max(max_depth, top.second);
                continue;
            }
            stack.emplace_back(n.left, top.second + 1);
            stack.emplace_back(n.right, top.second + 1);
        }
        if (max_depth <= kMaxHuffmanBits) {
            pc.lens = std::move(lens);
            assign_codes(pc, alphabet);
            return pc;
        }
        if (bias == 0) {
            std::uint32_t max_freq = 0;
            for (std::uint32_t s : used) max_freq = std::max(max_freq, freq[s]);
            bias = max_freq == 0 ? 1 : max_freq;
        } else if (bias < (std::uint64_t(1) << 60)) {
            bias *= 2;
        }
    }
    const int bits = ceil_log2(static_cast<std::uint32_t>(used.size()));
    const std::uint32_t full = std::uint32_t(1) << bits;
    const std::uint32_t shorter = full - static_cast<std::uint32_t>(used.size());
    for (std::uint32_t i = 0; i < used.size(); ++i) {
        pc.lens[used[i]] = static_cast<std::uint8_t>(i < shorter ? (bits - 1) : bits);
    }
    assign_codes(pc, alphabet);
    return pc;
}

// 码长前缀码采用固定的双层前缀结构：
//   - 符号 17（零游程）1 bit 码 `0`
//   - 符号 0..15（码长字面量）5 bit 码，规范码 16..31（流中以 MSB 优先写出）
// 码长前缀码自身的码长：符号 17 → 1，符号 0..15 → 5，符号 16 → 0。
// 对应 Kraft 和 1/2 + 16/32 = 1，完整且合法。
void write_cl_symbol(BitWriter& bw, std::uint32_t sym) {
    if (sym == 17) {
        bw.put(0, 1);
        return;
    }
    bw.put(reverse_bits(16u + (sym & 15u), 5), 5);
}

void write_code_lengths(BitWriter& bw, const std::vector<std::uint8_t>& lens,
                        std::uint32_t alphabet) {
    std::uint32_t last_nonzero = 0;
    for (std::uint32_t s = 0; s < alphabet; ++s) {
        if (lens[s] != 0) last_nonzero = s;
    }
    std::uint32_t s = 0;
    while (s <= last_nonzero) {
        if (lens[s] != 0) {
            write_cl_symbol(bw, lens[s]);
            ++s;
            continue;
        }
        std::uint32_t run = 0;
        while (s <= last_nonzero && lens[s] == 0) {
            ++run;
            ++s;
        }
        while (run > 0) {
            if (run >= 3) {
                const std::uint32_t take = run > 10 ? 10 : run;
                write_cl_symbol(bw, 17);
                bw.put(take - 3, 3);
                run -= take;
                // 连续两个 17 会走链式重复公式；插一个码长 0 断开游程链。
                if (run >= 3) {
                    write_cl_symbol(bw, 0);
                    --run;
                }
            } else {
                write_cl_symbol(bw, 0);
                --run;
            }
        }
    }
}

void write_prefix_code(BitWriter& bw, const PrefixCode& pc, std::uint32_t alphabet) {
    if (pc.simple) {
        bw.put(1, 2);
        bw.put(0, 2);
        const int abits = ceil_log2(alphabet);
        if (abits > 0) bw.put(pc.single_symbol, abits);
        return;
    }
    bw.put(0, 2);  // HSKIP = 0：复杂前缀码
    for (std::uint8_t sym : kCodeLengthOrder) {
        if (sym == 17) {
            bw.put(0x7u, 4);  // 码长 1（位序 1,1,1,0）
        } else if (sym == 16) {
            bw.put(0u, 2);  // 码长 0（位序 0,0）
        } else {
            bw.put(0xFu, 4);  // 码长 5（位序 1,1,1,1）
        }
    }
    write_code_lengths(bw, pc.lens, alphabet);
}

void write_symbol(BitWriter& bw, const PrefixCode& pc, std::uint32_t symbol) {
    if (pc.simple) return;
    const std::uint8_t len = pc.lens[symbol];
    bw.put(reverse_bits(pc.codes[symbol], len), len);
}

std::uint32_t insert_code(std::uint32_t len) noexcept {
    for (std::uint32_t c = 0; c < 24; ++c) {
        const std::uint64_t cap =
            std::uint64_t(kInsBase[c]) + ((std::uint64_t(1) << kInsExtra[c]) - 1);
        if (len >= kInsBase[c] && len <= cap) return c;
    }
    return 23;
}

std::uint32_t copy_code(std::uint32_t len) noexcept {
    for (std::uint32_t c = 0; c < 24; ++c) {
        const std::uint64_t cap =
            std::uint64_t(kCopyBase[c]) + ((std::uint64_t(1) << kCopyExtra[c]) - 1);
        if (len >= kCopyBase[c] && len <= cap) return c;
    }
    return 23;
}

std::uint32_t command_op(std::uint32_t icode, std::uint32_t ccode) noexcept {
    if (icode < 8) {
        if (ccode < 8) return 128 + icode * 8 + ccode;
        if (ccode < 16) return 192 + icode * 8 + (ccode - 8);
        return 384 + icode * 8 + (ccode - 16);
    }
    if (icode < 16) {
        if (ccode < 8) return 256 + (icode - 8) * 8 + ccode;
        if (ccode < 16) return 320 + (icode - 8) * 8 + (ccode - 8);
        return 512 + (icode - 8) * 8 + (ccode - 16);
    }
    if (ccode < 8) return 448 + (icode - 16) * 8 + ccode;
    if (ccode < 16) return 576 + (icode - 16) * 8 + (ccode - 8);
    return 640 + (icode - 16) * 8 + (ccode - 16);
}

void distance_code(std::uint32_t distance, std::uint32_t* symbol, std::uint32_t* extra,
                   int* extra_bits) noexcept {
    const std::uint64_t target = static_cast<std::uint64_t>(distance) - 1;
    for (std::uint32_t d = 0; d < 48; ++d) {
        const int nbits = 1 + static_cast<int>(d >> 1);
        const std::uint64_t base = (std::uint64_t(2 + (d & 1u)) << nbits) - 4;
        const std::uint64_t span = std::uint64_t(1) << nbits;
        if (target >= base && target < base + span) {
            *symbol = 16 + d;
            *extra = static_cast<std::uint32_t>(target - base);
            *extra_bits = nbits;
            return;
        }
    }
    *symbol = 63;
    *extra = 0;
    *extra_bits = 0;
}

struct Command {
    const std::uint8_t* literals = nullptr;
    std::uint32_t lit_len = 0;
    std::uint32_t copy_len = 0;
    std::uint32_t distance = 0;
    bool has_distance = false;
    std::uint16_t op = 0;
    std::uint32_t icode = 0;
    std::uint32_t ccode = 0;
    std::uint32_t dist_symbol = 0;
    std::uint32_t dist_extra = 0;
    int dist_extra_bits = 0;
};

std::uint32_t hash4(const std::uint8_t* p) noexcept {
    const std::uint32_t v = static_cast<std::uint32_t>(p[0]) |
                            (static_cast<std::uint32_t>(p[1]) << 8) |
                            (static_cast<std::uint32_t>(p[2]) << 16) |
                            (static_cast<std::uint32_t>(p[3]) << 24);
    return (v * 2654435761u) >> (32 - kHashBits);
}

struct BlockPlan {
    std::size_t start = 0;
    std::size_t len = 0;
    std::vector<Command> commands;
    PrefixCode lit_code{};
    PrefixCode ic_code{};
    PrefixCode dist_code{};
};

class Matcher {
public:
    Matcher(const std::uint8_t* data, std::size_t data_size)
        : data_(data), prev_(data_size, -1), head_(kHashSize, -1) {}

    void insert(std::size_t pos, std::size_t data_size) {
        if (pos + kMinMatch > data_size) return;
        const std::uint32_t h = hash4(data_ + pos);
        prev_[pos] = head_[h];
        head_[h] = static_cast<int>(pos);
    }

    void find(std::size_t pos, std::size_t end, std::size_t* best_len,
              std::size_t* best_dist) const {
        *best_len = 0;
        *best_dist = 0;
        if (pos + kMinMatch > end) return;
        const std::uint32_t h = hash4(data_ + pos);
        int cand = head_[h];
        int steps = 0;
        const std::size_t max_len = std::min<std::size_t>(end - pos, kMaxMetaBlock);
        while (cand >= 0 && steps < kMaxChain) {
            ++steps;
            const std::size_t c = static_cast<std::size_t>(cand);
            if (c >= pos) {
                cand = prev_[c];
                continue;
            }
            const std::size_t dist = pos - c;
            if (dist > kMaxDistance) break;
            if (data_[c] == data_[pos] && data_[c + 1] == data_[pos + 1] &&
                data_[c + 2] == data_[pos + 2] && data_[c + 3] == data_[pos + 3]) {
                std::size_t l = kMinMatch;
                while (l < max_len && data_[c + l] == data_[pos + l]) ++l;
                if (l > *best_len) {
                    *best_len = l;
                    *best_dist = dist;
                    if (l >= max_len) break;
                }
            }
            cand = prev_[c];
        }
    }

private:
    const std::uint8_t* data_;
    std::vector<int> prev_;
    std::vector<int> head_;
};

BlockPlan build_plan(const std::uint8_t* data, std::size_t start, std::size_t len,
                     std::size_t data_size, Matcher& matcher) {
    BlockPlan plan;
    plan.start = start;
    plan.len = len;
    const std::size_t end = start + len;
    std::size_t pos = start;
    std::size_t lit_start = pos;
    auto push_cmd = [&](std::uint32_t copy_len, std::uint32_t dist, bool has_dist) {
        Command cmd;
        cmd.literals = data + lit_start;
        cmd.lit_len = static_cast<std::uint32_t>(pos - lit_start);
        cmd.copy_len = copy_len;
        cmd.distance = dist;
        cmd.has_distance = has_dist;
        cmd.icode = insert_code(cmd.lit_len);
        cmd.ccode = copy_code(cmd.copy_len);
        cmd.op = static_cast<std::uint16_t>(command_op(cmd.icode, cmd.ccode));
        if (has_dist) {
            distance_code(cmd.distance, &cmd.dist_symbol, &cmd.dist_extra, &cmd.dist_extra_bits);
        }
        plan.commands.push_back(cmd);
    };
    while (pos < end) {
        std::size_t best_len = 0;
        std::size_t best_dist = 0;
        matcher.find(pos, end, &best_len, &best_dist);
        if (best_len >= kMinMatch) {
            push_cmd(static_cast<std::uint32_t>(best_len), static_cast<std::uint32_t>(best_dist),
                     true);
            for (std::size_t p = pos; p < pos + best_len; ++p) matcher.insert(p, data_size);
            pos += best_len;
            lit_start = pos;
        } else {
            matcher.insert(pos, data_size);
            ++pos;
        }
    }
    if (lit_start < end) {
        push_cmd(2, 0, false);
    }
    return plan;
}

void finalize_plan(BlockPlan& plan) {
    std::vector<std::uint32_t> lit_freq(256, 0);
    std::vector<std::uint32_t> ic_freq(704, 0);
    std::vector<std::uint32_t> dist_freq(64, 0);
    for (const Command& c : plan.commands) {
        ++ic_freq[c.op];
        for (std::uint32_t i = 0; i < c.lit_len; ++i) ++lit_freq[c.literals[i]];
        if (c.has_distance) ++dist_freq[c.dist_symbol];
    }
    plan.lit_code = build_prefix_code(lit_freq, 256);
    plan.ic_code = build_prefix_code(ic_freq, 704);
    plan.dist_code = build_prefix_code(dist_freq, 64);
}

void encode_block(BitWriter& bw, const BlockPlan& plan) {
    bw.put(0, 1);  // ISLAST = 0
    bw.put(0, 2);  // MNIBBLES = 4
    bw.put(static_cast<std::uint32_t>(plan.len - 1), 16);
    bw.put(0, 1);  // ISUNCOMPRESSED = 0（压缩块）
    bw.put(0, 1);  // NBLTYPESL = 1 → 变长 0
    bw.put(0, 1);  // NBLTYPESI = 1
    bw.put(0, 1);  // NBLTYPESD = 1
    bw.put(0, 2);  // NPOSTFIX = 0
    bw.put(0, 4);  // NDIRECT = 0
    bw.put(0, 2);  // 字面量块类型 0 的 context mode = 0
    bw.put(0, 1);  // NTREESL = 1
    bw.put(0, 1);  // NTREESD = 1
    write_prefix_code(bw, plan.lit_code, 256);
    write_prefix_code(bw, plan.ic_code, 704);
    write_prefix_code(bw, plan.dist_code, 64);
    for (const Command& c : plan.commands) {
        write_symbol(bw, plan.ic_code, c.op);
        bw.put(c.lit_len - kInsBase[c.icode], kInsExtra[c.icode]);
        bw.put(c.copy_len - kCopyBase[c.ccode], kCopyExtra[c.ccode]);
        for (std::uint32_t i = 0; i < c.lit_len; ++i) {
            write_symbol(bw, plan.lit_code, c.literals[i]);
        }
        if (c.has_distance) {
            write_symbol(bw, plan.dist_code, c.dist_symbol);
            bw.put(c.dist_extra, c.dist_extra_bits);
        }
    }
}

void write_uncompressed_block(BitWriter& bw, const std::uint8_t* data, std::size_t len) {
    bw.put(0, 1);  // ISLAST = 0
    bw.put(0, 2);  // MNIBBLES = 4
    bw.put(static_cast<std::uint32_t>(len - 1), 16);
    bw.put(1, 1);  // ISUNCOMPRESSED = 1
    bw.align_zero();
    bw.append_raw(data, len);
}

}  // namespace

std::vector<std::uint8_t> brotli_encode_uncompressed(const std::uint8_t* data, std::size_t size) {
    std::vector<std::uint8_t> out;
    out.reserve(size + size / kMaxMetaBlock * 4 + 8);
    BitWriter bw(out);
    bw.put(0, 1);  // WBITS = 16（编码 0）
    std::size_t pos = 0;
    while (pos < size) {
        const std::size_t n = std::min(kMaxMetaBlock, size - pos);
        write_uncompressed_block(bw, data + pos, n);
        pos += n;
    }
    bw.put(1, 1);  // ISLAST = 1
    bw.put(1, 1);  // ISLASTEMPTY = 1
    bw.align_zero();
    return out;
}

std::vector<std::uint8_t> brotli_encode(const std::uint8_t* data, std::size_t size) {
    if (data == nullptr && size > 0) return {};
    if (size == 0) return brotli_encode_uncompressed(data, 0);

    std::vector<std::uint8_t> out;
    out.reserve(size + 64);
    BitWriter bw(out);
    bw.put(0, 1);  // WBITS = 16

    Matcher matcher(data, size);

    std::size_t pos = 0;
    while (pos < size) {
        const std::size_t n = std::min(kMaxMetaBlock, size - pos);
        BlockPlan plan = build_plan(data, pos, n, size, matcher);
        finalize_plan(plan);

        // 先在独立缓冲测压缩比特数，再决定写压缩块或未压缩块（逐块不膨胀）。
        std::vector<std::uint8_t> probe;
        BitWriter probe_bw(probe);
        encode_block(probe_bw, plan);
        const std::size_t compressed_bits = probe_bw.bit_count();
        constexpr std::size_t kUncompHeaderBits = 1 + 2 + 16 + 1 + 7;  // 对齐最多 7 位
        const std::size_t uncompressed_bits = kUncompHeaderBits + n * 8;
        if (compressed_bits < uncompressed_bits) {
            encode_block(bw, plan);
        } else {
            write_uncompressed_block(bw, data + pos, n);
        }
        pos += n;
    }
    bw.put(1, 1);  // ISLAST = 1
    bw.put(1, 1);  // ISLASTEMPTY = 1
    bw.align_zero();

    std::vector<std::uint8_t> fallback = brotli_encode_uncompressed(data, size);
    if (out.size() <= fallback.size()) return out;
    return fallback;
}

}  // namespace termchart::font::transform::detail
