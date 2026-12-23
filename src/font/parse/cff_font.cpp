// cff_font.cpp —— CFF 表解析 + Type2 CharString 解释 + 共享光栅化
#include "src/font/parse/cff_font.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "src/font/parse/glyph_rasterizer.hpp"
#include "src/font/parse/variation_font.hpp"

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kCffTag = 0x43464620u;  // 'CFF '
constexpr std::uint32_t kCff2Tag = 0x43464632u; // 'CFF2'
constexpr int kMaxSubrDepth = 10;
constexpr std::size_t kMaxOperandStack = 48;   // Type2 规范固定上限
constexpr std::size_t kMaxInstructions = 100000;

// 跨 subr 共享的解释器预算：步数与 hint stem 计数不能被递归重置。
struct InterpretContext {
    std::size_t steps = 0;
    int stems = 0;
    std::uint32_t vsindex = 0;
};

struct IndexItem {
    std::uint32_t offset = 0;
    std::uint32_t length = 0;
};

struct IndexResult {
    std::vector<IndexItem> items{};
    std::size_t next = 0;
};

bool in_bounds(std::uint64_t offset, std::uint64_t count, std::size_t size) noexcept {
    return offset <= size && count <= size - offset;
}

std::uint16_t rd16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::int32_t rd32s(const std::uint8_t* p) noexcept {
    return static_cast<std::int32_t>((static_cast<std::uint32_t>(p[0]) << 24) |
                                     (static_cast<std::uint32_t>(p[1]) << 16) |
                                     (static_cast<std::uint32_t>(p[2]) << 8) |
                                     static_cast<std::uint32_t>(p[3]));
}

std::uint32_t rd32(const std::uint8_t* p) noexcept {
    return static_cast<std::uint32_t>(rd32s(p));
}

Result<IndexResult> parse_index(const std::uint8_t* data, std::size_t size,
                                std::size_t pos) noexcept {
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
        const std::uint32_t next_off = read_off(out.next + static_cast<std::size_t>(i + 1) * off_size);
        if (next_off < prev || next_off - 1 > size || base + (next_off - 1) > size) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        out.items.push_back(IndexItem{static_cast<std::uint32_t>(base + (prev - 1)), next_off - prev});
        prev = next_off;
    }
    out.next = base + (prev - 1);
    return out;
}

struct DictEntry {
    int op = 0;
    std::vector<double> args{};
};

