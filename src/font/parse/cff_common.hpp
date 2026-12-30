// cff_common.hpp —— font/parse 内部共享的 CFF INDEX/DICT 读写底座（CFF1/CFF2）
//
// cff_font（只读解析）与 font/transform 的 subset / font_convert 共用同一份
// INDEX/DICT/FDSelect 解析原语，禁止写侧另抄一套。
#ifndef TERMCHART_FONT_PARSE_CFF_COMMON_HPP
#define TERMCHART_FONT_PARSE_CFF_COMMON_HPP

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "termchart/core/expected.hpp"

namespace termchart::font::parse::detail {

inline bool in_bounds(std::uint64_t offset, std::uint64_t count, std::size_t size) noexcept {
    return offset <= size && count <= size - offset;
}

inline std::uint16_t rd16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

inline std::int32_t rd32s(const std::uint8_t* p) noexcept {
    return static_cast<std::int32_t>((static_cast<std::uint32_t>(p[0]) << 24) |
                                     (static_cast<std::uint32_t>(p[1]) << 16) |
                                     (static_cast<std::uint32_t>(p[2]) << 8) |
                                     static_cast<std::uint32_t>(p[3]));
}

inline std::uint32_t rd32(const std::uint8_t* p) noexcept {
    return static_cast<std::uint32_t>(rd32s(p));
}

struct IndexItem {
    std::uint32_t offset = 0;
    std::uint32_t length = 0;
};

struct IndexResult {
    std::vector<IndexItem> items{};
    std::size_t next = 0;
};

inline Result<IndexResult> parse_index(const std::uint8_t* data, std::size_t size,
                                       std::size_t pos) noexcept {
    try {
        if (pos + 2 > size) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        IndexResult out;
        const std::uint16_t count = rd16(data + pos);
        out.next = pos + 2;
        if (count == 0) {
            return out;
        }
        if (out.next + 1 > size) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::uint8_t off_size = data[out.next++];
        if (off_size == 0 || off_size > 4) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::size_t table_size = static_cast<std::size_t>(count + 1) * off_size;
        if (out.next + table_size > size) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const auto read_off = [&](std::size_t at) -> std::uint32_t {
            std::uint32_t v = 0;
            for (std::uint8_t i = 0; i < off_size; ++i) v = (v << 8) | data[at + i];
            return v;
        };
        std::uint32_t prev = read_off(out.next);
        if (prev != 1) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::size_t base = out.next + table_size;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint32_t next_off =
                read_off(out.next + static_cast<std::size_t>(i + 1) * off_size);
            if (next_off < prev || next_off - 1 > size || base + (next_off - 1) > size) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            out.items.push_back(
                IndexItem{static_cast<std::uint32_t>(base + (prev - 1)), next_off - prev});
            prev = next_off;
        }
        out.next = base + (prev - 1);
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

struct DictEntry {
    int op = 0;
    std::vector<double> args{};
};

inline bool read_number(const std::uint8_t* d, std::size_t size, std::size_t& pos,
                        double& out) noexcept {
    if (pos >= size) {
        return false;
    }
    const std::uint8_t b = d[pos++];
    if (b >= 32 && b <= 246) {
        out = static_cast<double>(static_cast<int>(b) - 139);
        return true;
    }
    if (b >= 247 && b <= 250) {
        if (pos + 1 > size) return false;
        out = static_cast<double>((static_cast<int>(b) - 247) * 256 + d[pos] + 108);
        pos += 1;
        return true;
    }
    if (b >= 251 && b <= 254) {
        if (pos + 1 > size) return false;
        out = static_cast<double>(-(static_cast<int>(b) - 251) * 256 - d[pos] - 108);
        pos += 1;
        return true;
    }
    if (b == 30) {  // real number：nibble 编码，0x0F 结束
        std::string text;
        bool done = false;
        while (pos < size && !done) {
            const std::uint8_t byte = d[pos++];
            for (int half = 0; half < 2 && !done; ++half) {
                const std::uint8_t nib = half == 0 ? static_cast<std::uint8_t>(byte >> 4)
                                                   : static_cast<std::uint8_t>(byte & 0x0Fu);
                if (nib <= 9) {
                    text.push_back(static_cast<char>('0' + nib));
                } else if (nib == 0x0A) {
                    text.push_back('.');
                } else if (nib == 0x0B) {
                    text.push_back('E');
                } else if (nib == 0x0C) {
                    text += "E-";
                } else if (nib == 0x0E) {
                    text.push_back('-');
                } else if (nib == 0x0F) {
                    done = true;
                }
                // 0x0D 保留，忽略。
            }
        }
        if (!done || text.empty() || text == "-" || text == "E" || text == "E-") {
            return false;
        }
        char* end = nullptr;
        out = std::strtod(text.c_str(), &end);
        return end != nullptr && *end == '\0';
    }
    if (b == 28) {
        if (pos + 2 > size) return false;
        out = static_cast<double>(static_cast<std::int16_t>(rd16(d + pos)));
        pos += 2;
        return true;
    }
    if (b == 29) {
        if (pos + 4 > size) return false;
        out = static_cast<double>(rd32s(d + pos));
        pos += 4;
        return true;
    }
    if (b == 255) {
        if (pos + 4 > size) return false;
        out = static_cast<double>(rd32s(d + pos)) / 65536.0;
        pos += 4;
        return true;
    }
    return false;
}

// CFF2 INDEX 的 count 是 uint32（CFF 是 uint16）；其余布局相同。
inline Result<IndexResult> parse_index_cff2(const std::uint8_t* data, std::size_t size,
                                            std::size_t pos) noexcept {
    try {
        if (!in_bounds(pos, 4, size)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        IndexResult out;
        const std::uint32_t count = rd32(data + pos);
        out.next = pos + 4;
        if (count == 0) {
            return out;
        }
        if (out.next >= size) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::uint8_t off_size = data[out.next++];
        if (off_size == 0 || off_size > 4) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::uint64_t table_size = (static_cast<std::uint64_t>(count) + 1) * off_size;
        if (!in_bounds(out.next, table_size, size)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const auto read_off = [&](std::size_t at) -> std::uint32_t {
            std::uint32_t v = 0;
            for (std::uint8_t i = 0; i < off_size; ++i) v = (v << 8) | data[at + i];
            return v;
        };
        const std::uint32_t first = read_off(out.next);
        if (first != 1) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::size_t base = out.next + static_cast<std::size_t>(table_size);
        std::uint32_t prev = first;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint32_t next_off =
                read_off(out.next + static_cast<std::size_t>(i + 1) * off_size);
            if (next_off < prev || !in_bounds(base, next_off - 1, size)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            out.items.push_back(
                IndexItem{static_cast<std::uint32_t>(base + prev - 1), next_off - prev});
            prev = next_off;
        }
        out.next = base + prev - 1;
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

inline Result<std::vector<DictEntry>> parse_dict(const std::uint8_t* data,
                                                 std::size_t size) noexcept {
    try {
        std::vector<DictEntry> out;
        DictEntry current;
        std::size_t pos = 0;
        while (pos < size) {
            const std::uint8_t b = data[pos];
            if (b == 12) {
                if (pos + 1 >= size) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                current.op = 1200 + data[pos + 1];
                pos += 2;
                out.push_back(std::move(current));
                current = DictEntry{};
                continue;
            }
            if (b <= 21 || b == 22 || b == 23 || b == 24) {
                current.op = b;
                ++pos;
                out.push_back(std::move(current));
                current = DictEntry{};
                continue;
            }
            double value = 0.0;
            if (!read_number(data, size, pos, value)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            current.args.push_back(value);
        }
        return out;
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

inline bool dict_value(const std::vector<DictEntry>& dict, int op, std::size_t index,
                       double& out) noexcept {
    for (const auto& e : dict) {
        if (e.op == op && index < e.args.size()) {
            out = e.args[index];
            return true;
        }
    }
    return false;
}

inline bool parse_fd_select(const std::uint8_t* d, std::size_t size, std::size_t off,
                            std::uint16_t num_glyphs, std::vector<std::uint8_t>& out) noexcept {
    if (off >= size) {
        return false;
    }
    const std::uint8_t format = d[off];
    if (format == 0) {
        if (num_glyphs > size - off - 1) {
            return false;
        }
        out.assign(d + off + 1, d + off + 1 + num_glyphs);
        return true;
    }
    if (format != 3 || off + 3 > size) {
        return false;
    }
    const std::uint16_t ranges = rd16(d + off + 1);
    if (ranges == 0 || off + 3 + 3ULL * ranges + 2 > size) {
        return false;
    }
    out.assign(num_glyphs, 0);
    std::uint16_t prev = 0;
    for (std::uint32_t i = 0; i < ranges; ++i) {
        const std::uint8_t* r = d + off + 3 + 3 * i;
        const std::uint16_t first = rd16(r);
        const std::uint8_t fd = r[2];
        if (first > num_glyphs || first < prev) {
            return false;
        }
        const std::uint16_t next = (i + 1 < ranges)
                                       ? rd16(d + off + 3 + 3 * (i + 1))
                                       : rd16(d + off + 3 + 3 * ranges);  // sentinel
        if (next > num_glyphs || next < first) {
            return false;
        }
        for (std::uint16_t g = first; g < next; ++g) {
            out[g] = fd;
        }
        prev = next;
    }
    return prev == num_glyphs &&
           rd16(d + off + 3 + 3 * ranges) == num_glyphs;  // sentinel 校验
}

inline int subr_bias(std::size_t count) noexcept {
    if (count < 1240) return 107;
    if (count < 33900) return 1131;
    return 32768;
}

}  // namespace termchart::font::parse::detail

#endif  // TERMCHART_FONT_PARSE_CFF_COMMON_HPP
