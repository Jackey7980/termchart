// brotli_decode.cpp —— 自研 Brotli（RFC 7932）解码器实现
#include "brotli_decode.hpp"

#include <algorithm>
#include <array>
#include <cstring>

#include "termchart/core/error.hpp"

namespace termchart::font::parse::detail {
namespace {

// ---------- 位读取（LSB-first，按字节低位到高位） ----------
class BitReader {
public:
    BitReader(const std::uint8_t* data, std::size_t size)
        : data_(data), size_bits_(size * 8) {}

    bool read_bits(int n, std::uint32_t* out) noexcept {
        if (n <= 0) {
            *out = 0;
            return true;
        }
        if (n > 24 || pos_ + static_cast<std::size_t>(n) > size_bits_) return false;
        *out = peek_unchecked(n);
        pos_ += static_cast<std::size_t>(n);
        return true;
    }

    // 偷看 n 位（不足补 0，不推进）；调用方随后必须 skip 实际消耗位数并保证不越界。
    bool peek_bits(int n, std::uint32_t* out) const noexcept {
        if (n <= 0) {
            *out = 0;
            return true;
        }
        if (n > 24) return false;
        *out = peek_unchecked(n);
        return true;
    }

    bool skip(int n) noexcept {
        if (n < 0) return false;
        if (pos_ + static_cast<std::size_t>(n) > size_bits_) return false;
        pos_ += static_cast<std::size_t>(n);
        return true;
    }

    void align_to_byte() noexcept { pos_ = (pos_ + 7) & ~std::size_t(7); }

    bool read_aligned_bytes(std::uint8_t* dst, std::size_t n) noexcept {
        if ((pos_ & 7) != 0) return false;
        std::size_t byte_pos = pos_ >> 3;
        if (byte_pos > size_bits_ / 8 || n > size_bits_ / 8 - byte_pos) return false;
        if (n > 0) std::memcpy(dst, data_ + byte_pos, n);
        pos_ += n * 8;
        return true;
    }

    bool skip_aligned_bytes(std::size_t n) noexcept {
        if ((pos_ & 7) != 0) return false;
        std::size_t byte_pos = pos_ >> 3;
        if (byte_pos > size_bits_ / 8 || n > size_bits_ / 8 - byte_pos) return false;
        pos_ += n * 8;
        return true;
    }

    std::size_t pos() const noexcept { return pos_; }
    std::size_t size_bits() const noexcept { return size_bits_; }
    bool at_end() const noexcept { return pos_ >= size_bits_; }

private:
    std::uint32_t peek_unchecked(int n) const noexcept {
        std::size_t byte_pos = pos_ >> 3;
        int bit_off = static_cast<int>(pos_ & 7);
        const std::size_t total_bytes = size_bits_ / 8;
        std::uint64_t buf = 0;
        int got = 0;
        while (got < n + bit_off) {
            if (byte_pos < total_bytes) buf |= static_cast<std::uint64_t>(data_[byte_pos]) << got;
            got += 8;
            ++byte_pos;
        }
        return static_cast<std::uint32_t>((buf >> bit_off) & ((std::uint64_t(1) << n) - 1));
    }

    const std::uint8_t* data_ = nullptr;
    std::size_t size_bits_ = 0;
    std::size_t pos_ = 0;
};

std::uint32_t reverse_bits(std::uint32_t v, int len) noexcept {
    std::uint32_t r = 0;
    for (int i = 0; i < len; ++i) {
        r = (r << 1) | ((v >> i) & 1u);
    }
    return r;
}

int ceil_log2(std::uint32_t n) noexcept {
    int bits = 0;
    std::uint32_t v = n > 0 ? n - 1 : 0;
    while (v > 0) {
        ++bits;
        v >>= 1;
    }
    return bits;
}

// ---------- 规范前缀码解码器 ----------
// 表项编码： (len << 10) | symbol；symbol 最大 703，len 1..15；0 表示非法。
class Huffman {
public:
    bool single = false;
    std::uint16_t single_symbol = 0;
    int max_len = 0;
    std::vector<std::uint16_t> table;