bool read_number(const std::uint8_t* d, std::size_t size, std::size_t& pos,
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
Result<IndexResult> parse_index_cff2(const std::uint8_t* data, std::size_t size,
                                     std::size_t pos) noexcept {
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
        const std::uint32_t next_off = read_off(out.next + static_cast<std::size_t>(i + 1) * off_size);
        if (next_off < prev || !in_bounds(base, next_off - 1, size)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        out.items.push_back(IndexItem{static_cast<std::uint32_t>(base + prev - 1), next_off - prev});
        prev = next_off;
    }
    out.next = base + prev - 1;
    return out;
}

Result<std::vector<DictEntry>> parse_dict(const std::uint8_t* data, std::size_t size) noexcept {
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
}

bool dict_value(const std::vector<DictEntry>& dict, int op, std::size_t index,
                double& out) noexcept {
    for (const auto& e : dict) {
        if (e.op == op && index < e.args.size()) {
            out = e.args[index];
            return true;
        }
    }
    return false;
}

bool parse_fd_select(const std::uint8_t* d, std::size_t size, std::size_t off,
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

std::vector<std::uint8_t> index_bytes(const IndexResult& index, std::uint32_t i,
                                      const std::uint8_t* data) noexcept {
    if (i >= index.items.size()) {
        return {};
    }
    const auto& item = index.items[i];
    return std::vector<std::uint8_t>(data + item.offset, data + item.offset + item.length);
}

int subr_bias(std::size_t count) noexcept {
    if (count < 1240) return 107;
    if (count < 33900) return 1131;
    return 32768;
}

void push_point(std::vector<std::vector<Point>>& contours, double x, double y_up) noexcept {
    if (contours.empty()) {
        contours.emplace_back();
    }
    contours.back().push_back(Point{x, -y_up});
}

void append_line(std::vector<std::vector<Point>>& contours, double x, double y) noexcept {
    push_point(contours, x, y);
}

void append_cubic(std::vector<std::vector<Point>>& contours, double x0, double y0, double cx1,
                  double cy1, double cx2, double cy2, double x3, double y3,
                  int depth = 0) noexcept {
    const double dx = x3 - x0;
    const double dy = y3 - y0;
    const double len = std::sqrt(dx * dx + dy * dy);
    const double d1 = len > 0.0 ? std::abs(dx * (cy1 - y0) - dy * (cx1 - x0)) / len : 0.0;
    const double d2 = len > 0.0 ? std::abs(dx * (cy2 - y0) - dy * (cx2 - x0)) / len : 0.0;
    if (depth >= 12 || (d1 <= 1.0 && d2 <= 1.0)) {
        push_point(contours, x3, y3);
        return;
    }
    const double ax = (x0 + cx1) / 2.0, ay = (y0 + cy1) / 2.0;
    const double bx = (cx1 + cx2) / 2.0, by = (cy1 + cy2) / 2.0;
    const double cx = (cx2 + x3) / 2.0, cy = (cy2 + y3) / 2.0;
    const double mx = (ax + bx) / 2.0, my = (ay + by) / 2.0;
    const double nx = (bx + cx) / 2.0, ny = (by + cy) / 2.0;
    const double px = (mx + nx) / 2.0, py = (my + ny) / 2.0;
    append_cubic(contours, x0, y0, ax, ay, mx, my, px, py, depth + 1);
    append_cubic(contours, px, py, nx, ny, cx, cy, x3, y3, depth + 1);
}

bool interpret(const std::vector<std::uint8_t>& cs,
               const std::vector<std::vector<std::uint8_t>>& local_subrs,
               const std::vector<std::vector<std::uint8_t>>& global_subrs,
               std::vector<std::vector<Point>>& out, InterpretContext& ctx,
               bool cff2 = false, const ItemVariationStore* var_store = nullptr,
               const std::vector<double>* coords = nullptr, int depth = 0) noexcept {
    if (depth > kMaxSubrDepth) {
        return false;
    }
    std::vector<double> stack;
    double x = 0.0;
    double y = 0.0;
    const auto pop = [&]() -> double {
        if (stack.empty()) return 0.0;
        const double v = stack.back();
        stack.pop_back();
        return v;
    };
    std::size_t pos = 0;
    while (pos < cs.size()) {
        if (++ctx.steps > kMaxInstructions) {
            return false;
        }
        const std::uint8_t b = cs[pos++];
        if (b == 12) {
            if (pos >= cs.size()) return false;
            const std::uint8_t sub = cs[pos++];
            if (sub == 3 || sub == 4 || sub == 35 || sub == 36 || sub == 37) {
                return false;  // flex 系列暂不支持，fail-loud 而不是画错。
            }
            return false;
        }
        if (b <= 21) {
            switch (b) {
                case 1: case 3: case 18: case 23:  // stem hints：只计数、不执行
                    ctx.stems += static_cast<int>(stack.size() / 2);
                    stack.clear();
                    break;
                case 4: {  // vmoveto
                    if (stack.size() == 1) stack.clear();
                    y += pop();
                    if (!out.empty() && out.back().size() < 2) out.pop_back();
                    out.emplace_back();
                    push_point(out, x, y);
                    break;
                }
                case 5:  // rlineto：操作数按 (dx,dy) 顺序自栈底取
                    for (std::size_t i = 0; i + 1 < stack.size(); i += 2) {
                        x += stack[i];
                        y += stack[i + 1];
                        append_line(out, x, y);
                    }
                    stack.clear();
                    break;
                case 6:  // hlineto
                    for (std::size_t i = 0; i < stack.size(); ++i) {
                        if (i % 2 == 0) x += stack[i]; else y += stack[i];
                        append_line(out, x, y);
                    }
                    stack.clear();
                    break;
                case 7:  // vlineto
                    for (std::size_t i = 0; i < stack.size(); ++i) {
                        if (i % 2 == 0) y += stack[i]; else x += stack[i];
                        append_line(out, x, y);
                    }
                    stack.clear();
                    break;
                case 8:  // rrcurveto
                    while (stack.size() >= 6) {
                        const double dy3 = pop(), dx3 = pop();
                        const double dy2 = pop(), dx2 = pop();
                        const double dy1 = pop(), dx1 = pop();
                        append_cubic(out, x, y, x + dx1, y + dy1, x + dx1 + dx2, y + dy1 + dy2,
                                     x + dx1 + dx2 + dx3, y + dy1 + dy2 + dy3);
                        x += dx1 + dx2 + dx3;
                        y += dy1 + dy2 + dy3;
                    }
                    break;
                case 10: {  // callsubr
                    const int idx = static_cast<int>(pop()) + subr_bias(local_subrs.size());
                    if (idx < 0 || static_cast<std::size_t>(idx) >= local_subrs.size()) return false;
                    if (!interpret(local_subrs[idx], local_subrs, global_subrs, out, ctx, cff2,
                                   var_store, coords, depth + 1)) return false;
                    break;
                }
                case 11:
                    return true;
                case 14:  // endchar；4/5 个操作数是旧 seac 组合字形，本层不静默吞掉
                    if (stack.size() == 4 || stack.size() == 5) {
                        return false;
                    }
                    return true;
                case 15:  // CFF2 vsindex
                    if (!cff2) return false;
                    ctx.vsindex = static_cast<std::uint32_t>(pop());
                    stack.clear();
                    if (var_store == nullptr || ctx.vsindex >= var_store->data_count()) return false;
                    break;
                case 16: {  // CFF2 blend
                    if (!cff2 || var_store == nullptr || coords == nullptr) return false;
                    const int n = static_cast<int>(pop());
                    if (n <= 0 || n > 512) return false;
                    std::vector<double> scalars;
                    if (!var_store->scalars(ctx.vsindex, *coords, scalars)) return false;
                    const std::size_t k = scalars.size();
                    const std::size_t need = static_cast<std::size_t>(n) * (k + 1);
                    if (stack.size() < need) return false;
                    const std::size_t start = stack.size() - need;
                    std::vector<double> blended;
                    blended.reserve(n);
                    for (int i = 0; i < n; ++i) {
                        double value = stack[start + i];
                        for (std::size_t j = 0; j < k; ++j) {
                            value += scalars[j] * stack[start + static_cast<std::size_t>(n) +
                                                        static_cast<std::size_t>(i) * k + j];
                        }
                        blended.push_back(value);
                    }
                    stack.resize(start);
                    stack.insert(stack.end(), blended.begin(), blended.end());
                    break;
                }
                case 19: case 20: {  // hintmask / cntrmask
                    stack.clear();
                    const std::size_t bytes = static_cast<std::size_t>((ctx.stems + 7) / 8);
                    if (bytes > cs.size() - pos) return false;
                    pos += bytes;
                    break;
                }
                case 21: {  // rmoveto
                    if (stack.size() == 3) stack.erase(stack.begin());
                    const double dy = pop(), dx = pop();
                    x += dx; y += dy;
                    if (!out.empty() && out.back().size() < 2) out.pop_back();
                    out.emplace_back();
                    push_point(out, x, y);
                    break;
                }
                case 22: {  // hmoveto
                    if (stack.size() == 2) stack.erase(stack.begin());
                    x += pop();
                    if (!out.empty() && out.back().size() < 2) out.pop_back();
                    out.emplace_back();
                    push_point(out, x, y);
                    break;
                }
                case 29: {  // callgsubr
                    const int idx = static_cast<int>(pop()) + subr_bias(global_subrs.size());
                    if (idx < 0 || static_cast<std::size_t>(idx) >= global_subrs.size()) return false;
                    if (!interpret(global_subrs[idx], local_subrs, global_subrs, out, ctx, cff2,
                                   var_store, coords, depth + 1)) return false;
                    break;
                }
                default:
                    return false;  // flex/hvcurveto 等未实现算子，明确 Unsupported。
            }
            continue;
        }
        double value = 0.0;
        std::size_t operand_pos = pos - 1;
        if (!read_number(cs.data(), cs.size(), operand_pos, value)) {
            return false;
        }
        pos = operand_pos;
        if (stack.size() >= (cff2 ? 513u : kMaxOperandStack)) {
            return false;
        }
        stack.push_back(value);
    }
    return true;
}

}  // namespace

CffBackend::CffBackend(SfntReader reader, const LoadOptions& options) noexcept
    : reader_(std::move(reader)) {
    const SfntTable table = reader_.has(kCffTag) ? reader_.table(kCffTag) : reader_.table(kCff2Tag);
    if (!table.valid() || table.length < 4) {
        error_ = ErrorCode::Unsupported;
        return;
    }
    const std::uint8_t* d = table.data;
    const std::size_t size = table.length;
    if (reader_.has(kCff2Tag)) {
        cff2_ = true;
        if (size < 5 || d[0] != 2 || d[2] != 5) {
            error_ = ErrorCode::ParseError;
            return;
        }
        const std::size_t top_size = rd16(d + 3);
        const std::size_t globals_off = 5 + top_size;
        if (globals_off > size) {
            error_ = ErrorCode::ParseError;
            return;
        }
        auto top_dict = parse_dict(d + 5, top_size);
        if (!top_dict) {
            error_ = top_dict.error();
            return;
        }
        double charstrings_off = 0.0;
        double fdarray_off = 0.0;
        double fdselect_off = 0.0;
        double varstore_off = 0.0;
        if (!dict_value(*top_dict, 17, 0, charstrings_off) ||
            !dict_value(*top_dict, 1236, 0, fdarray_off)) {
            error_ = ErrorCode::ParseError;
            return;
        }
        const bool has_fdselect = dict_value(*top_dict, 1237, 0, fdselect_off);
        const bool has_varstore = dict_value(*top_dict, 24, 0, varstore_off);
        auto globals_index = parse_index_cff2(d, size, globals_off);
        auto charstrings_index = parse_index_cff2(d, size, static_cast<std::size_t>(charstrings_off));
        auto fd_index = parse_index_cff2(d, size, static_cast<std::size_t>(fdarray_off));
        if (!globals_index || !charstrings_index || !fd_index || fd_index->items.empty()) {
            error_ = ErrorCode::ParseError;
            return;
        }
        for (const auto& item : charstrings_index->items) {
            charstrings_.push_back(std::vector<std::uint8_t>(d + item.offset, d + item.offset + item.length));
        }
        for (const auto& item : globals_index->items) {
            global_subrs_.push_back(std::vector<std::uint8_t>(d + item.offset, d + item.offset + item.length));
        }
        for (const auto& item : fd_index->items) {
            auto fd_dict = parse_dict(d + item.offset, item.length);
            if (!fd_dict) {
                error_ = fd_dict.error();
                return;
            }
            double psize = 0.0;
            double poff = 0.0;
            std::vector<std::vector<std::uint8_t>> subs;
            std::uint32_t fd_vsindex = 0;
            if (dict_value(*fd_dict, 18, 0, psize) && dict_value(*fd_dict, 18, 1, poff)) {
                const std::size_t off = static_cast<std::size_t>(poff);
                const std::size_t len = static_cast<std::size_t>(psize);
                if (off > size || len > size - off) {
                    error_ = ErrorCode::ParseError;
                    return;
                }
                auto priv = parse_dict(d + off, len);
                if (!priv) {
                    error_ = priv.error();
                    return;
                }
                double subrs_off = 0.0;
                if (dict_value(*priv, 19, 0, subrs_off)) {
                    auto subrs_index = parse_index_cff2(d + off, len, static_cast<std::size_t>(subrs_off));
                    if (!subrs_index) {
                        error_ = subrs_index.error();
                        return;
                    }
                    for (const auto& s : subrs_index->items) {
                        subs.push_back(std::vector<std::uint8_t>(d + off + s.offset,
                                                                 d + off + s.offset + s.length));
                    }
                }
                double vi = 0.0;
                if (dict_value(*priv, 22, 0, vi)) {
                    fd_vsindex = static_cast<std::uint32_t>(vi);
                }
            }
            local_subrs_.push_back(std::move(subs));
            fd_vsindex_.push_back(fd_vsindex);
        }
        if (has_fdselect) {
            if (!parse_fd_select(d, size, static_cast<std::size_t>(fdselect_off),
                                 reader_.glyph_count(), fd_select_) ||
                fd_select_.size() != reader_.glyph_count()) {
                error_ = ErrorCode::ParseError;
                return;
            }
            for (std::uint8_t fd : fd_select_) {
                if (fd >= local_subrs_.size()) {
                    error_ = ErrorCode::OutOfRange;
                    return;
                }
            }
        } else {
            fd_select_.assign(reader_.glyph_count(), 0);
        }
        if (has_varstore) {
            const std::size_t off = static_cast<std::size_t>(varstore_off);
            if (off + 2 > size) {
                error_ = ErrorCode::ParseError;
                return;
            }
            const std::size_t len = rd16(d + off);
            if (off + 2 + len > size) {
                error_ = ErrorCode::ParseError;
                return;
            }
            std::size_t consumed = 0;
            auto parsed = ItemVariationStore::parse(d + off + 2, len, consumed);
            if (!parsed) {
                error_ = parsed.error();
                return;
            }
            var_store_ = std::move(*parsed);
            auto variation = VariationStore::load(reader_, options);
            if (!variation) {
                error_ = variation.error();
                return;
            }
            coords_ = variation->coords();
        }
        valid_ = true;
        identity_ = next_backend_identity();
        return;
    }
    const std::size_t hdr = d[2];
    if (hdr < 4 || hdr > size) {
        error_ = ErrorCode::ParseError;
        return;
    }
    auto names = parse_index(d, size, hdr);
    if (!names) {
        error_ = names.error();
        return;
    }
    auto tops = parse_index(d, size, names->next);
    if (!tops) {
        error_ = tops.error();
        return;
    }
    auto strings = parse_index(d, size, tops->next);
    if (!strings) {
        error_ = strings.error();
        return;
    }
    auto globals_index = parse_index(d, size, strings->next);
    if (!globals_index) {
        error_ = globals_index.error();
        return;
    }
    if (tops->items.empty()) {
        error_ = ErrorCode::ParseError;
        return;
    }
    auto top_dict = parse_dict(d + tops->items[0].offset, tops->items[0].length);
    if (!top_dict) {
        error_ = top_dict.error();
        return;
    }
    double charstrings_off = 0.0;
    if (!dict_value(*top_dict, 17, 0, charstrings_off)) {
        error_ = ErrorCode::ParseError;
        return;
    }
    auto charstrings_index = parse_index(d, size, static_cast<std::size_t>(charstrings_off));
    if (!charstrings_index) {
        error_ = ErrorCode::ParseError;
        return;
    }
    for (const auto& item : charstrings_index->items) {
        charstrings_.push_back(std::vector<std::uint8_t>(d + item.offset, d + item.offset + item.length));
    }
    for (const auto& item : globals_index->items) {
        global_subrs_.push_back(std::vector<std::uint8_t>(d + item.offset, d + item.offset + item.length));
    }
    const auto parse_private_subrs = [&](double psize, double poff,
                                         std::vector<std::vector<std::uint8_t>>& subs) -> bool {
        if (psize < 0.0 || poff < 0.0) {
            return false;
        }
        const std::size_t off = static_cast<std::size_t>(poff);
        const std::size_t len = static_cast<std::size_t>(psize);
        if (off > size || len > size - off) {
            return false;
        }
        auto priv = parse_dict(d + off, len);
        if (!priv) {
            return false;
        }
        double subrs_off = 0.0;
        if (dict_value(*priv, 19, 0, subrs_off)) {
            // Local Subrs INDEX 位于 Private DICT 之后，上界必须是整个 CFF 表剩余空间。
            auto subrs_index = parse_index(d + off, size - off, static_cast<std::size_t>(subrs_off));
            if (!subrs_index) {
                return false;
            }
            for (const auto& item : subrs_index->items) {
                subs.push_back(std::vector<std::uint8_t>(d + off + item.offset,
                                                         d + off + item.offset + item.length));
            }
        }
        return true;
    };

    double ros = 0.0;
    double fdarray_off = 0.0;
    double fdselect_off = 0.0;
    const bool has_ros = dict_value(*top_dict, 1230 /* ROS = 12 30 */, 0, ros);
    const bool has_fd = dict_value(*top_dict, 1236 /* FDArray */, 0, fdarray_off) &&
                        dict_value(*top_dict, 1237 /* FDSelect */, 0, fdselect_off);
    if (has_ros && has_fd) {
        cid_keyed_ = true;
        auto fd_index = parse_index(d, size, static_cast<std::size_t>(fdarray_off));
        if (!fd_index) {
            error_ = fd_index.error();
            return;
        }
        local_subrs_.clear();
        for (const auto& item : fd_index->items) {
            auto fd_dict = parse_dict(d + item.offset, item.length);
            if (!fd_dict) {
                error_ = fd_dict.error();
                return;
            }
            std::vector<std::vector<std::uint8_t>> subs;
            double psize = 0.0;
            double poff = 0.0;
            if (dict_value(*fd_dict, 18, 0, psize) && dict_value(*fd_dict, 18, 1, poff)) {
                if (!parse_private_subrs(psize, poff, subs)) {
                    error_ = ErrorCode::ParseError;
                    return;
                }
            }
            local_subrs_.push_back(std::move(subs));
        }
        const bool fd_select_ok = parse_fd_select(d, size, static_cast<std::size_t>(fdselect_off),
                                                  reader_.glyph_count(), fd_select_);
        if (local_subrs_.empty() || !fd_select_ok ||
            fd_select_.size() != reader_.glyph_count()) {
            error_ = ErrorCode::ParseError;
            return;
        }
        for (std::uint8_t fd : fd_select_) {
            if (fd >= local_subrs_.size()) {
                error_ = ErrorCode::OutOfRange;
                return;
            }
        }
    } else {
        double private_size = 0.0;
        double private_off = 0.0;
        if (dict_value(*top_dict, 18, 0, private_size) &&
            dict_value(*top_dict, 18, 1, private_off)) {
            std::vector<std::vector<std::uint8_t>> subs;
            if (!parse_private_subrs(private_size, private_off, subs)) {
                error_ = ErrorCode::ParseError;
                return;
            }
            local_subrs_.push_back(std::move(subs));
        }
    }
    if (local_subrs_.empty()) {
        local_subrs_.emplace_back();
    }
    valid_ = true;
    identity_ = next_backend_identity();
}

TtfMetrics CffBackend::metrics(double pixel_size) const noexcept {
    if (!valid_ || !(pixel_size > 0.0)) {
        return TtfMetrics{};
    }
    const TtfMetrics em = reader_.metrics();
    const double s = pixel_size / reader_.units_per_em();
    return TtfMetrics{em.ascent * s, em.descent * s, em.line_gap * s};
}

Result<std::vector<std::vector<Point>>> CffBackend::contours(std::uint16_t glyph) const noexcept {
    if (!valid_) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    const auto cached = outline_cache_.find(glyph);
    if (cached != outline_cache_.end()) {
        return cached->second;
    }
    if (glyph >= charstrings_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    const std::size_t fd = fd_select_.empty() ? 0 : (glyph < fd_select_.size() ? fd_select_[glyph] : 0);
    if (fd >= local_subrs_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::vector<Point>> out;
    InterpretContext ctx;
    if (cff2_) {
        ctx.vsindex = fd < fd_vsindex_.size() ? fd_vsindex_[fd] : 0;
    }
    if (!interpret(charstrings_[glyph], local_subrs_[fd], global_subrs_, out, ctx, cff2_,
                   cff2_ ? &var_store_ : nullptr, cff2_ ? &coords_ : nullptr)) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    for (auto& contour : out) {
        if (contour.size() < 2) {
            contour.clear();
        }
    }
    out.erase(std::remove_if(out.begin(), out.end(),
                             [](const std::vector<Point>& c) { return c.empty(); }),
              out.end());
    // 非空 CharString 却零轮廓：几乎总是 seac / 未实现算子被静默吞掉。
    // 宁可 Unsupported 也不要假装空格，避免"加载成功但整页空白"。
    if (!charstrings_[glyph].empty() && out.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    outline_cache_[glyph] = out;
    return out;
}

Result<TtfGlyph> CffBackend::glyph(char32_t cp, double pixel_size) const noexcept {
    return glyph_id(glyph_index(cp), pixel_size);
}

Result<TtfGlyph> CffBackend::glyph_id(std::uint16_t gid, double pixel_size) const noexcept {
    const std::uint64_t key = (static_cast<std::uint64_t>(gid) << 32) |
                              (static_cast<std::uint64_t>(static_cast<std::uint32_t>(pixel_size * 4.0 + 0.5)));
    const auto cached = bitmap_cache_.find(key);
    if (cached != bitmap_cache_.end()) {
        return cached->second;
    }
    auto path = contours(gid);
    if (!path) {
        return Unexpected<ErrorCode>(path.error());
    }
    const double s = valid_ && pixel_size > 0.0 ? pixel_size / reader_.units_per_em() : 0.0;
    const double advance_px = static_cast<double>(advance_units(gid)) * s;
    auto raster = rasterize_contours(*path, s > 0.0 ? s : 1.0, advance_px);
    if (!raster) {
        return raster;
    }
    bitmap_cache_[key] = *raster;
    return *raster;
}

Result<GlyphOutline> CffBackend::glyph_outline(char32_t cp, double pixel_size) const noexcept {
    return glyph_outline_id(glyph_index(cp), pixel_size);
}

Result<GlyphOutline> CffBackend::glyph_outline_id(std::uint16_t gid,
                                                  double pixel_size) const noexcept {
    auto path = contours(gid);
    if (!path) {
        return Unexpected<ErrorCode>(path.error());
    }
    GlyphOutline out;
    const double s = valid_ && pixel_size > 0.0 ? pixel_size / reader_.units_per_em() : 0.0;
    out.advance_x = static_cast<double>(advance_units(gid)) * s;
    out.contours = std::move(*path);
    for (auto& contour : out.contours) {
        for (Point& p : contour) {
            p.x *= s;
            p.y *= s;
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
