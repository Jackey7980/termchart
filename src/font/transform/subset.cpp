// subset.cpp —— L06 字体写侧：字体子集化（P5）
//
// 结构：
//   1. 通用字节读写 / INDEX 写出 / DICT 数字重编码；
//   2. glyf/loca 复合字形闭包与重映射、hmtx/hhea/maxp/head 重建；
//   3. cmap format 4/12 重建、post format 2 字形名重映射；
//   4. COLR v0 闭包与重映射、SVG 文档区间重映射；
//   5. CFF1 表重建（CharStrings 过滤、charset/Encoding 重写、FDSelect 重建）；
//   6. 表策略（布局/变体/位图表丢弃或报错）与 subset_font 主流程。
#include "termchart/font/transform/subset.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "src/font/parse/cff_common.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"

namespace termchart::font::transform {
namespace {

namespace pd = termchart::font::parse::detail;
using termchart::ErrorCode;

// ---------------------------------------------------------------------------
// 1. 字节读写与基础编码
// ---------------------------------------------------------------------------

void put_u16(std::vector<std::uint8_t>& v, std::uint16_t x) {
    v.push_back(static_cast<std::uint8_t>(x >> 8));
    v.push_back(static_cast<std::uint8_t>(x & 0xFF));
}

void put_u32(std::vector<std::uint8_t>& v, std::uint32_t x) {
    v.push_back(static_cast<std::uint8_t>(x >> 24));
    v.push_back(static_cast<std::uint8_t>((x >> 16) & 0xFF));
    v.push_back(static_cast<std::uint8_t>((x >> 8) & 0xFF));
    v.push_back(static_cast<std::uint8_t>(x & 0xFF));
}

void write_u16_at(std::vector<std::uint8_t>& v, std::size_t at, std::uint16_t x) {
    v[at] = static_cast<std::uint8_t>(x >> 8);
    v[at + 1] = static_cast<std::uint8_t>(x & 0xFF);
}

void write_u32_at(std::vector<std::uint8_t>& v, std::size_t at, std::uint32_t x) {
    v[at] = static_cast<std::uint8_t>(x >> 24);
    v[at + 1] = static_cast<std::uint8_t>((x >> 16) & 0xFF);
    v[at + 2] = static_cast<std::uint8_t>((x >> 8) & 0xFF);
    v[at + 3] = static_cast<std::uint8_t>(x & 0xFF);
}

bool table_bytes(const pd::SfntReader& reader, std::uint32_t tag,
                 std::vector<std::uint8_t>& out) {
    const pd::SfntTable t = reader.table(tag);
    if (!t.valid()) {
        return false;
    }
    out.assign(t.data, t.data + t.length);
    return true;
}

/// CFF INDEX 写出：items 为空时写出 2 字节计数 0。
std::vector<std::uint8_t> build_index(const std::vector<std::vector<std::uint8_t>>& items) {
    std::vector<std::uint8_t> out;
    if (items.empty()) {
        put_u16(out, 0);
        return out;
    }
    std::size_t total = 0;
    for (const auto& item : items) {
        total += item.size();
    }
    const std::uint32_t max_off = static_cast<std::uint32_t>(total + 1);
    std::uint8_t off_size = 1;
    if (max_off > 0xFFFFu) {
        off_size = 2;
    }
    if (max_off > 0xFFFFFFu) {
        off_size = 3;
    }
    if (max_off > 0xFFFFFFFFu) {
        off_size = 4;
    }
    put_u16(out, static_cast<std::uint16_t>(items.size()));
    out.push_back(off_size);
    auto put_off = [&](std::uint32_t off) {
        for (int i = off_size - 1; i >= 0; --i) {
            out.push_back(static_cast<std::uint8_t>((off >> (8 * i)) & 0xFF));
        }
    };
    std::uint32_t off = 1;
    put_off(off);
    for (const auto& item : items) {
        off += static_cast<std::uint32_t>(item.size());
        put_off(off);
    }
    for (const auto& item : items) {
        out.insert(out.end(), item.begin(), item.end());
    }
    return out;
}

bool append_dict_number(std::vector<std::uint8_t>& out, double v) {
    if (!std::isfinite(v)) {
        return false;
    }
    const double rounded = std::round(v);
    const double tol = 1e-9 * std::max(1.0, std::fabs(v));
    if (std::fabs(v - rounded) <= tol && rounded >= -2147483648.0 &&
        rounded <= 2147483647.0) {
        const std::int64_t iv = static_cast<std::int64_t>(rounded);
        if (iv >= -107 && iv <= 107) {
            out.push_back(static_cast<std::uint8_t>(iv + 139));
            return true;
        }
        if (iv >= 108 && iv <= 1131) {
            const std::uint32_t x = static_cast<std::uint32_t>(iv - 108);
            out.push_back(static_cast<std::uint8_t>(247 + x / 256));
            out.push_back(static_cast<std::uint8_t>(x % 256));
            return true;
        }
        if (iv >= -1131 && iv <= -108) {
            const std::uint32_t x = static_cast<std::uint32_t>(-iv - 108);
            out.push_back(static_cast<std::uint8_t>(251 + x / 256));
            out.push_back(static_cast<std::uint8_t>(x % 256));
            return true;
        }
        if (iv >= -32768 && iv <= 32767) {
            out.push_back(28);
            out.push_back(static_cast<std::uint8_t>((iv >> 8) & 0xFF));
            out.push_back(static_cast<std::uint8_t>(iv & 0xFF));
            return true;
        }
        out.push_back(29);
        const std::uint32_t u = static_cast<std::uint32_t>(static_cast<std::int32_t>(iv));
        put_u32(out, u);
        return true;
    }
    // real：十进制文本 -> nibble 编码。
    char buf[64];
    const int n = std::snprintf(buf, sizeof(buf), "%.10g", v);
    if (n <= 0 || n >= static_cast<int>(sizeof(buf))) {
        return false;
    }
    std::vector<std::uint8_t> nibs;
    for (int i = 0; i < n; ++i) {
        const char c = buf[i];
        if (c >= '0' && c <= '9') {
            nibs.push_back(static_cast<std::uint8_t>(c - '0'));
        } else if (c == '.') {
            nibs.push_back(0x0A);
        } else if (c == 'E' || c == 'e') {
            if (i + 1 < n && buf[i + 1] == '-') {
                nibs.push_back(0x0C);
                ++i;
            } else {
                if (i + 1 < n && buf[i + 1] == '+') {
                    ++i;
                }
                nibs.push_back(0x0B);
            }
        } else if (c == '-') {
            nibs.push_back(0x0E);
        } else {
            return false;
        }
    }
    nibs.push_back(0x0F);
    if (nibs.size() % 2 != 0) {
        nibs.push_back(0x0F);
    }
    out.push_back(30);
    for (std::size_t i = 0; i + 1 < nibs.size(); i += 2) {
        out.push_back(static_cast<std::uint8_t>((nibs[i] << 4) | nibs[i + 1]));
    }
    return true;
}

bool encode_dict(const std::vector<pd::DictEntry>& entries, std::vector<std::uint8_t>& out) {
    for (const auto& e : entries) {
        for (double a : e.args) {
            if (!append_dict_number(out, a)) {
                return false;
            }
        }
        if (e.op >= 1200) {
            out.push_back(12);
            out.push_back(static_cast<std::uint8_t>(e.op - 1200));
        } else {
            out.push_back(static_cast<std::uint8_t>(e.op));
        }
    }
    return true;
}

std::size_t find_dict_entry(const std::vector<pd::DictEntry>& dict, int op) {
    for (std::size_t i = 0; i < dict.size(); ++i) {
        if (dict[i].op == op) {
            return i;
        }
    }
    return dict.size();
}

bool dict_int(const std::vector<pd::DictEntry>& dict, int op, double& out) {
    if (!pd::dict_value(dict, op, 0, out)) {
        return false;
    }
    if (!std::isfinite(out) || out < 0.0 || out > 4294967295.0 ||
        std::floor(out) != out) {
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// 3. cmap / post 重建
// ---------------------------------------------------------------------------

std::vector<std::uint8_t> build_cmap_subtable4(
    const std::vector<std::pair<std::uint32_t, std::uint16_t>>& mappings) {
    struct Seg {
        std::uint16_t start;
        std::uint16_t end;
        std::int16_t delta;
    };
    std::vector<Seg> segs;
    for (const auto& [cp, gid] : mappings) {
        if (cp > 0xFFFFu || cp == 0xFFFFu || gid == 0) {
            continue;
        }
        const std::uint16_t c = static_cast<std::uint16_t>(cp);
        const std::uint16_t delta_u =
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(gid) - c);
        if (!segs.empty() && segs.back().end != 0xFFFFu &&
            static_cast<std::uint16_t>(segs.back().end + 1) == c &&
            static_cast<std::uint16_t>(static_cast<std::uint16_t>(segs.back().end) +
                                       static_cast<std::uint16_t>(segs.back().delta)) + 1 ==
                gid) {
            segs.back().end = c;
            continue;
        }
        segs.push_back(Seg{c, c, static_cast<std::int16_t>(delta_u)});
    }
    segs.push_back(Seg{0xFFFF, 0xFFFF, 1});

    const std::size_t seg_count = segs.size();
    std::uint16_t search_range = 1;
    std::uint16_t entry_selector = 0;
    while (static_cast<std::size_t>(search_range) * 2 <= seg_count) {
        search_range = static_cast<std::uint16_t>(search_range * 2);
        ++entry_selector;
    }
    search_range = static_cast<std::uint16_t>(search_range * 2);
    const std::uint16_t range_shift =
        static_cast<std::uint16_t>(seg_count * 2 - search_range);

    std::vector<std::uint8_t> out;
    put_u16(out, 4);
    put_u16(out, static_cast<std::uint16_t>(16 + 8 * seg_count));
    put_u16(out, 0);
    put_u16(out, static_cast<std::uint16_t>(seg_count * 2));
    put_u16(out, search_range);
    put_u16(out, entry_selector);
    put_u16(out, range_shift);
    for (const auto& s : segs) put_u16(out, s.end);
    put_u16(out, 0);
    for (const auto& s : segs) put_u16(out, s.start);
    for (const auto& s : segs) put_u16(out, static_cast<std::uint16_t>(s.delta));
    for (std::size_t i = 0; i < seg_count; ++i) put_u16(out, 0);
    return out;
}

std::vector<std::uint8_t> build_cmap_subtable12(
    const std::vector<std::pair<std::uint32_t, std::uint16_t>>& mappings) {
    struct Group {
        std::uint32_t start;
        std::uint32_t end;
        std::uint32_t start_gid;
    };
    std::vector<Group> groups;
    for (const auto& [cp, gid] : mappings) {
        if (gid == 0) {
            continue;
        }
        if (!groups.empty() && groups.back().end != 0xFFFFFFFFu &&
            groups.back().end + 1 == cp &&
            groups.back().start_gid + (cp - groups.back().start) == gid) {
            groups.back().end = cp;
            continue;
        }
        groups.push_back(Group{cp, cp, gid});
    }
    std::vector<std::uint8_t> out;
    put_u16(out, 12);
    put_u16(out, 0);
    put_u32(out, static_cast<std::uint32_t>(16 + 12 * groups.size()));
    put_u32(out, 0);
    put_u32(out, static_cast<std::uint32_t>(groups.size()));
    for (const auto& g : groups) {
        put_u32(out, g.start);
        put_u32(out, g.end);
        put_u32(out, g.start_gid);
    }
    return out;
}

std::vector<std::uint8_t> build_cmap_table(
    const std::vector<std::pair<std::uint32_t, std::uint16_t>>& mappings) {
    std::vector<std::uint8_t> sub4 = build_cmap_subtable4(mappings);
    std::vector<std::uint8_t> sub12 = build_cmap_subtable12(mappings);
    std::vector<std::uint8_t> out;
    put_u16(out, 0);  // version
    put_u16(out, 2);  // numTables
    put_u16(out, 3); put_u16(out, 1); put_u32(out, 20);
    put_u16(out, 3); put_u16(out, 10); put_u32(out, static_cast<std::uint32_t>(20 + sub4.size()));
    out.insert(out.end(), sub4.begin(), sub4.end());
    out.insert(out.end(), sub12.begin(), sub12.end());
    return out;
}

Result<std::vector<std::uint8_t>> rebuild_post(
    const std::vector<std::uint8_t>& post, const std::vector<std::uint16_t>& new_to_old,
    std::uint16_t old_n) {
    if (post.size() < 32) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint32_t version = pd::rd32(post.data());
    if (version == 0x00030000u) {
        return post;
    }
    if (version == 0x00010000u) {
        // 标准 Mac 名（258 个）：转成 format 2，用标准索引保留名称。
        if (old_n != 258) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        std::vector<std::uint8_t> out(post.begin(), post.begin() + 32);
        write_u32_at(out, 0, 0x00020000u);
        put_u16(out, static_cast<std::uint16_t>(new_to_old.size()));
        for (std::uint16_t old : new_to_old) {
            put_u16(out, old);
        }
        return out;
    }
    if (version != 0x00020000u) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    if (post.size() < 34) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint16_t count = pd::rd16(post.data() + 32);
    if (count != old_n || post.size() < 34 + 2u * static_cast<std::size_t>(count)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::uint16_t> old_idx(count);
    std::uint32_t max_custom = 0;
    for (std::uint16_t i = 0; i < count; ++i) {
        old_idx[i] = pd::rd16(post.data() + 34 + 2u * i);
        if (old_idx[i] >= 258) {
            max_custom = std::max<std::uint32_t>(max_custom, old_idx[i] - 257u);
        }
    }
    // 自定义名按索引顺序存放：每个 Pascal 字符串。
    std::vector<std::vector<std::uint8_t>> custom;
    std::size_t pos = 34 + 2u * static_cast<std::size_t>(count);
    for (std::uint32_t i = 0; i < max_custom; ++i) {
        if (pos >= post.size()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::size_t len = post[pos++];
        if (pos + len > post.size()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        custom.emplace_back(post.begin() + static_cast<std::ptrdiff_t>(pos),
                            post.begin() + static_cast<std::ptrdiff_t>(pos + len));
        pos += len;
    }
    std::vector<std::uint8_t> out(post.begin(), post.begin() + 32);
    write_u32_at(out, 0, 0x00020000u);
    put_u16(out, static_cast<std::uint16_t>(new_to_old.size()));
    std::vector<std::vector<std::uint8_t>> new_custom;
    std::vector<std::uint16_t> new_idx;
    new_idx.reserve(new_to_old.size());
    for (std::uint16_t old : new_to_old) {
        const std::uint16_t idx = old_idx[old];
        if (idx < 258) {
            new_idx.push_back(idx);
        } else {
            const std::uint32_t ci = idx - 258u;
            const std::size_t ni = new_custom.size();
            if (ni + 258 > 0xFFFFu) {
                return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
            }
            new_custom.push_back(ci < custom.size() ? custom[ci] : std::vector<std::uint8_t>{});
            new_idx.push_back(static_cast<std::uint16_t>(258 + ni));
        }
    }
    for (std::uint16_t idx : new_idx) {
        put_u16(out, idx);
    }
    for (const auto& name : new_custom) {
        if (name.size() > 255) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        out.push_back(static_cast<std::uint8_t>(name.size()));
        out.insert(out.end(), name.begin(), name.end());
    }
    return out;
}

// ---------------------------------------------------------------------------
// 4. glyf/loca、复合字形闭包与重映射
// ---------------------------------------------------------------------------

struct ComponentRef {
    std::size_t pos = 0;  // 复合字形内 glyphIndex 字段位置
    std::uint16_t gid = 0;
};

/// 解析复合字形组件引用；简单字形或空字形返回空列表。
Result<std::vector<ComponentRef>> parse_composite_refs(const std::uint8_t* g, std::size_t len,
                                                       std::uint16_t old_n) {
    if (len == 0) {
        return std::vector<ComponentRef>{};
    }
    if (len < 10) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::int16_t contours = static_cast<std::int16_t>(pd::rd16(g));
    if (contours >= 0) {
        return std::vector<ComponentRef>{};
    }
    std::vector<ComponentRef> refs;
    std::size_t pos = 10;
    while (true) {
        if (pos + 4 > len) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::uint16_t flags = pd::rd16(g + pos);
        const std::uint16_t gid = pd::rd16(g + pos + 2);
        refs.push_back(ComponentRef{pos + 2, gid});
        if (gid >= old_n) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        pos += 4;
        const std::size_t args_bytes = (flags & 0x0001u) != 0 ? 4 : 2;
        if (pos + args_bytes > len) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        pos += args_bytes;
        std::size_t xf_bytes = 0;
        if ((flags & 0x0008u) != 0) {
            xf_bytes = 2;
        } else if ((flags & 0x0040u) != 0) {
            xf_bytes = 4;
        } else if ((flags & 0x0080u) != 0) {
            xf_bytes = 8;
        }
        if (pos + xf_bytes > len) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        pos += xf_bytes;
        if ((flags & 0x0020u) == 0) {  // MORE_COMPONENTS
            break;
        }
        if (refs.size() > 1024) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
    }
    return refs;
}

struct GlyfSpan {
    std::vector<std::uint32_t> offsets{};  // 长度 old_n + 1
};

/// 读取 loca 得到各字形在原 glyf 中的偏移；校验单调与边界。
Result<GlyfSpan> parse_loca(const std::uint8_t* loca, std::size_t loca_len, std::size_t glyf_len,
                            std::int16_t loc_format, std::uint16_t old_n) {
    if (loc_format != 0 && loc_format != 1) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::size_t entry = loc_format == 0 ? 2 : 4;
    if (loca_len < (static_cast<std::size_t>(old_n) + 1) * entry) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    GlyfSpan span;
    span.offsets.resize(static_cast<std::size_t>(old_n) + 1);
    std::uint32_t prev = 0;
    for (std::size_t i = 0; i <= old_n; ++i) {
        const std::uint32_t off =
            loc_format == 0 ? static_cast<std::uint32_t>(pd::rd16(loca + 2 * i)) * 2u
                            : pd::rd32(loca + 4 * i);
        if (i > 0 && off < prev) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        if (off > glyf_len) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        span.offsets[i] = off;
        prev = off;
    }
    return span;
}

// ---------------------------------------------------------------------------
// 5. COLR v0 与 SVG 表
// ---------------------------------------------------------------------------

struct ColrV0 {
    struct Base {
        std::uint16_t gid = 0;
        std::uint16_t first = 0;
        std::uint16_t num = 0;
    };
    struct Layer {
        std::uint16_t gid = 0;
        std::uint16_t palette = 0;
    };
    std::vector<Base> bases{};
    std::vector<Layer> layers{};
};

Result<ColrV0> parse_colr_v0(const std::vector<std::uint8_t>& t, std::uint16_t old_n) {
    if (t.size() < 2) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint16_t version = pd::rd16(t.data());
    if (version == 1) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    if (version != 0 || t.size() < 14) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint16_t num_base = pd::rd16(t.data() + 2);
    const std::uint32_t base_off = pd::rd32(t.data() + 4);
    const std::uint32_t layer_off = pd::rd32(t.data() + 8);
    const std::uint16_t num_layer = pd::rd16(t.data() + 12);
    if (!pd::in_bounds(base_off, 6ULL * num_base, t.size()) ||
        !pd::in_bounds(layer_off, 4ULL * num_layer, t.size())) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    ColrV0 out;
    out.layers.resize(num_layer);
    for (std::uint32_t i = 0; i < num_layer; ++i) {
        const std::uint8_t* p = t.data() + layer_off + 4u * i;
        out.layers[i].gid = pd::rd16(p);
        out.layers[i].palette = pd::rd16(p + 2);
        if (out.layers[i].gid >= old_n) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
    }
    out.bases.resize(num_base);
    for (std::uint32_t i = 0; i < num_base; ++i) {
        const std::uint8_t* p = t.data() + base_off + 6u * i;
        out.bases[i].gid = pd::rd16(p);
        out.bases[i].first = pd::rd16(p + 2);
        out.bases[i].num = pd::rd16(p + 4);
        if (out.bases[i].gid >= old_n ||
            static_cast<std::uint32_t>(out.bases[i].first) + out.bases[i].num > num_layer) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
    }
    return out;
}

std::vector<std::uint8_t> build_colr_v0(const ColrV0& colr,
                                        const std::vector<std::uint16_t>& new_to_old,
                                        const std::vector<std::int32_t>& old_to_new) {
    struct NewBase {
        std::uint16_t gid;
        std::uint16_t first;
        std::uint16_t num;
    };
    std::unordered_map<std::uint32_t, std::size_t> base_by_gid;
    for (std::size_t i = 0; i < colr.bases.size(); ++i) {
        base_by_gid.emplace(colr.bases[i].gid, i);
    }
    std::vector<NewBase> bases;
    std::vector<ColrV0::Layer> layers;
    for (std::size_t ng = 0; ng < new_to_old.size(); ++ng) {
        const std::uint16_t old = new_to_old[ng];
        const auto it = base_by_gid.find(old);
        if (it == base_by_gid.end()) {
            continue;
        }
        const ColrV0::Base& b = colr.bases[it->second];
        const std::uint16_t first_layer = static_cast<std::uint16_t>(layers.size());
        std::uint16_t emitted = 0;
        for (std::uint32_t k = 0; k < b.num; ++k) {
            const ColrV0::Layer& src = colr.layers[b.first + k];
            const std::int32_t ng_layer = old_to_new[src.gid];
            if (ng_layer < 0) {
                continue;  // 闭包保证不会出现
            }
            layers.push_back(ColrV0::Layer{static_cast<std::uint16_t>(ng_layer), src.palette});
            ++emitted;
        }
        bases.push_back(
            NewBase{static_cast<std::uint16_t>(ng), first_layer, emitted});
    }
    std::vector<std::uint8_t> out;
    put_u16(out, 0);
    put_u16(out, static_cast<std::uint16_t>(bases.size()));
    put_u32(out, 14);
    put_u32(out, static_cast<std::uint32_t>(14 + 6 * bases.size()));
    put_u16(out, static_cast<std::uint16_t>(layers.size()));
    for (const auto& b : bases) {
        put_u16(out, b.gid);
        put_u16(out, b.first);
        put_u16(out, b.num);
    }
    for (const auto& l : layers) {
        put_u16(out, l.gid);
        put_u16(out, l.palette);
    }
    return out;
}

struct SvgRange {
    std::uint16_t first = 0;
    std::uint16_t last = 0;
    std::vector<std::uint8_t> doc{};
};

Result<std::vector<SvgRange>> parse_svg_table(const std::vector<std::uint8_t>& t,
                                              std::uint16_t old_n) {
    if (t.size() < 8) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    if (pd::rd16(t.data()) != 0) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    const std::uint16_t count = pd::rd16(t.data() + 2);
    if (!pd::in_bounds(8, 12ULL * count, t.size())) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<SvgRange> out;
    out.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint8_t* p = t.data() + 8 + 12u * i;
        const std::uint16_t first = pd::rd16(p);
        const std::uint16_t last = pd::rd16(p + 2);
        const std::uint32_t off = pd::rd32(p + 4);
        const std::uint32_t len = pd::rd32(p + 8);
        if (last < first || last >= old_n || !pd::in_bounds(off, len, t.size())) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        SvgRange r;
        r.first = first;
        r.last = last;
        r.doc.assign(t.begin() + static_cast<std::ptrdiff_t>(off),
                     t.begin() + static_cast<std::ptrdiff_t>(off + len));
        out.push_back(std::move(r));
    }
    return out;
}

std::vector<std::uint8_t> build_svg_table(const std::vector<SvgRange>& ranges,
                                          const std::vector<std::uint16_t>& new_to_old,
                                          const std::vector<std::int32_t>& old_to_new) {
    struct NewRange {
        std::uint16_t first;
        std::uint16_t last;
        std::uint32_t off;
        std::uint32_t len;
    };
    std::vector<NewRange> kept;
    std::vector<std::uint8_t> docs;
    const std::size_t header_and_entries = 8 + 12 * ranges.size();
    (void)header_and_entries;
    for (const auto& r : ranges) {
        bool found = false;
        std::uint16_t new_first = 0;
        std::uint16_t new_last = 0;
        for (std::size_t ng = 0; ng < new_to_old.size(); ++ng) {
            const std::uint16_t old = new_to_old[ng];
            if (old < r.first || old > r.last) {
                continue;
            }
            if (!found) {
                new_first = static_cast<std::uint16_t>(ng);
                found = true;
            }
            new_last = static_cast<std::uint16_t>(ng);
        }
        (void)old_to_new;
        if (!found) {
            continue;
        }
        NewRange nr{new_first, new_last, 0, static_cast<std::uint32_t>(r.doc.size())};
        kept.push_back(nr);
        docs.insert(docs.end(), r.doc.begin(), r.doc.end());
    }
    std::vector<std::uint8_t> out;
    put_u16(out, 0);
    put_u16(out, static_cast<std::uint16_t>(kept.size()));
    put_u32(out, static_cast<std::uint32_t>(8 + 12 * kept.size()));
    std::uint32_t off = static_cast<std::uint32_t>(8 + 12 * kept.size());
    for (auto& nr : kept) {
        nr.off = off;
        off += nr.len;
    }
    for (const auto& nr : kept) {
        put_u16(out, nr.first);
        put_u16(out, nr.last);
        put_u32(out, nr.off);
        put_u32(out, nr.len);
    }
    out.insert(out.end(), docs.begin(), docs.end());
    return out;
}

// ---------------------------------------------------------------------------
// 6. CFF1 子集：解析与重建
// ---------------------------------------------------------------------------

struct PrivateBlob {
    bool present = false;
    std::vector<std::uint8_t> bytes{};  // private dict + local subrs
    std::size_t dict_size = 0;          // private dict 自身长度
};

Result<PrivateBlob> build_private_blob(const std::vector<std::uint8_t>& raw, std::size_t poff,
                                       std::size_t psize) {
    if (!pd::in_bounds(poff, psize, raw.size())) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    auto dict_res = pd::parse_dict(raw.data() + poff, psize);
    if (!dict_res) {
        return Unexpected<ErrorCode>(dict_res.error());
    }
    std::vector<pd::DictEntry> entries = *dict_res;
    const std::size_t sub_idx = find_dict_entry(entries, 19);
    PrivateBlob pb;
    pb.present = true;
    if (sub_idx == entries.size()) {
        pb.bytes.assign(raw.begin() + static_cast<std::ptrdiff_t>(poff),
                        raw.begin() + static_cast<std::ptrdiff_t>(poff + psize));
        pb.dict_size = psize;
        return pb;
    }
    if (entries[sub_idx].args.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const double sub_d = entries[sub_idx].args[0];
    if (!std::isfinite(sub_d) || sub_d < 0.0 || sub_d > 4294967295.0 ||
        std::floor(sub_d) != sub_d) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::size_t sub_off = static_cast<std::size_t>(sub_d);
    if (sub_off > raw.size() - poff) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    auto sub_res = pd::parse_index(raw.data(), raw.size(), poff + sub_off);
    if (!sub_res) {
        return Unexpected<ErrorCode>(sub_res.error());
    }
    std::vector<std::uint8_t> local_raw(
        raw.begin() + static_cast<std::ptrdiff_t>(poff + sub_off),
        raw.begin() + static_cast<std::ptrdiff_t>(sub_res->next));
    // Subrs 偏移改为"紧随 private dict 之后"，长度需自洽迭代。
    std::size_t len_guess = psize;
    std::vector<std::uint8_t> dict_bytes;
    bool converged = false;
    for (int it = 0; it < 16; ++it) {
        entries[sub_idx].args[0] = static_cast<double>(len_guess);
        dict_bytes.clear();
        if (!encode_dict(entries, dict_bytes)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        if (dict_bytes.size() == len_guess) {
            converged = true;
            break;
        }
        len_guess = dict_bytes.size();
    }
    if (!converged) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    pb.dict_size = dict_bytes.size();
    pb.bytes = dict_bytes;
    pb.bytes.insert(pb.bytes.end(), local_raw.begin(), local_raw.end());
    return pb;
}

struct CffFontData {
    std::vector<std::uint8_t> raw{};
    std::size_t hdr_size = 4;
    std::vector<std::uint8_t> name_raw{};
    std::vector<std::uint8_t> string_raw{};
    std::vector<std::uint8_t> global_raw{};
    std::vector<pd::DictEntry> top{};
    std::vector<pd::IndexItem> charstrings{};
    std::vector<std::uint16_t> sid{};  // 每旧 glyph 的 SID
    bool cid = false;
    std::vector<PrivateBlob> privates{};  // 非 CID：1 项；CID：每 FD 一项
    std::vector<std::vector<pd::DictEntry>> fd_dicts{};
    std::vector<std::uint8_t> fdselect{};  // 每旧 glyph 的 FD 索引
    bool enc_custom = false;
    std::vector<int> code_by_gid{};            // 旧 gid -> 基础编码 code，-1 表示无
    std::vector<std::pair<int, int>> supps{};  // (code, SID)
};

Status parse_custom_charset(const std::vector<std::uint8_t>& raw, std::size_t off,
                             std::uint16_t old_n, std::vector<std::uint16_t>& sid) {
    if (off >= raw.size()) {
        return ErrorCode::ParseError;
    }
    const std::uint8_t fmt = raw[off];
    std::size_t pos = off + 1;
    sid.assign(old_n, 0);
    if (fmt == 0) {
        if (!pd::in_bounds(pos, 2ULL * (old_n - 1u), raw.size())) {
            return ErrorCode::ParseError;
        }
        for (std::uint32_t g = 1; g < old_n; ++g) {
            sid[g] = pd::rd16(raw.data() + pos);
            pos += 2;
        }
        return ErrorCode::Ok;
    }
    if (fmt != 1 && fmt != 2) {
        return ErrorCode::ParseError;
    }
    std::uint32_t g = 1;
    while (g < old_n) {
        const std::size_t head = fmt == 1 ? 3 : 4;
        if (!pd::in_bounds(pos, head, raw.size())) {
            return ErrorCode::ParseError;
        }
        const std::uint16_t first = pd::rd16(raw.data() + pos);
        const std::uint32_t n_left =
            fmt == 1 ? raw[pos + 2] : static_cast<std::uint32_t>(pd::rd16(raw.data() + pos + 2));
        pos += head;
        if (n_left > static_cast<std::uint32_t>(old_n) - g) {
            return ErrorCode::ParseError;
        }
        for (std::uint32_t k = 0; k <= n_left; ++k) {
            const std::uint32_t s = static_cast<std::uint32_t>(first) + k;
            if (s > 0xFFFFu) {
                return ErrorCode::ParseError;
            }
            sid[g++] = static_cast<std::uint16_t>(s);
        }
    }
    return ErrorCode::Ok;
}

Status parse_custom_encoding(const std::vector<std::uint8_t>& raw, std::size_t off,
                             std::uint16_t old_n, CffFontData& out) {
    if (off >= raw.size()) {
        return ErrorCode::ParseError;
    }
    const std::uint8_t fmt = raw[off];
    const bool supp = (fmt & 0x80u) != 0;
    const std::uint8_t base = static_cast<std::uint8_t>(fmt & 0x7Fu);
    if (base > 1) {
        return ErrorCode::ParseError;
    }
    std::size_t pos = off + 1;
    out.code_by_gid.assign(old_n, -1);
    if (base == 0) {
        if (pos >= raw.size()) {
            return ErrorCode::ParseError;
        }
        const std::uint32_t n_codes = raw[pos++];
        if (n_codes > static_cast<std::uint32_t>(old_n) - 1u ||
            !pd::in_bounds(pos, n_codes, raw.size())) {
            return ErrorCode::ParseError;
        }
        for (std::uint32_t i = 1; i <= n_codes; ++i) {
            out.code_by_gid[i] = raw[pos++];
        }
    } else {
        if (pos >= raw.size()) {
            return ErrorCode::ParseError;
        }
        const std::uint32_t n_ranges = raw[pos++];
        std::uint32_t gid = 1;
        for (std::uint32_t r = 0; r < n_ranges; ++r) {
            if (!pd::in_bounds(pos, 2, raw.size())) {
                return ErrorCode::ParseError;
            }
            const std::uint32_t first = raw[pos++];
            const std::uint32_t n_left = raw[pos++];
            for (std::uint32_t k = 0; k <= n_left; ++k) {
                if (gid >= old_n || first + k > 255u) {
                    return ErrorCode::ParseError;
                }
                out.code_by_gid[gid++] = static_cast<int>(first + k);
            }
        }
    }
    if (supp) {
        if (pos >= raw.size()) {
            return ErrorCode::ParseError;
        }
        const std::uint32_t n_sups = raw[pos++];
        if (!pd::in_bounds(pos, 3ULL * n_sups, raw.size())) {
            return ErrorCode::ParseError;
        }
        for (std::uint32_t i = 0; i < n_sups; ++i) {
            const int code = raw[pos];
            const int s = pd::rd16(raw.data() + pos + 1);
            pos += 3;
            out.supps.emplace_back(code, s);
        }
    }
    out.enc_custom = true;
    return ErrorCode::Ok;
}

Result<CffFontData> parse_cff_table(const std::vector<std::uint8_t>& raw, std::uint16_t old_n) {
    if (raw.size() < 4) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    if (raw[0] == 2) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    if (raw[0] != 1) return Unexpected<ErrorCode>(ErrorCode::ParseError);
    const std::size_t hdr_size = raw[2];
    if (hdr_size < 4 || hdr_size > raw.size()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    auto names = pd::parse_index(raw.data(), raw.size(), hdr_size);
    if (!names) return Unexpected<ErrorCode>(names.error());
    auto tops = pd::parse_index(raw.data(), raw.size(), names->next);
    if (!tops) return Unexpected<ErrorCode>(tops.error());
    auto strings = pd::parse_index(raw.data(), raw.size(), tops->next);
    if (!strings) return Unexpected<ErrorCode>(strings.error());
    auto globals = pd::parse_index(raw.data(), raw.size(), strings->next);
    if (!globals) return Unexpected<ErrorCode>(globals.error());
    if (tops->items.empty()) return Unexpected<ErrorCode>(ErrorCode::ParseError);

    CffFontData out;
    out.raw = raw;
    out.hdr_size = hdr_size;
    out.name_raw.assign(raw.begin() + static_cast<std::ptrdiff_t>(hdr_size),
                        raw.begin() + static_cast<std::ptrdiff_t>(names->next));
    out.string_raw.assign(raw.begin() + static_cast<std::ptrdiff_t>(tops->next),
                          raw.begin() + static_cast<std::ptrdiff_t>(strings->next));
    out.global_raw.assign(raw.begin() + static_cast<std::ptrdiff_t>(strings->next),
                          raw.begin() + static_cast<std::ptrdiff_t>(globals->next));

    const pd::IndexItem top_item = tops->items[0];
    auto top_res = pd::parse_dict(raw.data() + top_item.offset, top_item.length);
    if (!top_res) return Unexpected<ErrorCode>(top_res.error());
    out.top = *top_res;

    double cs_type = 2.0;
    if (pd::dict_value(out.top, 1206, 0, cs_type) && std::floor(cs_type) != cs_type) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    if (cs_type != 2.0) return Unexpected<ErrorCode>(ErrorCode::Unsupported);

    double cs_off_d = 0.0;
    if (!dict_int(out.top, 17, cs_off_d)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    auto cs = pd::parse_index(raw.data(), raw.size(), static_cast<std::size_t>(cs_off_d));
    if (!cs) return Unexpected<ErrorCode>(cs.error());
    if (cs->items.size() != old_n) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    out.charstrings = cs->items;

    // charset：默认（缺省或 0）ISOAdobe；1/2 预定义 Expert 返回 Unsupported。
    double charset_d = 0.0;
    if (pd::dict_value(out.top, 15, 0, charset_d)) {
        if (!std::isfinite(charset_d) || charset_d < 0.0 || std::floor(charset_d) != charset_d) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
    }
    if (charset_d == 0.0) {
        if (old_n > 229) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        out.sid.resize(old_n);
        for (std::uint32_t g = 0; g < old_n; ++g) out.sid[g] = static_cast<std::uint16_t>(g);
    } else if (charset_d == 1.0 || charset_d == 2.0) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    } else {
        const Status cres =
            parse_custom_charset(raw, static_cast<std::size_t>(charset_d), old_n, out.sid);
        if (cres != ErrorCode::Ok) return Unexpected<ErrorCode>(cres);
    }

    out.cid = find_dict_entry(out.top, 1230) != out.top.size();
    if (out.cid) {
        double fda_d = 0.0, fds_d = 0.0;
        if (!dict_int(out.top, 1236, fda_d) || !dict_int(out.top, 1237, fds_d)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        auto fda = pd::parse_index(raw.data(), raw.size(), static_cast<std::size_t>(fda_d));
        if (!fda) return Unexpected<ErrorCode>(fda.error());
        if (fda->items.empty()) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        for (const auto& item : fda->items) {
            auto fd_res = pd::parse_dict(raw.data() + item.offset, item.length);
            if (!fd_res) return Unexpected<ErrorCode>(fd_res.error());
            out.fd_dicts.push_back(*fd_res);
            PrivateBlob pb;
            double psize = 0.0, poff = 0.0;
            if (pd::dict_value(out.fd_dicts.back(), 18, 0, psize) &&
                pd::dict_value(out.fd_dicts.back(), 18, 1, poff)) {
                if (!std::isfinite(psize) || !std::isfinite(poff) || psize < 0 || poff < 0 ||
                    std::floor(psize) != psize || std::floor(poff) != poff) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                auto pb_res = build_private_blob(raw, static_cast<std::size_t>(poff),
                                                 static_cast<std::size_t>(psize));
                if (!pb_res) return Unexpected<ErrorCode>(pb_res.error());
                pb = *pb_res;
            }
            out.privates.push_back(std::move(pb));
        }
        if (!pd::parse_fd_select(raw.data(), raw.size(), static_cast<std::size_t>(fds_d), old_n,
                                 out.fdselect)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        for (std::uint8_t fd : out.fdselect) {
            if (fd >= out.fd_dicts.size()) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
        }
    } else {
        PrivateBlob pb;
        double psize = 0.0, poff = 0.0;
        if (pd::dict_value(out.top, 18, 0, psize) && pd::dict_value(out.top, 18, 1, poff)) {
            if (!std::isfinite(psize) || !std::isfinite(poff) || psize < 0 || poff < 0 ||
                std::floor(psize) != psize || std::floor(poff) != poff) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            auto pb_res = build_private_blob(raw, static_cast<std::size_t>(poff),
                                             static_cast<std::size_t>(psize));
            if (!pb_res) return Unexpected<ErrorCode>(pb_res.error());
            pb = *pb_res;
        }
        out.privates.push_back(std::move(pb));
        double enc_d = 0.0;
        if (pd::dict_value(out.top, 16, 0, enc_d)) {
            if (!std::isfinite(enc_d) || enc_d < 0.0 || std::floor(enc_d) != enc_d) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            if (enc_d >= 2.0) {
                const Status eres =
                    parse_custom_encoding(raw, static_cast<std::size_t>(enc_d), old_n, out);
                if (eres != ErrorCode::Ok) return Unexpected<ErrorCode>(eres);
            }
        }
    }
    return out;
}

/// 重建非 CID 自定义 Encoding：保持 code->字形（SID）映射语义。
Result<std::vector<std::uint8_t>> build_custom_encoding(
    const CffFontData& cff, const std::vector<std::uint16_t>& new_to_old,
    const std::vector<std::int32_t>& old_to_new) {
    const std::size_t new_n = new_to_old.size();
    std::vector<int> gid_code(new_n, -1);
    for (std::size_t ng = 1; ng < new_n; ++ng) {
        const std::uint16_t old = new_to_old[ng];
        if (old < cff.code_by_gid.size()) {
            gid_code[ng] = cff.code_by_gid[old];
        }
    }
    std::size_t prefix = 0;
    while (prefix + 1 < new_n && gid_code[prefix + 1] >= 0) {
        ++prefix;
    }
    std::vector<std::pair<int, int>> supps;
    auto add_supp = [&](int code, int sid) {
        for (auto& s : supps) {
            if (s.first == code) {
                s.second = sid;
                return;
            }
        }
        supps.emplace_back(code, sid);
    };
    // 前缀之后仍有基础编码的字形改由 supplemental 表映射到其 SID。
    for (std::size_t ng = prefix + 1; ng < new_n; ++ng) {
        if (gid_code[ng] >= 0) {
            add_supp(gid_code[ng], cff.sid[new_to_old[ng]]);
        }
    }
    // 原 supplemental：SID 对应字形仍在子集内则保留。
    for (const auto& [code, sid] : cff.supps) {
        bool kept = false;
        for (std::uint32_t old = 1; old < cff.sid.size(); ++old) {
            if (cff.sid[old] == static_cast<std::uint16_t>(sid) &&
                old < old_to_new.size() && old_to_new[old] >= 0) {
                kept = true;
                break;
            }
        }
        if (kept) {
            add_supp(code, sid);
        }
    }
    std::vector<std::uint8_t> base;
    if (prefix == 0) {
        base.push_back(0x00);
        base.push_back(0x00);
    } else {
        struct Rg {
            std::uint8_t first;
            std::uint8_t n_left;
        };
        std::vector<Rg> ranges;
        std::size_t ng = 1;
        while (ng <= prefix) {
            const int first = gid_code[ng];
            if (first < 0 || first > 255) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            int n_left = 0;
            while (ng + 1 <= prefix && n_left < 255 && gid_code[ng + 1] == gid_code[ng] + 1 &&
                   gid_code[ng + 1] <= 255) {
                ++ng;
                ++n_left;
            }
            ranges.push_back(Rg{static_cast<std::uint8_t>(first),
                                static_cast<std::uint8_t>(n_left)});
            ++ng;
        }
        if (ranges.size() > 255) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        base.push_back(0x01);
        base.push_back(static_cast<std::uint8_t>(ranges.size()));
        for (const auto& r : ranges) {
            base.push_back(r.first);
            base.push_back(r.n_left);
        }
    }
    if (supps.size() > 255) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    base[0] = static_cast<std::uint8_t>(base[0] | (supps.empty() ? 0 : 0x80));
    if (!supps.empty()) {
        base.push_back(static_cast<std::uint8_t>(supps.size()));
        for (const auto& s : supps) {
            base.push_back(static_cast<std::uint8_t>(s.first));
            put_u16(base, static_cast<std::uint16_t>(s.second));
        }
    }
    return base;
}

Result<std::vector<std::uint8_t>> build_subset_cff(const CffFontData& cff,
                                                   const std::vector<std::uint16_t>& new_to_old,
                                                   const std::vector<std::int32_t>& old_to_new) {
    const std::size_t new_n = new_to_old.size();
    if (new_n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::vector<std::uint8_t>> cs_items;
    cs_items.reserve(new_n);
    for (std::uint16_t old : new_to_old) {
        const pd::IndexItem& it = cff.charstrings[old];
        cs_items.emplace_back(cff.raw.begin() + static_cast<std::ptrdiff_t>(it.offset),
                              cff.raw.begin() + static_cast<std::ptrdiff_t>(it.offset + it.length));
    }
    const std::vector<std::uint8_t> charstrings_block = build_index(cs_items);

    std::vector<std::uint8_t> charset_block;
    charset_block.push_back(0);  // format 0
    for (std::size_t ng = 1; ng < new_n; ++ng) {
        put_u16(charset_block, cff.sid[new_to_old[ng]]);
    }

    std::vector<std::uint8_t> encoding_block;
    if (!cff.cid && cff.enc_custom) {
        auto enc_res = build_custom_encoding(cff, new_to_old, old_to_new);
        if (!enc_res) return Unexpected<ErrorCode>(enc_res.error());
        encoding_block = *enc_res;
    }

    std::vector<std::uint8_t> fdselect_block;
    if (cff.cid) {
        fdselect_block.push_back(0);  // format 0
        for (std::uint16_t old : new_to_old) {
            fdselect_block.push_back(cff.fdselect[old]);
        }
    }

    auto set_single = [](std::vector<pd::DictEntry>& dict, int op,
                         std::vector<double> args) {
        const std::size_t first = find_dict_entry(dict, op);
        if (first == dict.size()) {
            dict.push_back(pd::DictEntry{op, std::move(args)});
            return;
        }
        dict[first].args = std::move(args);
        for (std::size_t i = dict.size(); i-- > first + 1;) {
            if (dict[i].op == op) dict.erase(dict.begin() + static_cast<std::ptrdiff_t>(i));
        }
    };
    auto erase_all = [](std::vector<pd::DictEntry>& dict, int op) {
        dict.erase(std::remove_if(dict.begin(), dict.end(),
                                  [op](const pd::DictEntry& e) { return e.op == op; }),
                   dict.end());
    };

    const std::size_t hdr_size = cff.hdr_size;
    std::size_t top_len = 64;
    std::size_t fdarray_len = cff.cid ? 8 + 8 * cff.fd_dicts.size() : 0;
    std::size_t charset_off = 0, encoding_off = 0, charstrings_off = 0, fdselect_off = 0,
                fdarray_off = 0;
    std::size_t final_size = 0;
    std::vector<std::size_t> priv_offsets;
    std::vector<std::uint8_t> top_index;
    std::vector<std::uint8_t> fdarray_block;
    bool converged = false;
    for (int iter = 0; iter < 64; ++iter) {
        std::size_t pos = hdr_size + cff.name_raw.size() + top_len;
        pos += cff.string_raw.size();
        pos += cff.global_raw.size();
        charset_off = pos;
        pos += charset_block.size();
        encoding_off = 0;
        if (!encoding_block.empty()) {
            encoding_off = pos;
            pos += encoding_block.size();
        }
        charstrings_off = pos;
        pos += charstrings_block.size();
        fdselect_off = 0;
        fdarray_off = 0;
        if (cff.cid) {
            fdselect_off = pos;
            pos += fdselect_block.size();
            fdarray_off = pos;
            pos += fdarray_len;
        }
        priv_offsets.assign(cff.privates.size(), 0);
        for (std::size_t i = 0; i < cff.privates.size(); ++i) {
            if (cff.privates[i].present) {
                priv_offsets[i] = pos;
                pos += cff.privates[i].bytes.size();
            }
        }
        const std::size_t total_size = pos;

        if (cff.cid) {
            std::vector<std::vector<std::uint8_t>> fd_items;
            fd_items.reserve(cff.fd_dicts.size());
            for (std::size_t i = 0; i < cff.fd_dicts.size(); ++i) {
                std::vector<pd::DictEntry> fd = cff.fd_dicts[i];
                if (i < cff.privates.size() && cff.privates[i].present) {
                    set_single(fd, 18,
                               {static_cast<double>(cff.privates[i].dict_size),
                                static_cast<double>(priv_offsets[i])});
                }
                std::vector<std::uint8_t> bytes;
                if (!encode_dict(fd, bytes)) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                fd_items.push_back(std::move(bytes));
            }
            fdarray_block = build_index(fd_items);
        }

        std::vector<pd::DictEntry> top = cff.top;
        set_single(top, 17, {static_cast<double>(charstrings_off)});
        set_single(top, 15, {static_cast<double>(charset_off)});
        if (cff.cid) {
            erase_all(top, 16);
            erase_all(top, 18);
            set_single(top, 1236, {static_cast<double>(fdarray_off)});
            set_single(top, 1237, {static_cast<double>(fdselect_off)});
        } else {
            if (cff.enc_custom) {
                set_single(top, 16, {static_cast<double>(encoding_off)});
            }
            if (!cff.privates.empty() && cff.privates[0].present) {
                set_single(top, 18,
                           {static_cast<double>(cff.privates[0].dict_size),
                            static_cast<double>(priv_offsets[0])});
            } else {
                erase_all(top, 18);
            }
        }
        std::vector<std::uint8_t> top_bytes;
        if (!encode_dict(top, top_bytes)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        top_index = build_index({top_bytes});

        const bool top_ok = top_index.size() == top_len;
        const bool fd_ok = !cff.cid || fdarray_block.size() == fdarray_len;
        if (top_ok && fd_ok) {
            final_size = total_size;
            converged = true;
            break;
        }
        top_len = top_index.size();
        if (cff.cid) {
            fdarray_len = fdarray_block.size();
        }
    }
    if (!converged) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::uint8_t> out;
    out.reserve(final_size);
    out.insert(out.end(), cff.raw.begin(),
               cff.raw.begin() + static_cast<std::ptrdiff_t>(hdr_size));
    out.insert(out.end(), cff.name_raw.begin(), cff.name_raw.end());
    out.insert(out.end(), top_index.begin(), top_index.end());
    out.insert(out.end(), cff.string_raw.begin(), cff.string_raw.end());
    out.insert(out.end(), cff.global_raw.begin(), cff.global_raw.end());
    out.insert(out.end(), charset_block.begin(), charset_block.end());
    out.insert(out.end(), encoding_block.begin(), encoding_block.end());
    out.insert(out.end(), charstrings_block.begin(), charstrings_block.end());
    if (cff.cid) {
        out.insert(out.end(), fdselect_block.begin(), fdselect_block.end());
        out.insert(out.end(), fdarray_block.begin(), fdarray_block.end());
    }
    for (const auto& pb : cff.privates) {
        if (pb.present) {
            out.insert(out.end(), pb.bytes.begin(), pb.bytes.end());
        }
    }
    if (out.size() != final_size) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    (void)charset_off;
    (void)encoding_off;
    (void)charstrings_off;
    (void)fdselect_off;
    (void)fdarray_off;
    (void)priv_offsets;
    return out;
}

/// CFF StandardEncoding code -> 标准字符串 SID；无映射返回 -1。
int standard_encoding_sid(int code) {
    if (code >= 32 && code <= 126) {
        return code - 31;
    }
    static const int kHigh[54] = {161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172,
                                  173, 174, 175, 177, 178, 179, 180, 182, 183, 184, 185, 186,
                                  187, 188, 189, 191, 193, 194, 195, 196, 197, 198, 199, 200,
                                  202, 203, 205, 206, 207, 208, 225, 227, 232, 233, 234, 235,
                                  241, 245, 248, 249, 250, 251};
    for (int i = 0; i < 54; ++i) {
        if (kHigh[i] == code) {
            return 96 + i;
        }
    }
    return -1;
}

/// 扫描 charstring 中 endchar 携带的 seac 操作数 (bchar, achar)；仅做轻量操作数跟踪。
std::vector<std::pair<int, int>> charstring_seac_codes(const std::uint8_t* d, std::size_t len) {
    std::vector<std::pair<int, int>> out;
    std::vector<double> stack;
    std::size_t pos = 0;
    int stems = 0;
    auto clear_stack = [&]() { stack.clear(); };
    while (pos < len) {
        const std::uint8_t b = d[pos];
        if (b >= 28) {
            double v = 0.0;
            if (!pd::read_number(d, len, pos, v)) {
                break;
            }
            if (stack.size() < 64) {
                stack.push_back(v);
            } else {
                stack.clear();
            }
            continue;
        }
        const std::uint8_t op = b;
        pos += 1;
        if (op == 12) {
            if (pos >= len) break;
            pos += 1;
            clear_stack();
            continue;
        }
        if (op == 14) {  // endchar
            if (stack.size() == 4 || stack.size() == 5) {
                const std::size_t n = stack.size();
                const double bchar = stack[n - 2];
                const double achar = stack[n - 1];
                if (std::isfinite(bchar) && std::isfinite(achar) &&
                    std::floor(bchar) == bchar && std::floor(achar) == achar) {
                    out.emplace_back(static_cast<int>(bchar), static_cast<int>(achar));
                }
            }
            clear_stack();
            continue;
        }
        if (op == 1 || op == 3 || op == 18 || op == 23) {
            stems += static_cast<int>(stack.size() / 2);
            clear_stack();
            continue;
        }
        if (op == 19 || op == 20) {  // hintmask / cntrmask
            stems += static_cast<int>(stack.size() / 2);
            clear_stack();
            const std::size_t mask_bytes = static_cast<std::size_t>((stems + 7) / 8);
            if (pos + mask_bytes > len) break;
            pos += mask_bytes;
            continue;
        }
        if (op == 0 || op == 2 || op == 4 || op == 5 || op == 6 || op == 7 || op == 8 ||
            op == 9 || op == 10 || op == 11 || op == 13 || op == 15 || op == 16 || op == 17 ||
            op == 21 || op == 22 || op == 24 || op == 25 || op == 26 || op == 27 || op == 30 ||
            op == 31) {
            clear_stack();
            continue;
        }
        break;
    }
    return out;
}

// ---------------------------------------------------------------------------
// 7. subset_font 主流程
// ---------------------------------------------------------------------------

constexpr std::uint32_t kTagHead = font_tag("head");
constexpr std::uint32_t kTagHhea = font_tag("hhea");
constexpr std::uint32_t kTagMaxp = font_tag("maxp");
constexpr std::uint32_t kTagHmtx = font_tag("hmtx");
constexpr std::uint32_t kTagLoca = font_tag("loca");
constexpr std::uint32_t kTagGlyf = font_tag("glyf");
constexpr std::uint32_t kTagCmap = font_tag("cmap");
constexpr std::uint32_t kTagPost = font_tag("post");
constexpr std::uint32_t kTagCff = font_tag("CFF ");
constexpr std::uint32_t kTagCff2 = font_tag("CFF2");
constexpr std::uint32_t kTagColr = font_tag("COLR");
constexpr std::uint32_t kTagCpal = font_tag("CPAL");
constexpr std::uint32_t kTagSvg = font_tag("SVG ");
constexpr std::uint32_t kTagOtto = font_tag("OTTO");
constexpr std::uint32_t kTagTrue = font_tag("true");

bool in_list(std::uint32_t tag, std::initializer_list<std::uint32_t> list) {
    for (std::uint32_t t : list) {
        if (t == tag) return true;
    }
    return false;
}

Result<std::vector<std::uint8_t>> subset_font_impl(const std::uint8_t* data, std::size_t size,
                                                    const SubsetRequest& request,
                                                    SubsetReport* report) {
    if (data == nullptr && size != 0) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    auto reader_res = pd::SfntReader::open(data, size, request.face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const pd::SfntReader& reader = *reader_res;

    // 目录重复 tag 属于损坏字体。
    {
        std::unordered_set<std::uint32_t> seen;
        for (std::uint32_t t : reader.tags()) {
            if (!seen.insert(t).second) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
        }
    }
    const std::uint16_t old_n = reader.glyph_count();
    if (old_n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint32_t in_flavor = reader.flavor();
    bool is_cff = false;
    if (in_flavor == kTagOtto) {
        is_cff = true;
    } else if (in_flavor == 0x00010000u || in_flavor == kTagTrue) {
        is_cff = false;
    } else {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    if (reader.has(kTagCff2)) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    if (is_cff) {
        if (!reader.has(kTagCff)) return Unexpected<ErrorCode>(ErrorCode::ParseError);
        if (reader.has(kTagGlyf) || reader.has(kTagLoca)) {
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
    } else {
        if (!reader.has(kTagGlyf) || !reader.has(kTagLoca)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        if (reader.has(kTagCff)) return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }

    // 表策略分类（dropped_tables 按原目录顺序记录）。
    std::vector<std::uint32_t> dropped;
    for (std::uint32_t tag : reader.tags()) {
        if (in_list(tag, {font_tag("EBDT"), font_tag("EBLC"), font_tag("CBDT"), font_tag("CBLC"),
                          font_tag("sbix"), font_tag("hdmx"), font_tag("LTSH"),
                          font_tag("VDMX"), font_tag("DSIG")})) {
            dropped.push_back(tag);
            continue;
        }
        if (in_list(tag, {font_tag("GSUB"), font_tag("GPOS"), font_tag("GDEF"),
                          font_tag("JSTF"), font_tag("MATH"), font_tag("kern")})) {
            if (request.drop_layout_tables) {
                dropped.push_back(tag);
                continue;
            }
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        if (in_list(tag, {font_tag("fvar"), font_tag("gvar"), font_tag("avar"),
                          font_tag("HVAR"), font_tag("VVAR"), font_tag("MVAR"),
                          font_tag("cvar")})) {
            if (request.drop_variation_tables) {
                dropped.push_back(tag);
                continue;
            }
            return Unexpected<ErrorCode>(ErrorCode::Unsupported);
        }
        if (tag == kTagColr || tag == kTagCpal || tag == kTagSvg) {
            if (!request.keep_color_tables) {
                dropped.push_back(tag);
            }
            continue;
        }
        if (in_list(tag, {kTagHead, kTagHhea, kTagMaxp, kTagHmtx, kTagLoca, kTagGlyf, kTagCmap,
                          kTagPost, kTagCff, font_tag("name"), font_tag("OS/2"),
                          font_tag("cvt "), font_tag("fpgm"), font_tag("prep"),
                          font_tag("gasp"), font_tag("PCLT"), font_tag("ltag"),
                          font_tag("STAT")})) {
            continue;
        }
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }

    // 初始选择集：.notdef + 码点 + 原字形号。
    std::vector<std::uint8_t> selected(old_n, 0);
    selected[0] = 1;
    for (char32_t cp : request.codepoints) {
        const std::uint16_t g = reader.glyph_index(cp);
        if (g != 0 && g < old_n) {
            selected[g] = 1;
        }
    }
    for (std::uint16_t g : request.glyphs) {
        if (g >= old_n) {
            return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        }
        selected[g] = 1;
    }

    std::vector<std::uint8_t> head, hhea, maxp, hmtx;
    if (!table_bytes(reader, kTagHead, head) || head.size() < 54 ||
        !table_bytes(reader, kTagHhea, hhea) || hhea.size() < 36 ||
        !table_bytes(reader, kTagMaxp, maxp) || maxp.size() < 6 ||
        !table_bytes(reader, kTagHmtx, hmtx)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }

    // 读取轮廓与彩色依赖数据。
    GlyfSpan glyf_span;
    std::vector<std::uint8_t> glyf_bytes;
    std::vector<std::uint8_t> loca_bytes;
    CffFontData cff_data;
    bool has_colr = false;
    bool has_svg = false;
    ColrV0 colr;
    std::vector<SvgRange> svg_ranges;
    std::unordered_map<std::uint32_t, std::size_t> colr_base_by_gid;
    if (!is_cff) {
        if (!table_bytes(reader, kTagLoca, loca_bytes) ||
            !table_bytes(reader, kTagGlyf, glyf_bytes)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::int16_t loc_fmt = static_cast<std::int16_t>(pd::rd16(head.data() + 50));
        auto span_res = parse_loca(loca_bytes.data(), loca_bytes.size(), glyf_bytes.size(),
                                   loc_fmt, old_n);
        if (!span_res) return Unexpected<ErrorCode>(span_res.error());
        glyf_span = std::move(*span_res);
    } else {
        std::vector<std::uint8_t> cff_raw;
        if (!table_bytes(reader, kTagCff, cff_raw)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        auto cff_res = parse_cff_table(cff_raw, old_n);
        if (!cff_res) return Unexpected<ErrorCode>(cff_res.error());
        cff_data = std::move(*cff_res);
    }
    if (request.keep_color_tables) {
        if (reader.has(kTagColr)) {
            std::vector<std::uint8_t> t;
            if (!table_bytes(reader, kTagColr, t)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            auto colr_res = parse_colr_v0(t, old_n);
            if (!colr_res) return Unexpected<ErrorCode>(colr_res.error());
            colr = std::move(*colr_res);
            has_colr = true;
            for (std::size_t i = 0; i < colr.bases.size(); ++i) {
                colr_base_by_gid.emplace(colr.bases[i].gid, i);
            }
        }
        if (reader.has(kTagSvg)) {
            std::vector<std::uint8_t> t;
            if (!table_bytes(reader, kTagSvg, t)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            auto svg_res = parse_svg_table(t, old_n);
            if (!svg_res) return Unexpected<ErrorCode>(svg_res.error());
            svg_ranges = std::move(*svg_res);
            has_svg = true;
        }
    }

    // 字形闭包：TTF 复合字形 / CFF seac / COLR v0 层引用。
    std::vector<std::uint16_t> q_outline;
    std::vector<std::uint16_t> q_colr;
    for (std::uint32_t g = 0; g < old_n; ++g) {
        if (selected[g]) {
            q_outline.push_back(static_cast<std::uint16_t>(g));
            if (has_colr) q_colr.push_back(static_cast<std::uint16_t>(g));
        }
    }
    std::size_t io = 0;
    std::size_t ic = 0;
    auto select_new = [&](std::uint32_t g) {
        if (g >= old_n || selected[g]) return;
        selected[g] = 1;
        q_outline.push_back(static_cast<std::uint16_t>(g));
        if (has_colr) q_colr.push_back(static_cast<std::uint16_t>(g));
    };
    while (io < q_outline.size() || ic < q_colr.size()) {
        while (io < q_outline.size()) {
            const std::uint16_t g = q_outline[io++];
            if (!is_cff) {
                const std::uint32_t a = glyf_span.offsets[g];
                const std::uint32_t b = glyf_span.offsets[g + 1];
                if (b > a) {
                    auto refs_res = parse_composite_refs(glyf_bytes.data() + a, b - a, old_n);
                    if (!refs_res) return Unexpected<ErrorCode>(refs_res.error());
                    for (const auto& r : *refs_res) {
                        select_new(r.gid);
                    }
                }
            } else {
                const pd::IndexItem& it = cff_data.charstrings[g];
                if (it.length != 0) {
                    const auto codes =
                        charstring_seac_codes(cff_data.raw.data() + it.offset, it.length);
                    for (const auto& [bcode, acode] : codes) {
                        for (int code : {bcode, acode}) {
                            const int sid = standard_encoding_sid(code);
                            if (sid < 0 || sid > 0xFFFF) continue;
                            for (std::uint32_t old = 1; old < old_n; ++old) {
                                if (cff_data.sid[old] == static_cast<std::uint16_t>(sid)) {
                                    select_new(old);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
        while (ic < q_colr.size()) {
            const std::uint16_t g = q_colr[ic++];
            const auto bit = colr_base_by_gid.find(g);
            if (bit == colr_base_by_gid.end()) continue;
            const ColrV0::Base& b = colr.bases[bit->second];
            for (std::uint32_t k = 0; k < b.num; ++k) {
                select_new(colr.layers[b.first + k].gid);
            }
        }
    }

    // 旧 -> 新字形号映射（新号严格保持旧号升序）。
    std::vector<std::int32_t> old_to_new(old_n, -1);
    std::vector<std::uint16_t> new_to_old;
    new_to_old.reserve(old_n);
    for (std::uint32_t old = 0; old < old_n; ++old) {
        if (selected[old]) {
            old_to_new[old] = static_cast<std::int32_t>(new_to_old.size());
            new_to_old.push_back(static_cast<std::uint16_t>(old));
        }
    }
    const std::uint16_t new_n = static_cast<std::uint16_t>(new_to_old.size());
    if (new_n == 0) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }

    // -----------------------------------------------------------------------
    // 表重建
    // -----------------------------------------------------------------------
    std::vector<std::uint8_t> new_head = head;
    std::vector<std::uint8_t> new_hhea = hhea;
    std::vector<std::uint8_t> new_maxp = maxp;

    // hmtx / hhea 度量。
    const std::uint16_t old_num_hmetrics = pd::rd16(hhea.data() + 34);
    if (old_num_hmetrics == 0 || old_num_hmetrics > old_n) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::size_t hmtx_need =
        4u * static_cast<std::size_t>(old_num_hmetrics) +
        2u * static_cast<std::size_t>(old_n - old_num_hmetrics);
    if (hmtx.size() < hmtx_need) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::uint16_t> new_adv(new_n, 0);
    std::vector<std::int16_t> new_lsb(new_n, 0);
    for (std::size_t ng = 0; ng < new_n; ++ng) {
        const std::uint16_t old = new_to_old[ng];
        if (old < old_num_hmetrics) {
            new_adv[ng] = pd::rd16(hmtx.data() + 4u * old);
            new_lsb[ng] = static_cast<std::int16_t>(pd::rd16(hmtx.data() + 4u * old + 2));
        } else {
            new_adv[ng] =
                pd::rd16(hmtx.data() + 4u * static_cast<std::size_t>(old_num_hmetrics - 1u));
            new_lsb[ng] = static_cast<std::int16_t>(pd::rd16(
                hmtx.data() + 4u * static_cast<std::size_t>(old_num_hmetrics) +
                2u * static_cast<std::size_t>(old - old_num_hmetrics)));
        }
    }
    std::uint16_t advance_max = 0;
    std::int16_t min_lsb = 0x7FFF;
    for (std::size_t ng = 0; ng < new_n; ++ng) {
        advance_max = std::max(advance_max, new_adv[ng]);
        min_lsb = std::min(min_lsb, new_lsb[ng]);
    }
    // 末尾相同 advance 的字形折叠为 lsb-only。
    std::uint16_t new_num_hmetrics = new_n;
    while (new_num_hmetrics > 1 && new_adv[new_num_hmetrics - 1] == new_adv[new_num_hmetrics - 2]) {
        --new_num_hmetrics;
    }
    std::vector<std::uint8_t> new_hmtx;
    new_hmtx.reserve(4u * static_cast<std::size_t>(new_num_hmetrics) +
                     2u * static_cast<std::size_t>(new_n - new_num_hmetrics));
    for (std::uint16_t ng = 0; ng < new_num_hmetrics; ++ng) {
        put_u16(new_hmtx, new_adv[ng]);
        put_u16(new_hmtx, static_cast<std::uint16_t>(new_lsb[ng]));
    }
    for (std::uint16_t ng = new_num_hmetrics; ng < new_n; ++ng) {
        put_u16(new_hmtx, static_cast<std::uint16_t>(new_lsb[ng]));
    }
    write_u16_at(new_hhea, 10, advance_max);
    write_u16_at(new_hhea, 12, static_cast<std::uint16_t>(min_lsb));
    write_u16_at(new_hhea, 34, new_num_hmetrics);
    write_u16_at(new_maxp, 4, new_n);

    // glyf/loca（TTF）或 CFF。
    std::vector<std::uint8_t> new_glyf;
    std::vector<std::uint8_t> new_loca;
    std::vector<std::uint8_t> new_cff;
    std::int16_t min_rsb = static_cast<std::int16_t>(pd::rd16(hhea.data() + 14));
    std::int16_t max_extent = static_cast<std::int16_t>(pd::rd16(hhea.data() + 16));
    bool have_x_extent = false;
    if (!is_cff) {
        std::int32_t box_min[2] = {0x7FFFFFFF, 0x7FFFFFFF};
        std::int32_t box_max[2] = {-0x7FFFFFFF, -0x7FFFFFFF};
        for (std::size_t ng = 0; ng < new_n; ++ng) {
            const std::uint16_t old = new_to_old[ng];
            const std::uint32_t a = glyf_span.offsets[old];
            const std::uint32_t b = glyf_span.offsets[old + 1];
            const std::size_t base = new_glyf.size();
            const std::size_t glen = b - a;
            new_glyf.insert(new_glyf.end(), glyf_bytes.begin() + static_cast<std::ptrdiff_t>(a),
                            glyf_bytes.begin() + static_cast<std::ptrdiff_t>(b));
            if (glen >= 10) {
                const std::int16_t x_min = static_cast<std::int16_t>(pd::rd16(new_glyf.data() + base + 2));
                const std::int16_t y_min = static_cast<std::int16_t>(pd::rd16(new_glyf.data() + base + 4));
                const std::int16_t x_max = static_cast<std::int16_t>(pd::rd16(new_glyf.data() + base + 6));
                const std::int16_t y_max = static_cast<std::int16_t>(pd::rd16(new_glyf.data() + base + 8));
                box_min[0] = std::min<std::int32_t>(box_min[0], x_min);
                box_min[1] = std::min<std::int32_t>(box_min[1], y_min);
                box_max[0] = std::max<std::int32_t>(box_max[0], x_max);
                box_max[1] = std::max<std::int32_t>(box_max[1], y_max);
                const std::int32_t width = static_cast<std::int32_t>(x_max) - x_min;
                const std::int32_t lsb = new_lsb[ng];
                const std::int32_t rsb = static_cast<std::int32_t>(new_adv[ng]) - lsb - width;
                min_rsb = std::min<std::int16_t>(min_rsb, static_cast<std::int16_t>(rsb));
                max_extent = std::max<std::int16_t>(
                    max_extent, static_cast<std::int16_t>(lsb + width));
                have_x_extent = true;
            }
            auto refs_res = parse_composite_refs(new_glyf.data() + base, glen, old_n);
            if (!refs_res) return Unexpected<ErrorCode>(refs_res.error());
            for (const auto& r : *refs_res) {
                const std::int32_t ng2 = old_to_new[r.gid];
                if (ng2 < 0) return Unexpected<ErrorCode>(ErrorCode::ParseError);
                write_u16_at(new_glyf, base + r.pos, static_cast<std::uint16_t>(ng2));
            }
            while (new_glyf.size() % 4 != 0) {
                new_glyf.push_back(0);
            }
        }
        // loca 统一使用 long 格式（indexToLocFormat = 1）。
        new_loca.reserve(4u * (static_cast<std::size_t>(new_n) + 1u));
        std::uint32_t off = 0;
        for (std::size_t ng = 0; ng < new_n; ++ng) {
            put_u32(new_loca, off);
            const std::uint16_t old = new_to_old[ng];
            off += static_cast<std::uint32_t>(glyf_span.offsets[old + 1] - glyf_span.offsets[old]);
            off = (off + 3u) & ~3u;
        }
        put_u32(new_loca, off);
        write_u16_at(new_head, 50, 1);
        if (box_min[0] <= box_max[0]) {
            write_u16_at(new_head, 36, static_cast<std::uint16_t>(box_min[0]));
            write_u16_at(new_head, 38, static_cast<std::uint16_t>(box_min[1]));
            write_u16_at(new_head, 40, static_cast<std::uint16_t>(box_max[0]));
            write_u16_at(new_head, 42, static_cast<std::uint16_t>(box_max[1]));
        }
    } else {
        auto cff_res = build_subset_cff(cff_data, new_to_old, old_to_new);
        if (!cff_res) return Unexpected<ErrorCode>(cff_res.error());
        new_cff = std::move(*cff_res);
    }
    if (have_x_extent) {
        write_u16_at(new_hhea, 14, static_cast<std::uint16_t>(min_rsb));
        write_u16_at(new_hhea, 16, static_cast<std::uint16_t>(max_extent));
    }

    // cmap：保留码点到新字形号的映射。
    std::vector<std::pair<std::uint32_t, std::uint16_t>> mappings;
    mappings.reserve(reader.cmap_map().size());
    for (const auto& [cp, old_gid] : reader.cmap_map()) {
        if (old_gid >= old_n) continue;
        const std::int32_t ng = old_to_new[old_gid];
        if (ng < 0) continue;
        mappings.emplace_back(cp, static_cast<std::uint16_t>(ng));
    }
    std::sort(mappings.begin(), mappings.end(),
              [](const auto& x, const auto& y) { return x.first < y.first; });
    std::vector<std::uint8_t> new_cmap = build_cmap_table(mappings);

    // post：存在时重映射字形名。
    std::vector<std::uint8_t> new_post;
    if (reader.has(kTagPost)) {
        std::vector<std::uint8_t> post_raw;
        if (!table_bytes(reader, kTagPost, post_raw)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        auto post_res = rebuild_post(post_raw, new_to_old, old_n);
        if (!post_res) return Unexpected<ErrorCode>(post_res.error());
        new_post = std::move(*post_res);
    }

    // 彩色表。
    std::vector<std::uint8_t> new_colr;
    std::vector<std::uint8_t> new_svg;
    if (request.keep_color_tables) {
        if (has_colr) {
            new_colr = build_colr_v0(colr, new_to_old, old_to_new);
        }
        if (has_svg) {
            new_svg = build_svg_table(svg_ranges, new_to_old, old_to_new);
        }
    }

    // 组装输出表集合。
    std::vector<SfntTable> tables;
    tables.push_back(SfntTable{kTagHead, new_head});
    tables.push_back(SfntTable{kTagHhea, new_hhea});
    tables.push_back(SfntTable{kTagMaxp, new_maxp});
    tables.push_back(SfntTable{kTagHmtx, std::move(new_hmtx)});
    if (!is_cff) {
        tables.push_back(SfntTable{kTagLoca, std::move(new_loca)});
        tables.push_back(SfntTable{kTagGlyf, std::move(new_glyf)});
    } else {
        tables.push_back(SfntTable{kTagCff, std::move(new_cff)});
    }
    tables.push_back(SfntTable{kTagCmap, std::move(new_cmap)});
    if (!new_post.empty()) {
        tables.push_back(SfntTable{kTagPost, std::move(new_post)});
    }
    if (!new_colr.empty()) {
        tables.push_back(SfntTable{kTagColr, std::move(new_colr)});
    }
    if (!new_svg.empty()) {
        tables.push_back(SfntTable{kTagSvg, std::move(new_svg)});
    }
    // 透传表（name/OS/2/cvt/fpgm/prep/gasp/PCLT/ltag/STAT/CPAL 等）。
    std::unordered_set<std::uint32_t> dropped_set(dropped.begin(), dropped.end());
    for (std::uint32_t tag : reader.tags()) {
        if (dropped_set.count(tag) != 0) continue;
        if (in_list(tag, {kTagHead, kTagHhea, kTagMaxp, kTagHmtx, kTagLoca, kTagGlyf, kTagCmap,
                          kTagPost, kTagCff, kTagColr, kTagSvg, kTagCff2})) {
            continue;
        }
        std::vector<std::uint8_t> raw;
        if (!table_bytes(reader, tag, raw)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        tables.push_back(SfntTable{tag, std::move(raw)});
    }

    const std::uint32_t out_flavor = is_cff ? kTagOtto : 0x00010000u;
    auto out_res = write_sfnt(out_flavor, tables, SfntWriteOptions{});
    if (!out_res) {
        return Unexpected<ErrorCode>(out_res.error());
    }
    if (report != nullptr) {
        report->original_glyph_count = old_n;
        report->glyph_count = new_n;
        report->dropped_tables = dropped;
        report->cff_outline = is_cff;
    }
    return std::move(*out_res);
}
}  // namespace

Result<std::vector<std::uint8_t>> subset_font(const std::uint8_t* data, std::size_t size,
                                              const SubsetRequest& request,
                                              SubsetReport* report) noexcept {
    try {
        return subset_font_impl(data, size, request, report);
    } catch (...) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
}

Result<std::vector<std::uint8_t>> subset_font_by_codepoints(
    const std::uint8_t* data, std::size_t size, const std::vector<char32_t>& codepoints,
    std::uint32_t face_index, SubsetReport* report) noexcept {
    SubsetRequest request;
    request.face_index = face_index;
    request.codepoints = codepoints;
    return subset_font(data, size, request, report);
}
}  // namespace termchart::font::transform