    bool decode(BitReader& br, std::uint16_t* out) const noexcept {
        if (single) {
            *out = single_symbol;
            return true;
        }
        if (max_len <= 0 || table.empty()) return false;
        std::uint32_t bits = 0;
        if (!br.peek_bits(max_len, &bits)) return false;
        std::uint16_t entry = table[bits & ((std::uint32_t(1) << max_len) - 1)];
        if (entry == 0) return false;
        int len = entry >> 10;
        if (len <= 0 || len > max_len) return false;
        if (!br.skip(len)) return false;
        *out = entry & 1023u;
        return true;
    }
};

// 用显式长度表构建规范前缀码。允许单个非零码长（空码，不消耗位）。
bool build_huffman(const std::vector<std::uint8_t>& lens, std::uint32_t alphabet, Huffman* out) {
    const std::uint32_t n = std::min<std::uint32_t>(alphabet, static_cast<std::uint32_t>(lens.size()));
    std::array<int, 16> bl_count{};
    int non_zero = 0;
    std::uint32_t single_sym = 0;
    int max_len = 0;
    std::uint64_t kraft = 0;
    for (std::uint32_t i = 0; i < n; ++i) {
        std::uint8_t l = lens[i];
        if (l > 15) return false;
        if (l > 0) {
            ++bl_count[l];
            ++non_zero;
            single_sym = i;
            max_len = std::max(max_len, static_cast<int>(l));
            kraft += std::uint64_t(1) << (15 - l);
        }
    }
    if (non_zero == 0) return false;
    out->single = false;
    out->single_symbol = 0;
    out->table.clear();
    out->max_len = 0;
    if (non_zero == 1) {
        out->single = true;
        out->single_symbol = static_cast<std::uint16_t>(single_sym);
        out->max_len = 0;
        return true;
    }
    if (kraft != (std::uint64_t(1) << 15)) return false;

    std::array<std::uint32_t, 16> next_code{};
    std::uint32_t code = 0;
    for (std::size_t l = 1; l <= 15; ++l) {
        code = (code + static_cast<std::uint32_t>(bl_count[l - 1])) << 1;
        next_code[l] = code;
    }
    out->max_len = max_len;
    const std::uint32_t table_size = std::uint32_t(1) << max_len;
    out->table.assign(table_size, 0);
    for (std::uint32_t sym = 0; sym < n; ++sym) {
        std::uint8_t l = lens[sym];
        if (l == 0) continue;
        std::uint32_t c = next_code[l]++;
        std::uint32_t rev = reverse_bits(c, l);
        const std::uint16_t entry = static_cast<std::uint16_t>((static_cast<std::uint32_t>(l) << 10) | sym);
        const std::uint32_t step = std::uint32_t(1) << l;
        for (std::uint32_t idx = rev; idx < table_size; idx += step) {
            out->table[idx] = entry;
        }
    }
    return true;
}

// 读取 code-length 字母表的变长码长值（0..5）
bool read_code_length_code_length(BitReader& br, std::uint32_t* out) {
    std::uint32_t b = 0;
    if (!br.read_bits(1, &b)) return false;
    if (b == 0) {
        std::uint32_t b1 = 0;
        if (!br.read_bits(1, &b1)) return false;
        *out = (b1 == 0) ? 0u : 3u;
        return true;
    }
    std::uint32_t b1 = 0;
    if (!br.read_bits(1, &b1)) return false;
    if (b1 == 0) {
        *out = 4u;
        return true;
    }
    std::uint32_t b2 = 0;
    if (!br.read_bits(1, &b2)) return false;
    if (b2 == 0) {
        *out = 2u;
        return true;
    }
    std::uint32_t b3 = 0;
    if (!br.read_bits(1, &b3)) return false;
    *out = (b3 == 0) ? 1u : 5u;
    return true;
}

// 读取一个前缀码（简单或复杂）
bool read_prefix_code(BitReader& br, std::uint32_t alphabet_size, Huffman* out) {
    if (alphabet_size == 0 || alphabet_size > 1024) return false;
    std::uint32_t hskip = 0;
    if (!br.read_bits(2, &hskip)) return false;
    std::vector<std::uint8_t> lens(alphabet_size, 0);

    if (hskip == 1) {
        // 简单前缀码
        std::uint32_t nsym_m1 = 0;
        if (!br.read_bits(2, &nsym_m1)) return false;
        std::uint32_t nsym = nsym_m1 + 1;
        int alphabet_bits = ceil_log2(alphabet_size);
        std::array<std::uint32_t, 4> symbols{};
        for (std::uint32_t i = 0; i < nsym; ++i) {
            std::uint32_t s = 0;
            if (alphabet_bits > 0) {
                if (!br.read_bits(alphabet_bits, &s)) return false;
            } else {
                s = 0;
            }
            if (s >= alphabet_size) return false;
            for (std::uint32_t j = 0; j < i; ++j) {
                if (symbols[j] == s) return false;
            }
            symbols[i] = s;
        }
        if (nsym == 1) {
            out->single = true;
            out->single_symbol = static_cast<std::uint16_t>(symbols[0]);
            out->max_len = 0;
            out->table.clear();
            return true;
        }
        if (nsym == 2) {
            lens[symbols[0]] = 1;
            lens[symbols[1]] = 1;
        } else if (nsym == 3) {
            lens[symbols[0]] = 1;
            lens[symbols[1]] = 2;
            lens[symbols[2]] = 2;
        } else {
            std::uint32_t tree_select = 0;
            if (!br.read_bits(1, &tree_select)) return false;
            if (tree_select == 0) {
                lens[symbols[0]] = 2;
                lens[symbols[1]] = 2;
                lens[symbols[2]] = 2;
                lens[symbols[3]] = 2;
            } else {
                lens[symbols[0]] = 1;
                lens[symbols[1]] = 2;
                lens[symbols[2]] = 3;
                lens[symbols[3]] = 3;
            }
        }
        return build_huffman(lens, alphabet_size, out);
    }

    // 复杂前缀码：hskip 为 0/2/3
    if (hskip != 0 && hskip != 2 && hskip != 3) return false;
    static constexpr std::array<std::uint8_t, 18> kOrder = {
        1, 2, 3, 4, 0, 5, 17, 6, 16, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    std::vector<std::uint8_t> cl_lens(18, 0);
    std::uint32_t cl_sum = 0;
    int cl_nonzero = 0;
    for (std::uint32_t i = hskip; i < 18; ++i) {
        std::uint32_t value = 0;
        if (!read_code_length_code_length(br, &value)) return false;
        if (value > 5) return false;
        cl_lens[kOrder[i]] = static_cast<std::uint8_t>(value);
        if (value > 0) {
            ++cl_nonzero;
            cl_sum += 32u >> value;
        }
        if (cl_sum == 32) break;  // 码长完整，后续省略
        if (cl_sum > 32) return false;
    }
    Huffman cl_tree;
    if (cl_nonzero == 0) return false;
    if (cl_nonzero == 1) {
        // 只有读完整张 18 项且只有一个非零码长才允许单符号树（零长码，不消耗位）
        int single_sym = -1;
        for (std::size_t i = 0; i < cl_lens.size(); ++i) {
            if (cl_lens[i] != 0) single_sym = static_cast<int>(i);
        }
        if (single_sym < 0 || cl_sum >= 32) return false;
        cl_tree.single = true;
        cl_tree.single_symbol = static_cast<std::uint16_t>(single_sym);
        cl_tree.max_len = 0;
        cl_tree.table.clear();
    } else {
        if (cl_sum != 32) return false;
        if (!build_huffman(cl_lens, 18, &cl_tree)) return false;
    }

    // 解码字母表码长
    std::vector<std::uint8_t> lengths;
    lengths.reserve(alphabet_size);
    std::uint32_t space = 32768;
    int last_nonzero = 8;  // 尚未出现非零码长时按 8 处理
    bool last_was_16 = false;
    bool last_was_17 = false;
    std::uint32_t last_repeat = 0;
    std::uint32_t last_repeat_len = 0;
    int last_symbol = -1;

    while (space > 0) {
        std::uint16_t sym = 0;
        if (!cl_tree.decode(br, &sym)) return false;
        last_symbol = sym;
        if (sym < 16) {
            last_was_16 = false;
            last_was_17 = false;
            if (lengths.size() >= alphabet_size) return false;
            std::uint8_t l = static_cast<std::uint8_t>(sym);
            lengths.push_back(l);
            if (l != 0) {
                if (l > 15) return false;
                std::uint32_t cost = 32768u >> l;
                if (cost > space) return false;
                space -= cost;
                last_nonzero = l;
            }
        } else if (sym == 16) {
            std::uint32_t extra = 0;
            if (!br.read_bits(2, &extra)) return false;
            std::uint32_t base = 3 + extra;
            std::uint32_t repeat;
            if (last_was_16) {
                repeat = 4u * (last_repeat - 2u) + base;
                if (last_repeat > lengths.size()) return false;
                lengths.resize(lengths.size() - last_repeat);
                std::uint32_t old_cost = (32768u >> last_repeat_len) * last_repeat;
                if (old_cost > 32768u) return false;
                space += old_cost;
                if (space > 32768u) return false;
            } else {
                repeat = base;
            }
            std::uint32_t len = last_was_16 ? last_repeat_len : static_cast<std::uint32_t>(last_nonzero);
            if (repeat > alphabet_size - lengths.size()) return false;
            std::uint32_t cost = (32768u >> len) * repeat;
            if (cost > space) return false;
            space -= cost;
            lengths.insert(lengths.end(), repeat, static_cast<std::uint8_t>(len));
            last_repeat = repeat;
            last_repeat_len = len;
            last_nonzero = static_cast<int>(len);
            last_was_16 = true;
            last_was_17 = false;
        } else if (sym == 17) {
            std::uint32_t extra = 0;
            if (!br.read_bits(3, &extra)) return false;
            std::uint32_t base = 3 + extra;
            std::uint32_t repeat;
            if (last_was_17) {
                repeat = 8u * (last_repeat - 2u) + base;
                if (last_repeat > lengths.size()) return false;
                lengths.resize(lengths.size() - last_repeat);
            } else {
                repeat = base;
            }
            if (repeat > alphabet_size - lengths.size()) return false;
            lengths.insert(lengths.end(), repeat, 0);
            last_repeat = repeat;
            last_was_17 = true;
            last_was_16 = false;
        } else {
            return false;
        }
    }
    if (last_symbol <= 0 || last_symbol > 16) return false;
    if (lengths.size() > alphabet_size) return false;
    lengths.resize(alphabet_size, 0);
    return build_huffman(lengths, alphabet_size, out);
}

// 读取上下文映射
bool read_context_map(BitReader& br, std::uint32_t map_size, std::uint32_t ntrees,
                      std::vector<std::uint8_t>* out) {
    out->assign(map_size, 0);
    if (ntrees <= 1) return true;
    std::uint32_t rlemax = 0;
    std::uint32_t flag = 0;
    if (!br.read_bits(1, &flag)) return false;
    if (flag != 0) {
        if (!br.read_bits(4, &rlemax)) return false;
        ++rlemax;
    }
    Huffman tree;
    const std::uint32_t alphabet = ntrees + rlemax;
    if (!read_prefix_code(br, alphabet, &tree)) return false;
    std::vector<std::uint8_t> values;
    values.reserve(map_size);
    while (values.size() < map_size) {
        std::uint16_t sym = 0;
        if (!tree.decode(br, &sym)) return false;
        if (sym == 0) {
            values.push_back(0);
        } else if (sym <= rlemax) {
            std::uint32_t extra = 0;
            if (!br.read_bits(static_cast<int>(sym), &extra)) return false;
            std::uint32_t repeat = (std::uint32_t(1) << sym) + extra;
            if (repeat > map_size - values.size()) return false;
            values.insert(values.end(), repeat, 0);
        } else {
            std::uint32_t v = static_cast<std::uint32_t>(sym) - rlemax;
            if (v >= ntrees) return false;
            values.push_back(static_cast<std::uint8_t>(v));
        }
    }
    std::uint32_t imtf = 0;
    if (!br.read_bits(1, &imtf)) return false;
    if (imtf != 0) {
        std::array<std::uint8_t, 256> mtf{};
        for (int i = 0; i < 256; ++i) mtf[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(i);
        for (std::uint32_t i = 0; i < map_size; ++i) {
            std::uint8_t index = values[i];
            std::uint8_t value = mtf[index];
            if (value >= ntrees) return false;
            values[i] = value;
            for (std::uint32_t j = index; j > 0; --j) {
                mtf[j] = mtf[j - 1];
            }
            mtf[0] = value;
        }
    }
    for (std::uint32_t i = 0; i < map_size; ++i) {
        if (values[i] >= ntrees) return false;
    }
    *out = std::move(values);
    return true;
}

// 读取变长无符号整数（NBLTYPES 与 NTREES 使用），返回 0..255
bool read_var_len_uint8(BitReader& br, std::uint32_t* out) {
    std::uint32_t bit = 0;
    if (!br.read_bits(1, &bit)) return false;
    if (bit == 0) {
        *out = 0;
        return true;
    }
    std::uint32_t n = 0;
    if (!br.read_bits(3, &n)) return false;
    if (n == 0) {
        *out = 1;
        return true;
    }
    std::uint32_t val = 0;
    if (!br.read_bits(static_cast<int>(n), &val)) return false;
    *out = val + (std::uint32_t(1) << n);
    return true;
}

struct BlockCategory {
    std::uint32_t num_types = 1;
    Huffman type_tree;
    Huffman len_tree;
    std::uint32_t block_type = 0;
    std::uint32_t block_count = 16777216;
    std::uint32_t prev_type = 1;  // 上一个块类型（初始 1）
    std::uint32_t cur_type = 0;   // 当前块类型（初始 0）

    bool switch_block(BitReader& br) {
        if (num_types <= 1) {
            block_count = 16777216;
            return true;
        }
        std::uint16_t code = 0;
        if (!type_tree.decode(br, &code)) return false;
        std::uint32_t new_type = 0;
        if (code == 0) {
            new_type = prev_type;
        } else if (code == 1) {
            new_type = cur_type + 1;
            if (new_type == num_types) new_type = 0;
        } else {
            new_type = static_cast<std::uint32_t>(code) - 2;
            if (new_type >= num_types) return false;
        }
        prev_type = cur_type;
        cur_type = new_type;
        block_type = new_type;
        return read_block_count(br, &block_count);
    }

    bool read_block_count(BitReader& br, std::uint32_t* out) const {
        static constexpr std::array<std::uint8_t, 26> kExtra = {
            2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 7, 8, 9, 10, 11, 12, 13, 24};
        static constexpr std::array<std::uint32_t, 26> kBase = {
            1, 5, 9, 13, 17, 25, 33, 41, 49, 65, 81, 97, 113, 145, 177, 209,
            241, 305, 369, 497, 753, 1265, 2289, 4337, 8433, 16625};
        std::uint16_t code = 0;
        if (!len_tree.decode(br, &code)) return false;
        if (code >= 26) return false;
        std::uint32_t extra = 0;
        if (kExtra[code] > 0 && !br.read_bits(kExtra[code], &extra)) return false;
        *out = kBase[code] + extra;
        return true;
    }
};

// 上下文模式查找表（RFC 7932 7.1）
constexpr std::array<std::uint8_t, 256> kLut0 = {
    0,  0,  0,  0,  0,  0,  0,  0,  0,  4,  4,  0,  0,  4,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    8, 12, 16, 12, 12, 20, 12, 16, 24, 28, 12, 12, 32, 12, 36, 12,
    44, 44, 44, 44, 44, 44, 44, 44, 44, 44, 32, 32, 24, 40, 28, 12,
    12, 48, 52, 52, 52, 48, 52, 52, 52, 48, 52, 52, 52, 52, 52, 48,
    52, 52, 52, 52, 52, 48, 52, 52, 52, 52, 52, 24, 12, 28, 12, 12,
    12, 56, 60, 60, 60, 56, 60, 60, 60, 56, 60, 60, 60, 60, 60, 56,
    60, 60, 60, 60, 60, 56, 60, 60, 60, 60, 60, 24, 12, 28, 12,  0,
    0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
    0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
    0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
    0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
    2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3,
    2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3,
    2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3,
    2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3};

constexpr std::array<std::uint8_t, 256> kLut1 = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1,
    1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1,
    1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2};

constexpr std::array<std::uint8_t, 256> kLut2 = {
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7};

#include "brotli_dictionary.inc"

int ferment_byte(std::uint8_t* word, int word_len, int pos) {
    if (word[pos] < 192) {
        if (word[pos] >= 97 && word[pos] <= 122) word[pos] ^= 32;
        return 1;
    }
    if (word[pos] < 224) {
        if (pos + 1 < word_len) word[pos + 1] ^= 32;
        return 2;
    }
    if (pos + 2 < word_len) word[pos + 2] ^= 5;
    return 3;
}

// 将静态字典引用展开成字节并追加到输出；返回是否成功
bool append_dictionary_reference(std::uint32_t copy_len, std::uint64_t distance,
                                 std::uint64_t max_backward, std::vector<std::uint8_t>* out,
                                 std::size_t target, std::uint8_t* p1, std::uint8_t* p2) {
    if (copy_len < 4 || copy_len > 24) return false;
    static constexpr std::array<std::uint8_t, 25> kNdbits = {
        0, 0, 0, 0, 10, 10, 11, 11, 10, 10, 10, 10, 10, 9, 9, 8, 7, 7, 8, 7, 7, 6, 6, 5, 5};
    std::array<std::uint32_t, 26> doffset{};
    for (int len = 0; len < 25; ++len) {
        std::uint32_t nwords = (len < 4) ? 0u : (std::uint32_t(1) << kNdbits[static_cast<std::size_t>(len)]);
        doffset[static_cast<std::size_t>(len) + 1] =
            doffset[static_cast<std::size_t>(len)] + static_cast<std::uint32_t>(len) * nwords;
    }
    const std::uint64_t word_id = distance - (max_backward + 1);
    const std::uint32_t nb = kNdbits[copy_len];
    const std::uint64_t nwords = std::uint64_t(1) << nb;
    const std::uint64_t index = word_id % nwords;
    const std::uint64_t transform_id = word_id >> nb;
    if (transform_id > 120) return false;
    const std::uint32_t base_off = doffset[copy_len] + static_cast<std::uint32_t>(index) * copy_len;
    if (base_off + copy_len > 122784) return false;

    std::uint8_t word[24];
    for (std::uint32_t i = 0; i < copy_len; ++i) word[i] = kStaticDictionary[base_off + i];
    int word_len = static_cast<int>(copy_len);
    const StaticTransform& tr = kStaticTransforms[transform_id];
    if (tr.type == 1) {
        if (word_len > 0) ferment_byte(word, word_len, 0);
    } else if (tr.type == 2) {
        int i = 0;
        while (i < word_len) i += ferment_byte(word, word_len, i);
    } else if (tr.type >= 3 && tr.type <= 11) {
        int omit = tr.type - 2;
        if (word_len < omit) {
            word_len = 0;
        } else {
            for (int i = 0; i < word_len - omit; ++i) word[i] = word[omit + i];
            word_len -= omit;
        }
    } else if (tr.type >= 12 && tr.type <= 20) {
        int omit = tr.type - 11;
        word_len = (word_len < omit) ? 0 : (word_len - omit);
    }
    const std::size_t total = static_cast<std::size_t>(tr.prefix_len) + static_cast<std::size_t>(word_len) +
                              static_cast<std::size_t>(tr.suffix_len);
    if (total > target - out->size()) return false;
    auto emit = [&](std::uint8_t b) {
        out->push_back(b);
        *p2 = *p1;
        *p1 = b;
    };
    for (std::uint32_t i = 0; i < tr.prefix_len; ++i) {
        emit(static_cast<std::uint8_t>(tr.prefix[i]));
    }
    for (int i = 0; i < word_len; ++i) emit(word[i]);
    for (std::uint32_t i = 0; i < tr.suffix_len; ++i) {
        emit(static_cast<std::uint8_t>(tr.suffix[i]));
    }
    return true;
}

class Decoder {
public:
    Decoder(const std::uint8_t* data, std::size_t size, std::size_t max_output)
        : br_(data, size), max_output_(max_output) {}

    ErrorCode run(std::vector<std::uint8_t>* out) {
        out_.clear();
        std::uint32_t window_bits = 0;
        if (!read_window_bits(&window_bits)) return fail(ErrorCode::ParseError);
        const std::size_t window_size = (std::size_t(1) << window_bits) - 16;

        // 跨 meta-block 持久状态
        std::array<std::uint32_t, 4> dist_rb = {4, 11, 15, 16};  // d[0]=最近
        std::uint8_t p1 = 0;
        std::uint8_t p2 = 0;
        bool done = false;

        while (!done) {
            std::uint32_t islast = 0;
            if (!br_.read_bits(1, &islast)) return fail(ErrorCode::ParseError);
            if (islast != 0) {
                std::uint32_t isempty = 0;
                if (!br_.read_bits(1, &isempty)) return fail(ErrorCode::ParseError);
                if (isempty != 0) {
                    done = true;
                    break;
                }
            }
            std::uint32_t mn_code = 0;
            if (!br_.read_bits(2, &mn_code)) return fail(ErrorCode::ParseError);
            if (mn_code == 3) {
                std::uint32_t reserved = 0;
                if (!br_.read_bits(1, &reserved) || reserved != 0) return fail(ErrorCode::ParseError);
                std::uint32_t mskipbytes = 0;
                if (!br_.read_bits(2, &mskipbytes)) return fail(ErrorCode::ParseError);
                std::uint32_t skiplen = 0;
                if (mskipbytes > 0) {
                    std::uint32_t v = 0;
                    if (!br_.read_bits(static_cast<int>(mskipbytes * 8), &v)) {
                        return fail(ErrorCode::ParseError);
                    }
                    skiplen = v + 1;
                }
                if (!align_to_byte_zero()) return fail(ErrorCode::ParseError);
                if (!br_.skip_aligned_bytes(skiplen)) return fail(ErrorCode::ParseError);
                if (islast != 0) done = true;
                continue;
            }
            const std::uint32_t nibbles = mn_code + 4;
            std::uint32_t mlen_m1 = 0;
            if (!br_.read_bits(static_cast<int>(nibbles * 4), &mlen_m1)) {
                return fail(ErrorCode::ParseError);
            }
            const std::uint32_t mlen = mlen_m1 + 1;
            if (out_.size() + mlen > max_output_) return fail(ErrorCode::OutOfRange);

            bool uncompressed = false;
            if (islast == 0) {
                std::uint32_t u = 0;
                if (!br_.read_bits(1, &u)) return fail(ErrorCode::ParseError);
                uncompressed = (u != 0);
            }
            if (uncompressed) {
                if (!align_to_byte_zero()) return fail(ErrorCode::ParseError);
                const std::size_t start = out_.size();
                out_.resize(start + mlen);
                if (!br_.read_aligned_bytes(out_.data() + start, mlen)) {
                    return fail(ErrorCode::ParseError);
                }
                for (std::uint32_t i = 0; i < mlen; ++i) {
                    std::uint8_t b = out_[start + i];
                    p2 = p1;
                    p1 = b;
                }
                if (islast != 0) done = true;
                continue;
            }

            ErrorCode block_err = decode_compressed_block(mlen, window_size, &dist_rb, &p1, &p2);
            if (block_err != ErrorCode::Ok) return block_err;
            if (islast != 0) done = true;
        }

        // 最后一字节未用位必须为 0
        if (!trailing_padding_zero()) return fail(ErrorCode::ParseError);
        *out = std::move(out_);
        return ErrorCode::Ok;
    }

private:
    ErrorCode fail(ErrorCode code) {
        err_ = code;
        return code;
    }

    bool read_window_bits(std::uint32_t* wbits) {
        std::uint32_t b = 0;
        if (!br_.read_bits(1, &b)) return false;
        if (b == 0) {
            *wbits = 16;
            return true;
        }
        std::uint32_t n = 0;
        if (!br_.read_bits(3, &n)) return false;
        if (n != 0) {
            *wbits = 17 + n;
            if (*wbits > 24) return false;
            return true;
        }
        std::uint32_t m = 0;
        if (!br_.read_bits(3, &m)) return false;
        if (m != 0) {
            *wbits = 8 + m;
            if (*wbits < 10 || *wbits > 24) return false;
            return true;
        }
        *wbits = 17;
        return true;
    }

    // 校验当前字节剩余位为 0 并对齐到字节边界
    bool align_to_byte_zero() {
        const std::size_t pos = br_.pos();
        const std::size_t mod = pos & 7;
        if (mod == 0) return true;
        const int rem = static_cast<int>(8 - mod);
        std::uint32_t bits = 0;
        if (!br_.peek_bits(rem, &bits)) return false;
        if ((bits & ((std::uint32_t(1) << rem) - 1)) != 0) return false;
        if (!br_.skip(rem)) return false;
        return true;
    }

    bool trailing_padding_zero() {
        const std::size_t pos = br_.pos();
        if ((pos & 7) == 0) return true;
        const int rem = static_cast<int>(8 - (pos & 7));
        if (pos + static_cast<std::size_t>(rem) > br_.size_bits()) return true;
        std::uint32_t bits = 0;
        if (!br_.peek_bits(rem, &bits)) return false;
        return (bits & ((std::uint32_t(1) << rem) - 1)) == 0;
    }

    static std::uint32_t literal_context(std::uint32_t cmode, std::uint8_t p1, std::uint8_t p2) {
        switch (cmode) {
            case 0: return static_cast<std::uint32_t>(p1) & 0x3fu;
            case 1: return static_cast<std::uint32_t>(p1) >> 2;
            case 2: return static_cast<std::uint32_t>(kLut0[p1] | kLut1[p2]);
            default: return (static_cast<std::uint32_t>(kLut2[p1]) << 3) |
                            static_cast<std::uint32_t>(kLut2[p2]);
        }
    }

    ErrorCode decode_compressed_block(std::uint32_t mlen, std::size_t window_size,
                                      std::array<std::uint32_t, 4>* dist_rb,
                                      std::uint8_t* p1, std::uint8_t* p2);

    BitReader br_;
    std::size_t max_output_ = 0;
    std::vector<std::uint8_t> out_;
    ErrorCode err_ = ErrorCode::ParseError;
};

ErrorCode Decoder::decode_compressed_block(std::uint32_t mlen, std::size_t window_size,
                                           std::array<std::uint32_t, 4>* dist_rb,
                                           std::uint8_t* p1, std::uint8_t* p2) {
    BlockCategory cats[3];
    for (int i = 0; i < 3; ++i) {
        std::uint32_t nv = 0;
        if (!read_var_len_uint8(br_, &nv)) return fail(ErrorCode::ParseError);
        std::uint32_t ntypes = nv + 1;
        if (ntypes < 1 || ntypes > 256) return fail(ErrorCode::ParseError);
        cats[i].num_types = ntypes;
        cats[i].block_type = 0;
        cats[i].prev_type = 1;
        cats[i].cur_type = 0;
        if (ntypes >= 2) {
            if (!read_prefix_code(br_, ntypes + 2, &cats[i].type_tree)) {
                return fail(ErrorCode::ParseError);
            }
            if (!read_prefix_code(br_, 26, &cats[i].len_tree)) {
                return fail(ErrorCode::ParseError);
            }
            if (!cats[i].read_block_count(br_, &cats[i].block_count)) {
                return fail(ErrorCode::ParseError);
            }
        } else {
            cats[i].block_count = 16777216;
        }
    }

    std::uint32_t npostfix = 0;
    if (!br_.read_bits(2, &npostfix)) return fail(ErrorCode::ParseError);
    std::uint32_t ndirect = 0;
    if (!br_.read_bits(4, &ndirect)) return fail(ErrorCode::ParseError);
    ndirect <<= npostfix;

    const std::uint32_t num_types_l = cats[0].num_types;
    std::vector<std::uint8_t> cmodes(num_types_l, 0);
    for (std::uint32_t i = 0; i < num_types_l; ++i) {
        std::uint32_t m = 0;
        if (!br_.read_bits(2, &m)) return fail(ErrorCode::ParseError);
        cmodes[i] = static_cast<std::uint8_t>(m);
    }

    std::uint32_t ntrees_l = 0;
    if (!read_var_len_uint8(br_, &ntrees_l)) return fail(ErrorCode::ParseError);
    ++ntrees_l;
    if (ntrees_l < 1 || ntrees_l > 256) return fail(ErrorCode::ParseError);
    std::vector<std::uint8_t> cmapl;
    if (ntrees_l >= 2) {
        if (!read_context_map(br_, 64u * num_types_l, ntrees_l, &cmapl)) {
            return fail(ErrorCode::ParseError);
        }
    } else {
        cmapl.assign(64u * num_types_l, 0);
    }

    std::uint32_t ntrees_d = 0;
    if (!read_var_len_uint8(br_, &ntrees_d)) return fail(ErrorCode::ParseError);
    ++ntrees_d;
    if (ntrees_d < 1 || ntrees_d > 256) return fail(ErrorCode::ParseError);
    std::vector<std::uint8_t> cmapd;
    if (ntrees_d >= 2) {
        if (!read_context_map(br_, 4u * cats[2].num_types, ntrees_d, &cmapd)) {
            return fail(ErrorCode::ParseError);
        }
    } else {
        cmapd.assign(4u * cats[2].num_types, 0);
    }

    std::vector<Huffman> lit_trees(ntrees_l);
    for (std::uint32_t i = 0; i < ntrees_l; ++i) {
        if (!read_prefix_code(br_, 256, &lit_trees[i])) return fail(ErrorCode::ParseError);
    }
    std::vector<Huffman> ic_trees(cats[1].num_types);
    for (std::uint32_t i = 0; i < cats[1].num_types; ++i) {
        if (!read_prefix_code(br_, 704, &ic_trees[i])) return fail(ErrorCode::ParseError);
    }
    const std::uint32_t dist_alphabet = 16 + ndirect + (48u << npostfix);
    std::vector<Huffman> dist_trees(ntrees_d);
    for (std::uint32_t i = 0; i < ntrees_d; ++i) {
        if (!read_prefix_code(br_, dist_alphabet, &dist_trees[i])) {
            return fail(ErrorCode::ParseError);
        }
    }

    static constexpr std::array<std::uint8_t, 24> kInsExtra = {
        0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 7, 8, 9, 10, 12, 14, 24};
    static constexpr std::array<std::uint32_t, 24> kInsBase = {
        0, 1, 2, 3, 4, 5, 6, 8, 10, 14, 18, 26, 34, 50, 66, 98, 130,
        194, 322, 578, 1090, 2114, 6210, 22594};
    static constexpr std::array<std::uint8_t, 24> kCopyExtra = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 7, 8, 9, 10, 24};
    static constexpr std::array<std::uint32_t, 24> kCopyBase = {
        2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 18, 22, 30, 38, 54, 70,
        102, 134, 198, 326, 582, 1094, 2118};

    const std::size_t target = out_.size() + mlen;
    while (out_.size() < target) {
        if (cats[1].block_count == 0) {
            if (!cats[1].switch_block(br_)) return fail(ErrorCode::ParseError);
        }
        --cats[1].block_count;
        std::uint16_t cmd = 0;
        if (cats[1].block_type >= ic_trees.size()) return fail(ErrorCode::ParseError);
        if (!ic_trees[cats[1].block_type].decode(br_, &cmd) || cmd >= 704) {
            return fail(ErrorCode::ParseError);
        }

        const std::uint32_t op = cmd;
        std::uint32_t icode = 0;
        std::uint32_t ccode = 0;
        bool implicit_dist0 = false;
        if (op < 128) {
            implicit_dist0 = true;
            icode = (op >> 3) & 7u;
            ccode = op & 7u;
            if (op >= 64) ccode += 8;
        } else if (op < 256) {
            const std::uint32_t s = op - 128;
            icode = (s >> 3) & 7u;
            ccode = s & 7u;
            if (op >= 192) ccode += 8;
        } else if (op < 320) {
            icode = 8 + (((op - 256) >> 3) & 7u);
            ccode = op & 7u;
        } else if (op < 384) {
            icode = 8 + (((op - 320) >> 3) & 7u);
            ccode = 8 + (op & 7u);
        } else if (op < 448) {
            icode = (op - 384) >> 3;
            ccode = 16 + (op & 7u);
        } else if (op < 512) {
            icode = 16 + (((op - 448) >> 3) & 7u);
            ccode = op & 7u;
        } else if (op < 576) {
            icode = 8 + (((op - 512) >> 3) & 7u);
            ccode = 16 + (op & 7u);
        } else if (op < 640) {
            icode = 16 + (((op - 576) >> 3) & 7u);
            ccode = 8 + (op & 7u);
        } else {
            icode = 16 + (((op - 640) >> 3) & 7u);
            ccode = 16 + (op & 7u);
        }
        if (icode >= 24 || ccode >= 24) return fail(ErrorCode::ParseError);

        std::uint32_t iextra = 0;
        if (kInsExtra[icode] > 0 && !br_.read_bits(kInsExtra[icode], &iextra)) {
            return fail(ErrorCode::ParseError);
        }
        const std::uint32_t insert_len = kInsBase[icode] + iextra;
        std::uint32_t cextra = 0;
        if (kCopyExtra[ccode] > 0 && !br_.read_bits(kCopyExtra[ccode], &cextra)) {
            return fail(ErrorCode::ParseError);
        }
        const std::uint32_t copy_len = kCopyBase[ccode] + cextra;

        if (insert_len > target - out_.size()) return fail(ErrorCode::ParseError);
        for (std::uint32_t i = 0; i < insert_len; ++i) {
            if (cats[0].block_count == 0) {
                if (!cats[0].switch_block(br_)) return fail(ErrorCode::ParseError);
            }
            --cats[0].block_count;
            if (cats[0].block_type >= num_types_l) return fail(ErrorCode::ParseError);
            const std::uint32_t cmode = cmodes[cats[0].block_type];
            const std::uint32_t cid = literal_context(cmode, *p1, *p2);
            const std::uint32_t tree_idx = cmapl[64u * cats[0].block_type + cid];
            if (tree_idx >= lit_trees.size()) return fail(ErrorCode::ParseError);
            std::uint16_t literal = 0;
            if (!lit_trees[tree_idx].decode(br_, &literal) || literal > 255) {
                return fail(ErrorCode::ParseError);
            }
            const std::uint8_t b = static_cast<std::uint8_t>(literal);
            out_.push_back(b);
            *p2 = *p1;
            *p1 = b;
        }
        if (out_.size() == target) break;

        std::uint64_t distance = 0;
        bool pushed_candidate = false;
        std::uint32_t dcode = 0;
        if (implicit_dist0) {
            distance = (*dist_rb)[0];
        } else {
            if (cats[2].block_count == 0) {
                if (!cats[2].switch_block(br_)) return fail(ErrorCode::ParseError);
            }
            --cats[2].block_count;
            const std::uint32_t cidd = copy_len == 2 ? 0u : copy_len == 3 ? 1u : copy_len == 4 ? 2u : 3u;
            const std::uint32_t tree_idx = cmapd[4u * cats[2].block_type + cidd];
            if (tree_idx >= dist_trees.size()) return fail(ErrorCode::ParseError);
            std::uint16_t dsym = 0;
            if (!dist_trees[tree_idx].decode(br_, &dsym)) return fail(ErrorCode::ParseError);
            dcode = dsym;
            if (dcode < 16) {
                if (dcode < 4) {
                    distance = (*dist_rb)[dcode];
                } else {
                    const std::uint32_t base_d = (*dist_rb)[(dcode < 10) ? 0 : 1];
                    static constexpr std::array<int, 12> kDelta = {
                        -1, 1, -2, 2, -3, 3, -1, 1, -2, 2, -3, 3};
                    const int delta = kDelta[dcode - 4];
                    const std::int64_t d = static_cast<std::int64_t>(base_d) + delta;
                    if (d <= 0) return fail(ErrorCode::ParseError);
                    distance = static_cast<std::uint64_t>(d);
                }
            } else if (dcode < 16 + ndirect) {
                distance = dcode - 15;
            } else {
                const std::uint32_t d = dcode - ndirect - 16;
                const std::uint32_t hcode = d >> npostfix;
                const std::uint32_t lcode = d & ((std::uint32_t(1) << npostfix) - 1);
                const std::uint32_t ndistbits = 1 + (d >> (npostfix + 1));
                if (ndistbits > 24) return fail(ErrorCode::ParseError);
                std::uint32_t dextra = 0;
                if (ndistbits > 0 && !br_.read_bits(static_cast<int>(ndistbits), &dextra)) {
                    return fail(ErrorCode::ParseError);
                }
                const std::uint64_t offset = ((std::uint64_t(2 + (hcode & 1u))) << ndistbits) - 4;
                distance = ((offset + dextra) << npostfix) + lcode + ndirect + 1;
            }
            if (distance == 0) return fail(ErrorCode::ParseError);
            pushed_candidate = (dcode != 0);
        }

        const std::uint64_t max_backward =
            std::min<std::uint64_t>(window_size, static_cast<std::uint64_t>(out_.size()));
        if (distance > max_backward) {
            if (!append_dictionary_reference(copy_len, distance, max_backward, &out_, target, p1, p2)) {
                return fail(ErrorCode::ParseError);
            }
            continue;
        }
        if (pushed_candidate) {
            (*dist_rb)[3] = (*dist_rb)[2];
            (*dist_rb)[2] = (*dist_rb)[1];
            (*dist_rb)[1] = (*dist_rb)[0];
            (*dist_rb)[0] = static_cast<std::uint32_t>(distance);
        }
        if (copy_len > target - out_.size()) return fail(ErrorCode::ParseError);
        const std::size_t src = out_.size() - static_cast<std::size_t>(distance);
        for (std::uint32_t i = 0; i < copy_len; ++i) {
            const std::uint8_t b = out_[src + i];
            out_.push_back(b);
            *p2 = *p1;
            *p1 = b;
        }
    }
    return ErrorCode::Ok;
}

}  // namespace

// 对外接口
Result<std::vector<std::uint8_t>> brotli_decode(const std::uint8_t* data, std::size_t size,
                                                std::size_t max_output) noexcept {
    if (data == nullptr && size > 0) return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    try {
        std::vector<std::uint8_t> out;
        Decoder decoder(data, size, max_output);
        ErrorCode err = decoder.run(&out);
        if (err != ErrorCode::Ok) return Unexpected<ErrorCode>(err);
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

}  // namespace termchart::font::parse::detail
