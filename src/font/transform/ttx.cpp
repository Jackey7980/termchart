// ttx.cpp —— L06 字体写侧：TTX 式 XML dump / compile 往返（P6）
//
// dump：sfnt/TTC face → TTX 风格 XML（结构化 head/hhea/maxp/hmtx/cmap/name/loca/
// glyf/post-v3 + 其余表 raw hex）；compile：XML → 独立 sfnt（write_sfnt 重算校验和）。
// XML 解析复用 L2 公共 io/xml；glyf/cmap/name 编码复用 sfnt_builders 唯一构件。
// 不承诺与 fontTools TTX 输出字节级兼容，只保证本层 dump→compile 等价、compile→dump 幂等。
#include "termchart/font/transform/ttx.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/transform/sfnt_builders.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/io/xml.hpp"

namespace termchart::font::transform {

namespace {

using detail::build_maxp_cff;
using detail::encode_cmap_format12;
using detail::encode_cmap_format4;
using detail::from_utf16be;
using detail::put16;
using detail::put32;
using detail::read_be16;
using detail::read_be32;
using detail::to_utf16be_strict;

namespace parse = termchart::font::parse;
namespace io_ns = termchart::io;

constexpr std::size_t kMaxTables = 4096;
constexpr std::size_t kMaxDepth = 64;
constexpr std::size_t kMaxHexDigits = 2u * 256u * 1024u * 1024u;  // 256 MiB 表上限

// ---------------------------------------------------------------------------
// 小工具
// ---------------------------------------------------------------------------

[[nodiscard]] std::string escape_xml(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const char ch : text) {
        switch (ch) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default: out.push_back(ch); break;
        }
    }
    return out;
}

[[nodiscard]] std::string dec(std::uint64_t v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%llu", static_cast<unsigned long long>(v));
    return buf;
}

[[nodiscard]] std::string dec_i(std::int64_t v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(v));
    return buf;
}

[[nodiscard]] std::string hex8(std::uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "0x%08X", v);
    return buf;
}

[[nodiscard]] std::string hex4(std::uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "0x%04X", v & 0xFFFFu);
    return buf;
}

[[nodiscard]] std::string hexN(std::uint64_t v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "0x%llX", static_cast<unsigned long long>(v));
    return buf;
}

/// 解析属性数值："0x…" 走 16 进制（无符号），其余按 10 进制（可带负号）。
[[nodiscard]] bool parse_num(std::string_view text, std::int64_t& out) noexcept {
    if (text.empty()) {
        return false;
    }
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        std::uint64_t v = 0;
        for (std::size_t i = 2; i < text.size(); ++i) {
            const char ch = text[i];
            int d;
            if (ch >= '0' && ch <= '9') {
                d = ch - '0';
            } else if (ch >= 'a' && ch <= 'f') {
                d = ch - 'a' + 10;
            } else if (ch >= 'A' && ch <= 'F') {
                d = ch - 'A' + 10;
            } else {
                return false;
            }
            if (v > (0xFFFFFFFFFFFFFFFFull - static_cast<std::uint64_t>(d)) / 16ull) {
                return false;
            }
            v = v * 16ull + static_cast<std::uint64_t>(d);
        }
        out = static_cast<std::int64_t>(v);
        return true;
    }
    std::size_t i = 0;
    bool neg = false;
    if (text[0] == '-' || text[0] == '+') {
        neg = text[0] == '-';
        i = 1;
    }
    if (i >= text.size()) {
        return false;
    }
    std::uint64_t v = 0;
    for (; i < text.size(); ++i) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        if (v > 0x0FFFFFFFFFFFFFFFull) {
            return false;
        }
        v = v * 10ull + static_cast<std::uint64_t>(text[i] - '0');
    }
    out = neg ? -static_cast<std::int64_t>(v) : static_cast<std::int64_t>(v);
    return true;
}

[[nodiscard]] const std::string* attr_u(const io_ns::XmlNode& node, std::string_view key) noexcept {
    return node.attribute(key);
}

/// 读取必填数值属性；缺失/非法 → false（调用方报 ParseError）。
[[nodiscard]] bool need_num(const io_ns::XmlNode& node, std::string_view key,
                            std::int64_t& out) noexcept {
    const std::string* v = attr_u(node, key);
    if (v == nullptr) {
        return false;
    }
    return parse_num(*v, out);
}

/// 读 <hexdata> 子元素文本并解码为字节；非法/奇数长度 → false。
[[nodiscard]] bool decode_hexdata(const io_ns::XmlNode& parent,
                                  std::vector<std::uint8_t>& out) noexcept {
    const io_ns::XmlNode* hex = parent.child("hexdata");
    if (hex == nullptr) {
        return false;
    }
    out.clear();
    std::size_t digits = 0;
    int hi = -1;
    for (const char ch : hex->text) {
        if (std::isspace(static_cast<unsigned char>(ch)) != 0) {
            continue;
        }
        int d;
        if (ch >= '0' && ch <= '9') {
            d = ch - '0';
        } else if (ch >= 'a' && ch <= 'f') {
            d = ch - 'a' + 10;
        } else if (ch >= 'A' && ch <= 'F') {
            d = ch - 'A' + 10;
        } else {
            return false;
        }
        if (++digits > kMaxHexDigits) {
            return false;
        }
        if (hi < 0) {
            hi = d;
        } else {
            out.push_back(static_cast<std::uint8_t>((hi << 4) | d));
            hi = -1;
        }
    }
    return hi < 0;
}

/// 编码字节为 hex 文本（大写、每 32 字节换行）。
[[nodiscard]] std::string encode_hexdata(const std::uint8_t* data, std::size_t len) {
    std::string out;
    out.reserve(len * 3);
    for (std::size_t i = 0; i < len; ++i) {
        char buf[4];
        std::snprintf(buf, sizeof(buf), "%02X", data[i]);
        out += buf;
        if ((i + 1) % 32 == 0 && i + 1 < len) {
            out += "\n";
        } else if (i + 1 < len) {
            out += " ";
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// dump：结构化表
// ---------------------------------------------------------------------------

struct GlyphPoint {
    long x = 0;
    long y = 0;
    bool on = true;
};

struct GlyphComponent {
    std::uint16_t flags = 0;
    std::uint16_t gid = 0;
    std::int64_t arg1 = 0;
    std::int64_t arg2 = 0;
    std::uint16_t scale_raw[4] = {0, 0, 0, 0};  // 按旗标取用（raw F2Dot14）
    std::vector<std::uint8_t> instructions{};
};

struct ParsedGlyph {
    std::int16_t num_contours = 0;
    std::int16_t xmin = 0, ymin = 0, xmax = 0, ymax = 0;
    std::vector<std::vector<GlyphPoint>> contours{};
    std::vector<GlyphComponent> components{};
    std::vector<std::uint8_t> instructions{};
    bool empty = false;  // loca 零长度字形
};

/// 解析简单字形点流（含 REPEAT 旗标与短坐标）。
[[nodiscard]] bool parse_simple_points(const std::uint8_t* p, std::size_t len,
                                       std::size_t point_count,
                                       std::vector<GlyphPoint>& pts) noexcept {
    std::size_t cursor = 0;
    std::vector<std::uint8_t> flags;
    flags.reserve(point_count);
    while (flags.size() < point_count) {
        if (cursor >= len) {
            return false;
        }
        const std::uint8_t f = p[cursor++];
        flags.push_back(f);
        if ((f & 0x08u) != 0) {  // REPEAT
            if (cursor >= len) {
                return false;
            }
            const std::uint8_t repeat = p[cursor++];
            for (int r = 0; r < repeat && flags.size() < point_count; ++r) {
                flags.push_back(f);
            }
        }
    }
    if (flags.size() != point_count) {
        return false;
    }
    pts.resize(point_count);
    long acc = 0;
    for (std::size_t i = 0; i < point_count; ++i) {
        const std::uint8_t f = flags[i];
        if ((f & 0x02u) != 0) {  // X_SHORT
            if (cursor >= len) {
                return false;
            }
            const std::uint8_t d = p[cursor++];
            acc += ((f & 0x10u) != 0) ? d : -static_cast<long>(d);
        } else if ((f & 0x10u) == 0) {  // 16 位
            if (cursor + 2 > len) {
                return false;
            }
            acc += static_cast<std::int16_t>(read_be16(p + cursor));
            cursor += 2;
        }
        pts[i].x = acc;
        pts[i].on = (f & 0x01u) != 0;
    }
    acc = 0;
    for (std::size_t i = 0; i < point_count; ++i) {
        const std::uint8_t f = flags[i];
        if ((f & 0x04u) != 0) {  // Y_SHORT
            if (cursor >= len) {
                return false;
            }
            const std::uint8_t d = p[cursor++];
            acc += ((f & 0x20u) != 0) ? d : -static_cast<long>(d);
        } else if ((f & 0x20u) == 0) {
            if (cursor + 2 > len) {
                return false;
            }
            acc += static_cast<std::int16_t>(read_be16(p + cursor));
            cursor += 2;
        }
        pts[i].y = acc;
    }
    return true;
}

/// 解析单个字形（简单/复合/空）。
[[nodiscard]] bool parse_glyph(const std::uint8_t* p, std::size_t len, ParsedGlyph& out) noexcept {
    if (len < 10) {
        return false;
    }
    out.num_contours = static_cast<std::int16_t>(read_be16(p));
    out.xmin = static_cast<std::int16_t>(read_be16(p + 2));
    out.ymin = static_cast<std::int16_t>(read_be16(p + 4));
    out.xmax = static_cast<std::int16_t>(read_be16(p + 6));
    out.ymax = static_cast<std::int16_t>(read_be16(p + 8));
    if (out.num_contours == 0) {
        // 无轮廓字形：头即全部（与 ttf_font 的宽容口径一致；真实字体的
        // instructionLength 尾巴若有也被忽略，compile 重编码为 10 字节头）。
        return true;
    }
    if (out.num_contours > 0) {
        const std::size_t nc = static_cast<std::size_t>(out.num_contours);
        std::size_t cursor = 10;
        if (cursor + nc * 2 + 2 > len) {
            return false;
        }
        std::size_t point_count = 0;
        std::vector<std::size_t> ends(nc);
        for (std::size_t i = 0; i < nc; ++i) {
            ends[i] = read_be16(p + cursor + i * 2);
            if (i > 0 && ends[i] < ends[i - 1] + 1) {
                return false;  // endPts 必须严格递增
            }
        }
        point_count = nc == 0 ? 0 : ends.back() + 1;
        cursor += nc * 2;
        const std::uint16_t instr_len = read_be16(p + cursor);
        cursor += 2;
        if (cursor + instr_len > len) {
            return false;
        }
        out.instructions.assign(p + cursor, p + cursor + instr_len);
        cursor += instr_len;
        std::size_t start = 0;
        std::vector<GlyphPoint> pts;
        if (!parse_simple_points(p + cursor, len - cursor, point_count, pts)) {
            return false;
        }
        for (std::size_t c = 0; c < nc; ++c) {
            const std::size_t end = ends[c];
            out.contours.emplace_back(pts.begin() + static_cast<std::ptrdiff_t>(start),
                                      pts.begin() + static_cast<std::ptrdiff_t>(end + 1));
            start = end + 1;
        }
        return true;
    }
    // 复合字形。
    std::size_t cursor = 10;
    for (int guard = 0; guard < 512; ++guard) {
        if (cursor + 4 > len) {
            return false;
        }
        GlyphComponent comp;
        comp.flags = read_be16(p + cursor);
        comp.gid = read_be16(p + cursor + 2);
        cursor += 4;
        const bool words = (comp.flags & 0x0001u) != 0;
        const bool xy = (comp.flags & 0x0002u) != 0;
        if (words) {
            if (cursor + 4 > len) {
                return false;
            }
            const std::uint16_t a1 = read_be16(p + cursor);
            const std::uint16_t a2 = read_be16(p + cursor + 2);
            comp.arg1 = xy ? static_cast<std::int16_t>(a1) : a1;
            comp.arg2 = xy ? static_cast<std::int16_t>(a2) : a2;
            cursor += 4;
        } else {
            if (cursor + 2 > len) {
                return false;
            }
            const std::uint8_t a1 = p[cursor];
            const std::uint8_t a2 = p[cursor + 1];
            comp.arg1 = xy ? static_cast<std::int8_t>(a1) : a1;
            comp.arg2 = xy ? static_cast<std::int8_t>(a2) : a2;
            cursor += 2;
        }
        if ((comp.flags & 0x0008u) != 0) {  // SCALE
            if (cursor + 2 > len) {
                return false;
            }
            comp.scale_raw[0] = read_be16(p + cursor);
            cursor += 2;
        } else if ((comp.flags & 0x0040u) != 0) {  // X_AND_Y_SCALE
            if (cursor + 4 > len) {
                return false;
            }
            comp.scale_raw[0] = read_be16(p + cursor);
            comp.scale_raw[1] = read_be16(p + cursor + 2);
            cursor += 4;
        } else if ((comp.flags & 0x0080u) != 0) {  // TWO_BY_TWO
            if (cursor + 8 > len) {
                return false;
            }
            comp.scale_raw[0] = read_be16(p + cursor);
            comp.scale_raw[1] = read_be16(p + cursor + 2);
            comp.scale_raw[2] = read_be16(p + cursor + 4);
            comp.scale_raw[3] = read_be16(p + cursor + 6);
            cursor += 8;
        }
        out.components.push_back(comp);
        if ((comp.flags & 0x0020u) == 0) {  // MORE_COMPONENTS 清零
            if ((comp.flags & 0x0100u) != 0) {  // WE_HAVE_INSTRUCTIONS
                if (cursor + 2 > len) {
                    return false;
                }
                const std::uint16_t il = read_be16(p + cursor);
                cursor += 2;
                if (cursor + il > len) {
                    return false;
                }
                out.instructions.assign(p + cursor, p + cursor + il);
                cursor += il;
            }
            return true;
        }
    }
    return false;
}

/// dump 单个字形 XML。
void dump_glyph(std::string& xml, std::size_t gid, const ParsedGlyph& g) {
    if (g.empty) {
        xml += "    <glyph id=\"" + dec(gid) + "\"/>\n";
        return;
    }
    xml += "    <glyph id=\"" + dec(gid) + "\"";
    // 非空字形一律带 bbox（简单字形 compile 会重算并忽略，复合字形/头部字形原样回写）。
    xml += " xmin=\"" + dec_i(g.xmin) + "\" ymin=\"" + dec_i(g.ymin) + "\" xmax=\"" +
           dec_i(g.xmax) + "\" ymax=\"" + dec_i(g.ymax) + "\"";
    xml += ">\n";
    for (std::size_t c = 0; c < g.contours.size(); ++c) {
        xml += "      <contour index=\"" + dec(c) + "\">\n";
        for (const GlyphPoint& pt : g.contours[c]) {
            xml += "        <pt x=\"" + dec_i(pt.x) + "\" y=\"" + dec_i(pt.y) +
                   "\" on=\"" + (pt.on ? "1" : "0") + "\"/>\n";
        }
        xml += "      </contour>\n";
    }
    for (const GlyphComponent& comp : g.components) {
        xml += "      <component flags=\"" + hex4(comp.flags) + "\" gid=\"" + dec(comp.gid) +
               "\" arg1=\"" + dec_i(comp.arg1) + "\" arg2=\"" + dec_i(comp.arg2) + "\"";
        if ((comp.flags & 0x0008u) != 0) {
            xml += " scale=\"" + hexN(comp.scale_raw[0]) + "\"";
        } else if ((comp.flags & 0x0040u) != 0) {
            xml += " xscale=\"" + hexN(comp.scale_raw[0]) + "\" yscale=\"" +
                   hexN(comp.scale_raw[1]) + "\"";
        } else if ((comp.flags & 0x0080u) != 0) {
            xml += " m00=\"" + hexN(comp.scale_raw[0]) + "\" m01=\"" + hexN(comp.scale_raw[1]) +
                   "\" m10=\"" + hexN(comp.scale_raw[2]) + "\" m11=\"" + hexN(comp.scale_raw[3]) +
                   "\"";
        }
        xml += "/>\n";
    }
    if (!g.instructions.empty()) {
        xml += "      <instructions>\n        <hexdata>" +
               encode_hexdata(g.instructions.data(), g.instructions.size()) + "</hexdata>\n"
               "      </instructions>\n";
    }
    xml += "    </glyph>\n";
}

[[nodiscard]] std::string tag_to_str(std::uint32_t tag) noexcept {
    std::string s(4, '?');
    s[0] = static_cast<char>((tag >> 24) & 0xFFu);
    s[1] = static_cast<char>((tag >> 16) & 0xFFu);
    s[2] = static_cast<char>((tag >> 8) & 0xFFu);
    s[3] = static_cast<char>(tag & 0xFFu);
    return s;
}

[[nodiscard]] std::uint32_t str_to_tag(std::string_view s) noexcept {
    if (s.size() != 4) {
        return 0;
    }
    return (static_cast<std::uint32_t>(static_cast<unsigned char>(s[0])) << 24) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(s[1])) << 16) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(s[2])) << 8) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(s[3]));
}

/// head/hhea/maxp/hmtx/cmap/name/loca/glyf/post 之外 → raw。
[[nodiscard]] bool is_structured_tag(std::uint32_t tag) noexcept {
    return tag == font_tag("head") || tag == font_tag("hhea") || tag == font_tag("maxp") ||
           tag == font_tag("hmtx") || tag == font_tag("cmap") || tag == font_tag("name") ||
           tag == font_tag("loca") || tag == font_tag("glyf") || tag == font_tag("post");
}

}  // namespace

// ---------------------------------------------------------------------------
// dump_ttx 主体
// ---------------------------------------------------------------------------

Result<std::string> dump_ttx(const std::uint8_t* data, std::size_t size,
                             const TtxDumpOptions& options, TtxReport* report) noexcept {
    if ((data == nullptr && size != 0) || size == 0) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    auto reader_res = parse::detail::SfntReader::open(data, size, options.face_index);
    if (!reader_res) {
        return Unexpected<ErrorCode>(reader_res.error());
    }
    const parse::detail::SfntReader& reader = *reader_res;

    std::vector<std::uint32_t> tags = reader.tags();
    std::sort(tags.begin(), tags.end());

    // loca / glyf 前置解析（有 glyf+loca+head+maxp 才结构化）。
    const std::uint16_t num_glyphs = reader.glyph_count();
    std::vector<std::uint64_t> loca_offsets;
    bool glyf_ok = false;
    std::uint32_t glyf_tag = font_tag("glyf");
    const auto glyf_view = reader.table(glyf_tag);
    const auto loca_view = reader.table(font_tag("loca"));
    const auto head_view = reader.table(font_tag("head"));
    if (glyf_view.valid() && loca_view.valid() && head_view.valid() && head_view.length >= 54 &&
        num_glyphs > 0) {
        const std::uint16_t loc_format = read_be16(head_view.data + 50);
        const std::size_t entries = static_cast<std::size_t>(num_glyphs) + 1;
        bool ok = true;
        if (loc_format == 0) {
            ok = loca_view.length >= entries * 2;
            if (ok) {
                loca_offsets.resize(entries);
                for (std::size_t i = 0; i < entries; ++i) {
                    loca_offsets[i] =
                        static_cast<std::uint64_t>(read_be16(loca_view.data + i * 2)) * 2u;
                }
            }
        } else if (loc_format == 1) {
            ok = loca_view.length >= entries * 4;
            if (ok) {
                loca_offsets.resize(entries);
                for (std::size_t i = 0; i < entries; ++i) {
                    loca_offsets[i] = read_be32(loca_view.data + i * 4);
                }
            }
        } else {
            ok = false;
        }
        if (ok) {
            for (std::size_t i = 0; i < entries; ++i) {
                if (loca_offsets[i] > glyf_view.length ||
                    (i > 0 && loca_offsets[i] < loca_offsets[i - 1])) {
                    ok = false;
                    break;
                }
            }
        }
        glyf_ok = ok;
    }

    std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    xml += "<ttFont sfntVersion=\"" + hex8(reader.flavor()) + "\">\n";

    TtxReport local_report;
    for (const std::uint32_t tag : tags) {
        const auto view = reader.table(tag);
        if (!view.valid()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::string tag_name = escape_xml(tag_to_str(tag));

        // head。
        if (tag == font_tag("head")) {
            if (view.length < 54) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const std::uint8_t* p = view.data;
            xml += "  <head>\n";
            xml += "    <version value=\"" + hex8(read_be32(p)) + "\"/>\n";
            xml += "    <fontRevision value=\"" + hex8(read_be32(p + 4)) + "\"/>\n";
            xml += "    <checkSumAdjustment value=\"" + hex8(read_be32(p + 8)) + "\"/>\n";
            xml += "    <magicNumber value=\"" + hex8(read_be32(p + 12)) + "\"/>\n";
            xml += "    <flags value=\"" + dec(read_be16(p + 16)) + "\"/>\n";
            xml += "    <unitsPerEm value=\"" + dec(read_be16(p + 18)) + "\"/>\n";
            xml += "    <created value=\"" + hexN((static_cast<std::uint64_t>(read_be32(p + 20)) << 32) | read_be32(p + 24)) + "\"/>\n";
            xml += "    <modified value=\"" + hexN((static_cast<std::uint64_t>(read_be32(p + 28)) << 32) | read_be32(p + 32)) + "\"/>\n";
            xml += "    <xMin value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 36))) + "\"/>\n";
            xml += "    <yMin value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 38))) + "\"/>\n";
            xml += "    <xMax value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 40))) + "\"/>\n";
            xml += "    <yMax value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 42))) + "\"/>\n";
            xml += "    <macStyle value=\"" + dec(read_be16(p + 44)) + "\"/>\n";
            xml += "    <lowestRecPPEM value=\"" + dec(read_be16(p + 46)) + "\"/>\n";
            xml += "    <fontDirectionHint value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 48))) + "\"/>\n";
            xml += "    <indexToLocFormat value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 50))) + "\"/>\n";
            xml += "    <glyphDataFormat value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 52))) + "\"/>\n";
            xml += "  </head>\n";
            local_report.structured_tables.push_back(tag);
            continue;
        }

        // hhea。
        if (tag == font_tag("hhea")) {
            if (view.length < 36) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const std::uint8_t* p = view.data;
            xml += "  <hhea>\n";
            xml += "    <version value=\"" + hex8(read_be32(p)) + "\"/>\n";
            xml += "    <ascent value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 4))) + "\"/>\n";
            xml += "    <descent value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 6))) + "\"/>\n";
            xml += "    <lineGap value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 8))) + "\"/>\n";
            xml += "    <advanceWidthMax value=\"" + dec(read_be16(p + 10)) + "\"/>\n";
            xml += "    <minLeftSideBearing value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 12))) + "\"/>\n";
            xml += "    <minRightSideBearing value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 14))) + "\"/>\n";
            xml += "    <xMaxExtent value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 16))) + "\"/>\n";
            xml += "    <caretSlopeRise value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 18))) + "\"/>\n";
            xml += "    <caretSlopeRun value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 20))) + "\"/>\n";
            xml += "    <caretOffset value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 22))) + "\"/>\n";
            for (int r = 0; r < 4; ++r) {
                xml += "    <reserved value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 24 + r * 2))) + "\"/>\n";
            }
            xml += "    <metricDataFormat value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 32))) + "\"/>\n";
            xml += "    <numberOfHMetrics value=\"" + dec(read_be16(p + 34)) + "\"/>\n";
            xml += "  </hhea>\n";
            local_report.structured_tables.push_back(tag);
            continue;
        }

        // maxp。
        if (tag == font_tag("maxp")) {
            if (view.length < 6) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const std::uint8_t* p = view.data;
            const std::uint32_t version = read_be32(p);
            if (version != 0x00010000u && version != 0x00005000u) {
                // 未知版本 → raw。
                xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
                       encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
                local_report.raw_tables.push_back(tag);
                continue;
            }
            xml += "  <maxp>\n";
            xml += "    <version value=\"" + hex8(version) + "\"/>\n";
            xml += "    <numGlyphs value=\"" + dec(read_be16(p + 4)) + "\"/>\n";
            if (version == 0x00010000u) {
                if (view.length < 32) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                xml += "    <maxPoints value=\"" + dec(read_be16(p + 6)) + "\"/>\n";
                xml += "    <maxContours value=\"" + dec(read_be16(p + 8)) + "\"/>\n";
                xml += "    <maxCompositePoints value=\"" + dec(read_be16(p + 10)) + "\"/>\n";
                xml += "    <maxCompositeContours value=\"" + dec(read_be16(p + 12)) + "\"/>\n";
                xml += "    <maxZones value=\"" + dec(read_be16(p + 14)) + "\"/>\n";
                xml += "    <maxTwilightPoints value=\"" + dec(read_be16(p + 16)) + "\"/>\n";
                xml += "    <maxStorage value=\"" + dec(read_be16(p + 18)) + "\"/>\n";
                xml += "    <maxFunctionDefs value=\"" + dec(read_be16(p + 20)) + "\"/>\n";
                xml += "    <maxInstructionDefs value=\"" + dec(read_be16(p + 22)) + "\"/>\n";
                xml += "    <maxStackElements value=\"" + dec(read_be16(p + 24)) + "\"/>\n";
                xml += "    <maxSizeOfInstructions value=\"" + dec(read_be16(p + 26)) + "\"/>\n";
                xml += "    <maxComponentElements value=\"" + dec(read_be16(p + 28)) + "\"/>\n";
                xml += "    <maxComponentDepth value=\"" + dec(read_be16(p + 30)) + "\"/>\n";
            }
            xml += "  </maxp>\n";
            local_report.structured_tables.push_back(tag);
            continue;
        }

        // hmtx（依赖 hhea）。
        if (tag == font_tag("hmtx")) {
            const auto hhea = reader.table(font_tag("hhea"));
            if (!hhea.valid() || hhea.length < 36) {
                xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
                       encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
                local_report.raw_tables.push_back(tag);
                continue;
            }
            const std::uint16_t nhm = read_be16(hhea.data + 34);
            std::vector<std::uint16_t> advances;
            std::vector<std::int16_t> lsbs;
            std::size_t need = static_cast<std::size_t>(nhm) * 4 +
                               (static_cast<std::size_t>(num_glyphs) > nhm
                                    ? (static_cast<std::size_t>(num_glyphs) - nhm) * 2
                                    : 0);
            if (nhm == 0 || nhm > num_glyphs || view.length < need) {
                xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
                       encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
                local_report.raw_tables.push_back(tag);
                continue;
            }
            xml += "  <hmtx>\n";
            for (std::uint16_t g = 0; g < nhm; ++g) {
                xml += "    <mtx gid=\"" + dec(g) + "\" advance=\"" + dec(read_be16(view.data + g * 4)) +
                       "\" lsb=\"" + dec_i(static_cast<std::int16_t>(read_be16(view.data + g * 4 + 2))) +
                       "\"/>\n";
            }
            for (std::uint16_t g = nhm; g < num_glyphs; ++g) {
                const std::size_t at = static_cast<std::size_t>(nhm) * 4 +
                                       (static_cast<std::size_t>(g) - nhm) * 2;
                xml += "    <lsb gid=\"" + dec(g) + "\" value=\"" +
                       dec_i(static_cast<std::int16_t>(read_be16(view.data + at))) + "\"/>\n";
            }
            xml += "  </hmtx>\n";
            local_report.structured_tables.push_back(tag);
            continue;
        }

        // name。
        if (tag == font_tag("name")) {
            bool ok = view.length >= 6;
            std::uint16_t count = 0;
            std::uint16_t string_off = 0;
            if (ok) {
                if (read_be16(view.data) != 0) {
                    ok = false;
                } else {
                    count = read_be16(view.data + 2);
                    string_off = read_be16(view.data + 4);
                    ok = static_cast<std::size_t>(string_off) <= view.length &&
                         6 + 12u * count <= string_off;
                }
            }
            std::string body;
            if (ok) {
                for (std::uint16_t i = 0; i < count && ok; ++i) {
                    const std::size_t rec = 6 + 12u * i;
                    const std::uint16_t platform = read_be16(view.data + rec);
                    const std::uint16_t encoding = read_be16(view.data + rec + 2);
                    const std::uint16_t lang = read_be16(view.data + rec + 4);
                    const std::uint16_t name_id = read_be16(view.data + rec + 6);
                    const std::uint16_t len = read_be16(view.data + rec + 8);
                    const std::uint16_t off = read_be16(view.data + rec + 10);
                    const std::size_t abs_off = static_cast<std::size_t>(string_off) + off;
                    if (abs_off + len > view.length) {
                        ok = false;
                        break;
                    }
                    if (platform != 0 && platform != 1 && platform != 3) {
                        ok = false;
                        break;
                    }
                    std::string text;
                    if (platform == 0 || platform == 3) {
                        bool utf_ok = true;
                        text = from_utf16be(view.data + abs_off, len, utf_ok);
                        if (!utf_ok) {
                            ok = false;
                            break;
                        }
                    } else {
                        for (std::uint16_t k = 0; k < len; ++k) {
                            const std::uint8_t b = view.data[abs_off + k];
                            text.push_back(b < 0x80u ? static_cast<char>(b) : '?');
                        }
                    }
                    body += "    <namerecord nameID=\"" + dec(name_id) + "\" platformID=\"" +
                            dec(platform) + "\" platEncID=\"" + dec(encoding) +
                            "\" langID=\"" + dec(lang) + "\">" + escape_xml(text) +
                            "</namerecord>\n";
                }
            }
            if (!ok) {
                xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
                       encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
                local_report.raw_tables.push_back(tag);
                continue;
            }
            xml += "  <name>\n" + body + "  </name>\n";
            local_report.structured_tables.push_back(tag);
            continue;
        }

        // cmap。
        if (tag == font_tag("cmap")) {
            bool ok = view.length >= 4;
            std::uint16_t num_tables = 0;
            if (ok) {
                num_tables = read_be16(view.data + 2);
                ok = read_be16(view.data) == 0 && num_tables > 0 &&
                     4 + 8u * num_tables <= view.length;
            }
            struct Subtable {
                std::uint16_t platform = 0;
                std::uint16_t encoding = 0;
                std::uint16_t format = 0;
                std::uint32_t offset = 0;
            };
            std::vector<Subtable> subs;
            if (ok) {
                for (std::uint16_t i = 0; i < num_tables; ++i) {
                    Subtable s;
                    s.platform = read_be16(view.data + 4 + i * 8);
                    s.encoding = read_be16(view.data + 4 + i * 8 + 2);
                    s.offset = read_be32(view.data + 4 + i * 8 + 4);
                    if (s.offset + 2 > view.length) {
                        ok = false;
                        break;
                    }
                    s.format = read_be16(view.data + s.offset);
                    if (s.format != 4 && s.format != 12) {
                        ok = false;
                        break;
                    }
                    subs.push_back(s);
                }
            }
            std::string body;
            if (ok) {
                for (const Subtable& s : subs) {
                    const std::uint8_t* sp = view.data + s.offset;
                    const std::size_t avail = view.length - s.offset;
                    if (s.format == 4) {
                        if (avail < 14) {
                            ok = false;
                            break;
                        }
                        const std::uint16_t seg_count_x2 = read_be16(sp + 6);
                        const std::size_t seg_count = seg_count_x2 / 2;
                        const std::size_t end_at = 14;
                        const std::size_t start_at = end_at + seg_count_x2 + 2;
                        const std::size_t delta_at = start_at + seg_count_x2;
                        const std::size_t range_at = delta_at + seg_count_x2;
                        if (range_at + seg_count_x2 > avail) {
                            ok = false;
                            break;
                        }
                        body += "    <cmapFormat4 platformID=\"" + dec(s.platform) +
                                "\" platEncID=\"" + dec(s.encoding) + "\" language=\"" +
                                dec(read_be16(sp + 4)) + "\">\n";
                        for (std::size_t seg = 0; seg < seg_count; ++seg) {
                            const std::uint16_t end = read_be16(sp + end_at + seg * 2);
                            const std::uint16_t start = read_be16(sp + start_at + seg * 2);
                            const std::uint16_t delta = read_be16(sp + delta_at + seg * 2);
                            const std::uint16_t range = read_be16(sp + range_at + seg * 2);
                            if (start == 0xFFFFu && end == 0xFFFFu) {
                                continue;  // 哨兵段
                            }
                            for (std::uint32_t c = start; c <= end && ok; ++c) {
                                std::uint32_t gid = 0;
                                if (range == 0) {
                                    gid = (c + delta) & 0xFFFFu;
                                } else {
                                    const std::size_t addr =
                                        range_at + seg * 2 + range + (c - start) * 2;
                                    if (addr + 2 > avail) {
                                        ok = false;
                                        break;
                                    }
                                    const std::uint16_t g = read_be16(sp + addr);
                                    if (g != 0) {
                                        gid = (g + delta) & 0xFFFFu;
                                    }
                                }
                                if (gid != 0) {
                                    body += "      <map code=\"" + hexN(c) + "\" gid=\"" +
                                            dec(gid) + "\"/>\n";
                                }
                            }
                            if (!ok) {
                                break;
                            }
                        }
                        body += "    </cmapFormat4>\n";
                    } else {
                        if (avail < 16) {
                            ok = false;
                            break;
                        }
                        const std::uint32_t n_groups = read_be32(sp + 12);
                        if (16u + n_groups * 12u > avail) {
                            ok = false;
                            break;
                        }
                        body += "    <cmapFormat12 platformID=\"" + dec(s.platform) +
                                "\" platEncID=\"" + dec(s.encoding) + "\" language=\"" +
                                dec(read_be32(sp + 8)) + "\">\n";
                        for (std::uint32_t gi = 0; gi < n_groups; ++gi) {
                            const std::uint32_t start = read_be32(sp + 16 + gi * 12);
                            const std::uint32_t end = read_be32(sp + 16 + gi * 12 + 4);
                            const std::uint32_t sg = read_be32(sp + 16 + gi * 12 + 8);
                            for (std::uint64_t c = start; c <= end; ++c) {
                                if (end - start > 0x10FFFFu) {
                                    ok = false;
                                    break;
                                }
                                const std::uint32_t gid =
                                    static_cast<std::uint32_t>(sg + (c - start));
                                if (gid != 0) {
                                    body += "      <map code=\"" + hexN(c) + "\" gid=\"" +
                                            dec(gid) + "\"/>\n";
                                }
                            }
                            if (!ok) {
                                break;
                            }
                        }
                        body += "    </cmapFormat12>\n";
                    }
                }
            }
            if (!ok) {
                xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
                       encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
                local_report.raw_tables.push_back(tag);
                continue;
            }
            xml += "  <cmap version=\"0\">\n" + body + "  </cmap>\n";
            local_report.structured_tables.push_back(tag);
            continue;
        }

        // loca。
        if (tag == font_tag("loca")) {
            if (!glyf_ok) {
                xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
                       encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
                local_report.raw_tables.push_back(tag);
                continue;
            }
            xml += "  <loca>\n";
            for (std::size_t i = 0; i < loca_offsets.size(); ++i) {
                xml += "    <entry index=\"" + dec(i) + "\" offset=\"" + dec(loca_offsets[i]) +
                       "\"/>\n";
            }
            xml += "  </loca>\n";
            local_report.structured_tables.push_back(tag);
            continue;
        }

        // glyf。
        if (tag == font_tag("glyf")) {
            if (!glyf_ok) {
                xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
                       encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
                local_report.raw_tables.push_back(tag);
                continue;
            }
            xml += "  <glyf>\n";
            for (std::uint16_t g = 0; g < num_glyphs; ++g) {
                const std::uint64_t from = loca_offsets[g];
                const std::uint64_t to = loca_offsets[g + 1];
                ParsedGlyph glyph;
                if (to == from) {
                    glyph.empty = true;
                } else if (!parse_glyph(view.data + from,
                                        static_cast<std::size_t>(to - from), glyph)) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                dump_glyph(xml, g, glyph);
            }
            xml += "  </glyf>\n";
            local_report.structured_tables.push_back(tag);
            local_report.glyph_count = num_glyphs;
            continue;
        }

        // post：只结构化 v3.0。
        if (tag == font_tag("post")) {
            if (view.length >= 32 && read_be32(view.data) == 0x00030000u) {
                const std::uint8_t* p = view.data;
                xml += "  <post>\n";
                xml += "    <version value=\"" + hex8(0x00030000u) + "\"/>\n";
                xml += "    <italicAngle value=\"" + dec_i(static_cast<std::int32_t>(read_be32(p + 4))) + "\"/>\n";
                xml += "    <underlinePosition value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 8))) + "\"/>\n";
                xml += "    <underlineThickness value=\"" + dec_i(static_cast<std::int16_t>(read_be16(p + 10))) + "\"/>\n";
                xml += "    <isFixedPitch value=\"" + dec(read_be32(p + 12)) + "\"/>\n";
                xml += "    <minMemType42 value=\"" + dec(read_be32(p + 16)) + "\"/>\n";
                xml += "    <maxMemType42 value=\"" + dec(read_be32(p + 20)) + "\"/>\n";
                xml += "    <minMemType1 value=\"" + dec(read_be32(p + 24)) + "\"/>\n";
                xml += "    <maxMemType1 value=\"" + dec(read_be32(p + 28)) + "\"/>\n";
                xml += "  </post>\n";
                local_report.structured_tables.push_back(tag);
                continue;
            }
            xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
                   encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
            local_report.raw_tables.push_back(tag);
            continue;
        }

        // 其余表 → raw。
        xml += "  <raw tag=\"" + tag_name + "\">\n    <hexdata>" +
               encode_hexdata(view.data, view.length) + "</hexdata>\n  </raw>\n";
        local_report.raw_tables.push_back(tag);
    }

    xml += "</ttFont>\n";
    if (report != nullptr) {
        *report = std::move(local_report);
    }
    return xml;
}

// ---------------------------------------------------------------------------
// compile：XML → sfnt
// ---------------------------------------------------------------------------

namespace {

/// 读子元素 <name value="…"/> 的数值；缺失/非法 → false。
[[nodiscard]] bool field_num(const io_ns::XmlNode& node, std::string_view key,
                             std::int64_t& out) noexcept {
    const io_ns::XmlNode* f = node.child(key);
    if (f == nullptr) {
        return false;
    }
    return need_num(*f, "value", out);
}

/// XML 字形（已解码的中间形态）。
struct XmlGlyph {
    enum class Kind : std::uint8_t { Empty, Header, Simple, Composite };
    Kind kind = Kind::Empty;
    std::int64_t xmin = 0, ymin = 0, xmax = 0, ymax = 0;
    std::vector<std::vector<detail::GPoint>> contours{};
    std::vector<GlyphComponent> components{};
    std::vector<std::uint8_t> instructions{};
};

/// 解析 <glyph> 元素。
[[nodiscard]] ErrorCode parse_xml_glyph(const io_ns::XmlNode& node, XmlGlyph& out) noexcept {
    std::int64_t id = 0;
    if (!need_num(node, "id", id) || id < 0 || id > 0xFFFF) {
        return ErrorCode::ParseError;
    }
    const auto get_bbox = [&](bool& ok) {
        ok = need_num(node, "xmin", out.xmin) && need_num(node, "ymin", out.ymin) &&
             need_num(node, "xmax", out.xmax) && need_num(node, "ymax", out.ymax);
    };
    const std::vector<const io_ns::XmlNode*> contours = node.children_named("contour");
    const std::vector<const io_ns::XmlNode*> components = node.children_named("component");
    const io_ns::XmlNode* instr = node.child("instructions");
    if (instr != nullptr) {
        if (!decode_hexdata(*instr, out.instructions)) {
            return ErrorCode::ParseError;
        }
    }
    if (!components.empty()) {
        bool ok = false;
        get_bbox(ok);
        if (!ok) {
            return ErrorCode::ParseError;  // 复合字形 bbox 必填
        }
        out.kind = XmlGlyph::Kind::Composite;
        for (const io_ns::XmlNode* comp : components) {
            GlyphComponent c;
            std::int64_t flags = 0;
            std::int64_t gid = 0;
            if (!need_num(*comp, "flags", flags) || flags < 0 || flags > 0xFFFFu ||
                !need_num(*comp, "gid", gid) || gid < 0 || gid > 0xFFFFu ||
                !need_num(*comp, "arg1", c.arg1) || !need_num(*comp, "arg2", c.arg2)) {
                return ErrorCode::ParseError;
            }
            c.flags = static_cast<std::uint16_t>(flags);
            c.gid = static_cast<std::uint16_t>(gid);
            const auto scale_attr = [&](std::string_view key, std::uint16_t& slot) {
                std::int64_t v = 0;
                if (!need_num(*comp, key, v) || v < 0 || v > 0xFFFFu) {
                    return false;
                }
                slot = static_cast<std::uint16_t>(v);
                return true;
            };
            if ((c.flags & 0x0008u) != 0) {
                if (!scale_attr("scale", c.scale_raw[0])) {
                    return ErrorCode::ParseError;
                }
            } else if ((c.flags & 0x0040u) != 0) {
                if (!scale_attr("xscale", c.scale_raw[0]) ||
                    !scale_attr("yscale", c.scale_raw[1])) {
                    return ErrorCode::ParseError;
                }
            } else if ((c.flags & 0x0080u) != 0) {
                if (!scale_attr("m00", c.scale_raw[0]) || !scale_attr("m01", c.scale_raw[1]) ||
                    !scale_attr("m10", c.scale_raw[2]) || !scale_attr("m11", c.scale_raw[3])) {
                    return ErrorCode::ParseError;
                }
            }
            // 参数范围按旗标语义校验。
            const bool words = (c.flags & 0x0001u) != 0;
            const bool xy = (c.flags & 0x0002u) != 0;
            const std::int64_t lo = words ? -32768 : (xy ? -128 : 0);
            const std::int64_t hi = words ? 65535 : (xy ? 32767 : 255);
            if (c.arg1 < lo || c.arg1 > hi || c.arg2 < lo || c.arg2 > hi) {
                return ErrorCode::ParseError;
            }
            out.components.push_back(c);
        }
        const bool has_instr_flag =
            !out.components.empty() && (out.components.back().flags & 0x0100u) != 0;
        if (has_instr_flag != !out.instructions.empty()) {
            return ErrorCode::ParseError;
        }
        return ErrorCode::Ok;
    }
    if (!contours.empty()) {
        out.kind = XmlGlyph::Kind::Simple;
        for (const io_ns::XmlNode* contour : contours) {
            std::vector<detail::GPoint> pts;
            for (const io_ns::XmlNode& pt : contour->children) {
                if (pt.name != "pt") {
                    return ErrorCode::ParseError;
                }
                detail::GPoint p;
                std::int64_t x = 0, y = 0, on = 0;
                if (!need_num(pt, "x", x) || !need_num(pt, "y", y) ||
                    !need_num(pt, "on", on) || (on != 0 && on != 1)) {
                    return ErrorCode::ParseError;
                }
                p.x = static_cast<long>(x);
                p.y = static_cast<long>(y);
                p.on = on == 1;
                pts.push_back(p);
            }
            out.contours.push_back(std::move(pts));
        }
        return ErrorCode::Ok;
    }
    bool ok = false;
    get_bbox(ok);
    out.kind = ok ? XmlGlyph::Kind::Header : XmlGlyph::Kind::Empty;
    return ErrorCode::Ok;
}

/// 编码 XML 字形为 glyf 字节（空字形返回空向量）。
[[nodiscard]] std::vector<std::uint8_t> encode_xml_glyph(const XmlGlyph& g) {
    std::vector<std::uint8_t> out;
    switch (g.kind) {
        case XmlGlyph::Kind::Empty:
            return out;
        case XmlGlyph::Kind::Simple: {
            std::vector<detail::GContour> contours;
            contours.reserve(g.contours.size());
            for (const auto& pts : g.contours) {
                detail::GContour c;
                c.pts = pts;
                contours.push_back(std::move(c));
            }
            if (contours.empty()) {
                return out;
            }
            return detail::encode_simple_glyph(contours, g.instructions);
        }
        case XmlGlyph::Kind::Header: {
            const auto c16 = [](std::int64_t v) -> std::uint16_t {
                const std::int16_t s = v < -32768 ? -32768 : (v > 32767 ? 32767 : static_cast<std::int16_t>(v));
                return static_cast<std::uint16_t>(s);
            };
            put16(out, 0);  // numberOfContours = 0
            put16(out, c16(g.xmin));
            put16(out, c16(g.ymin));
            put16(out, c16(g.xmax));
            put16(out, c16(g.ymax));
            return out;
        }
        case XmlGlyph::Kind::Composite: {
            const auto c16 = [](std::int64_t v) -> std::uint16_t {
                const std::int16_t s = v < -32768 ? -32768 : (v > 32767 ? 32767 : static_cast<std::int16_t>(v));
                return static_cast<std::uint16_t>(s);
            };
            put16(out, 0xFFFFu);  // numberOfContours = -1
            put16(out, c16(g.xmin));
            put16(out, c16(g.ymin));
            put16(out, c16(g.xmax));
            put16(out, c16(g.ymax));
            for (const GlyphComponent& c : g.components) {
                put16(out, c.flags);
                put16(out, c.gid);
                const bool words = (c.flags & 0x0001u) != 0;
                if (words) {
                    put16(out, static_cast<std::uint16_t>(static_cast<std::uint16_t>(c.arg1) & 0xFFFFu));
                    put16(out, static_cast<std::uint16_t>(static_cast<std::uint16_t>(c.arg2) & 0xFFFFu));
                } else {
                    out.push_back(static_cast<std::uint8_t>(c.arg1 & 0xFFu));
                    out.push_back(static_cast<std::uint8_t>(c.arg2 & 0xFFu));
                }
                if ((c.flags & 0x0008u) != 0) {
                    put16(out, c.scale_raw[0]);
                } else if ((c.flags & 0x0040u) != 0) {
                    put16(out, c.scale_raw[0]);
                    put16(out, c.scale_raw[1]);
                } else if ((c.flags & 0x0080u) != 0) {
                    put16(out, c.scale_raw[0]);
                    put16(out, c.scale_raw[1]);
                    put16(out, c.scale_raw[2]);
                    put16(out, c.scale_raw[3]);
                }
            }
            if ((g.components.back().flags & 0x0100u) != 0) {
                put16(out, static_cast<std::uint32_t>(g.instructions.size() & 0xFFFFu));
                out.insert(out.end(), g.instructions.begin(), g.instructions.end());
            }
            return out;
        }
    }
    return out;
}

/// XML 嵌套深度检查。
[[nodiscard]] ErrorCode check_depth(const io_ns::XmlNode& node, std::size_t depth) noexcept {
    if (depth > kMaxDepth) {
        return ErrorCode::OutOfRange;
    }
    for (const io_ns::XmlNode& c : node.children) {
        if (const ErrorCode ec = check_depth(c, depth + 1); ec != ErrorCode::Ok) {
            return ec;
        }
    }
    return ErrorCode::Ok;
}

}  // namespace

Result<std::vector<std::uint8_t>> compile_ttx(std::string_view xml) noexcept {
    auto root_res = io_ns::parse_xml(xml);
    if (!root_res) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const io_ns::XmlNode& root = *root_res;
    if (root.name != "ttFont") {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    if (const ErrorCode ec = check_depth(root, 0); ec != ErrorCode::Ok) {
        return Unexpected<ErrorCode>(ec);
    }
    std::int64_t flavor = 0;
    if (!need_num(root, "sfntVersion", flavor) || flavor < 0 || flavor > 0xFFFFFFFFll) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }

    // 解码全部表元素。
    std::vector<SfntTable> tables;
    tables.reserve(root.children.size());
    bool has_glyf_xml = false;
    std::vector<XmlGlyph> glyphs;
    std::vector<std::uint64_t> xml_loca;
    std::int16_t loc_format_from_head = 1;
    bool have_head = false;
    std::int64_t maxp_num_glyphs = -1;
    std::int64_t nhm_from_hhea = -1;

    if (root.children.size() > kMaxTables) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    for (const io_ns::XmlNode& node : root.children) {
        const std::string& name = node.name;
        std::uint32_t tag = 0;
        std::vector<std::uint8_t> bytes;
        if (name == "raw") {
            const std::string* tag_attr = node.attribute("tag");
            if (tag_attr == nullptr || tag_attr->size() != 4) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            tag = str_to_tag(*tag_attr);
            if (tag == 0) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            if (!decode_hexdata(node, bytes)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
        } else if (name == "head") {
            std::int64_t version = 0, font_revision = 0, magic = 0, flags = 0, upem = 0;
            std::int64_t created = 0, modified = 0;
            std::int64_t xmin = 0, ymin = 0, xmax = 0, ymax = 0;
            std::int64_t mac_style = 0, ppem = 0, dir_hint = 0, loc_fmt = 0, glyph_fmt = 0;
            const bool ok = field_num(node, "version", version) &&
                            field_num(node, "fontRevision", font_revision) &&
                            field_num(node, "magicNumber", magic) &&
                            field_num(node, "flags", flags) &&
                            field_num(node, "unitsPerEm", upem) &&
                            field_num(node, "created", created) &&
                            field_num(node, "modified", modified) &&
                            field_num(node, "xMin", xmin) && field_num(node, "yMin", ymin) &&
                            field_num(node, "xMax", xmax) && field_num(node, "yMax", ymax) &&
                            field_num(node, "macStyle", mac_style) &&
                            field_num(node, "lowestRecPPEM", ppem) &&
                            field_num(node, "fontDirectionHint", dir_hint) &&
                            field_num(node, "indexToLocFormat", loc_fmt) &&
                            field_num(node, "glyphDataFormat", glyph_fmt);
            if (!ok || upem < 16 || upem > 16384 || (loc_fmt != 0 && loc_fmt != 1) ||
                xmin < -32768 || xmin > 32767 || xmax < -32768 || xmax > 32767 ||
                ymin < -32768 || ymin > 32767 || ymax < -32768 || ymax > 32767) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            tag = font_tag("head");
            have_head = true;
            loc_format_from_head = static_cast<std::int16_t>(loc_fmt);
            detail::put32(bytes, static_cast<std::uint32_t>(version) & 0xFFFFFFFFu);
            detail::put32(bytes, static_cast<std::uint32_t>(font_revision) & 0xFFFFFFFFu);
            detail::put32(bytes, 0);  // checkSumAdjustment 由 sfnt_writer 重算
            detail::put32(bytes, static_cast<std::uint32_t>(magic) & 0xFFFFFFFFu);
            detail::put16(bytes, static_cast<std::uint32_t>(flags) & 0xFFFFu);
            detail::put16(bytes, static_cast<std::uint32_t>(upem) & 0xFFFFu);
            detail::put64(bytes, static_cast<std::uint64_t>(created));
            detail::put64(bytes, static_cast<std::uint64_t>(modified));
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(xmin)));
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(ymin)));
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(xmax)));
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(ymax)));
            detail::put16(bytes, static_cast<std::uint32_t>(mac_style) & 0xFFFFu);
            detail::put16(bytes, static_cast<std::uint32_t>(ppem) & 0xFFFFu);
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(dir_hint)));
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(loc_fmt)));
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(glyph_fmt)));
        } else if (name == "hhea") {
            std::int64_t version = 0, ascent = 0, desc = 0, gap = 0, adv_max = 0;
            std::int64_t min_lsb = 0, min_rsb = 0, x_max = 0;
            std::int64_t rise = 0, run = 0, offset = 0;
            std::int64_t r0 = 0, r1 = 0, r2 = 0, r3 = 0;
            std::int64_t metric_fmt = 0, nhm = 0;
            const std::vector<const io_ns::XmlNode*> reserved = node.children_named("reserved");
            const bool ok = field_num(node, "version", version) &&
                            field_num(node, "ascent", ascent) &&
                            field_num(node, "descent", desc) &&
                            field_num(node, "lineGap", gap) &&
                            field_num(node, "advanceWidthMax", adv_max) &&
                            field_num(node, "minLeftSideBearing", min_lsb) &&
                            field_num(node, "minRightSideBearing", min_rsb) &&
                            field_num(node, "xMaxExtent", x_max) &&
                            field_num(node, "caretSlopeRise", rise) &&
                            field_num(node, "caretSlopeRun", run) &&
                            field_num(node, "caretOffset", offset) &&
                            reserved.size() == 4 &&
                            need_num(*reserved[0], "value", r0) &&
                            need_num(*reserved[1], "value", r1) &&
                            need_num(*reserved[2], "value", r2) &&
                            need_num(*reserved[3], "value", r3) &&
                            field_num(node, "metricDataFormat", metric_fmt) &&
                            field_num(node, "numberOfHMetrics", nhm);
            if (!ok || nhm < 1 || nhm > 0xFFFF) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            tag = font_tag("hhea");
            nhm_from_hhea = nhm;
            const auto c16 = [](std::int64_t v) -> std::uint16_t {
                const std::int16_t s = v < -32768 ? -32768 : (v > 32767 ? 32767 : static_cast<std::int16_t>(v));
                return static_cast<std::uint16_t>(s);
            };
            detail::put32(bytes, static_cast<std::uint32_t>(version) & 0xFFFFFFFFu);
            detail::put16(bytes, c16(ascent));
            detail::put16(bytes, c16(desc));
            detail::put16(bytes, c16(gap));
            detail::put16(bytes, static_cast<std::uint32_t>(adv_max) & 0xFFFFu);
            detail::put16(bytes, c16(min_lsb));
            detail::put16(bytes, c16(min_rsb));
            detail::put16(bytes, c16(x_max));
            detail::put16(bytes, c16(rise));
            detail::put16(bytes, c16(run));
            detail::put16(bytes, c16(offset));
            detail::put16(bytes, c16(r0));
            detail::put16(bytes, c16(r1));
            detail::put16(bytes, c16(r2));
            detail::put16(bytes, c16(r3));
            detail::put16(bytes, c16(metric_fmt));
            detail::put16(bytes, static_cast<std::uint32_t>(nhm) & 0xFFFFu);
        } else if (name == "maxp") {
            std::int64_t version = 0, num_glyphs = 0;
            if (!field_num(node, "version", version) || !field_num(node, "numGlyphs", num_glyphs) ||
                num_glyphs < 0 || num_glyphs > 0xFFFF) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            tag = font_tag("maxp");
            maxp_num_glyphs = num_glyphs;
            detail::put32(bytes, static_cast<std::uint32_t>(version) & 0xFFFFFFFFu);
            detail::put16(bytes, static_cast<std::uint32_t>(num_glyphs) & 0xFFFFu);
            if (version == 0x00010000u) {
                std::int64_t vals[13] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
                const char* keys[13] = {"maxPoints", "maxContours", "maxCompositePoints",
                                        "maxCompositeContours", "maxZones", "maxTwilightPoints",
                                        "maxStorage", "maxFunctionDefs", "maxInstructionDefs",
                                        "maxStackElements", "maxSizeOfInstructions",
                                        "maxComponentElements", "maxComponentDepth"};
                for (int i = 0; i < 13; ++i) {
                    if (!field_num(node, keys[i], vals[i]) || vals[i] < 0 ||
                        vals[i] > 0xFFFF) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                }
                for (int i = 0; i < 13; ++i) {
                    detail::put16(bytes, static_cast<std::uint32_t>(vals[i]) & 0xFFFFu);
                }
            } else if (version != 0x00005000u) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
        } else if (name == "hmtx") {
            const std::vector<const io_ns::XmlNode*> mtx = node.children_named("mtx");
            const std::vector<const io_ns::XmlNode*> lsb = node.children_named("lsb");
            if (mtx.empty() || mtx.size() > 0xFFFF) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            std::vector<std::uint16_t> advances;
            std::vector<std::int64_t> lsb_vals;
            for (std::size_t i = 0; i < mtx.size(); ++i) {
                std::int64_t gid = 0, adv = 0, v = 0;
                if (!need_num(*mtx[i], "gid", gid) || gid != static_cast<std::int64_t>(i) ||
                    !need_num(*mtx[i], "advance", adv) || adv < 0 || adv > 0xFFFF ||
                    !need_num(*mtx[i], "lsb", v) || v < -32768 || v > 32767) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                advances.push_back(static_cast<std::uint16_t>(adv));
                lsb_vals.push_back(v);
            }
            for (std::size_t i = 0; i < lsb.size(); ++i) {
                std::int64_t gid = 0, v = 0;
                if (!need_num(*lsb[i], "gid", gid) ||
                    gid != static_cast<std::int64_t>(mtx.size() + i) || v < -32768 ||
                    v > 32767) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                lsb_vals.push_back(v);
            }
            if (maxp_num_glyphs >= 0 &&
                static_cast<std::int64_t>(lsb_vals.size()) != maxp_num_glyphs) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            if (nhm_from_hhea >= 0 &&
                static_cast<std::int64_t>(advances.size()) != nhm_from_hhea) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            tag = font_tag("hmtx");
            for (std::size_t i = 0; i < advances.size(); ++i) {
                detail::put16(bytes, advances[i]);
                detail::put16(bytes, static_cast<std::uint32_t>(
                                         static_cast<std::uint16_t>(lsb_vals[i])));
            }
            for (std::size_t i = advances.size(); i < lsb_vals.size(); ++i) {
                detail::put16(bytes, static_cast<std::uint32_t>(
                                         static_cast<std::uint16_t>(lsb_vals[i])));
            }
        } else if (name == "cmap") {
            std::int64_t version = 0;
            if (!need_num(node, "version", version) || version != 0) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            struct Sub {
                std::uint16_t platform = 0;
                std::uint16_t encoding = 0;
                std::uint16_t language = 0;
                std::vector<std::pair<std::uint32_t, std::uint16_t>> pairs{};
            };
            std::vector<Sub> subs;
            for (const io_ns::XmlNode& child : node.children) {
                const io_ns::XmlNode* sub = &child;
                Sub s;
                std::int64_t platform = 0, encoding = 0, language = 0;
                const bool is4 = sub->name == "cmapFormat4";
                const bool is12 = sub->name == "cmapFormat12";
                if (!is4 && !is12) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                if (!need_num(*sub, "platformID", platform) ||
                    !need_num(*sub, "platEncID", encoding) ||
                    !need_num(*sub, "language", language) || platform < 0 || platform > 0xFFFF ||
                    encoding < 0 || encoding > 0xFFFF) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                s.platform = static_cast<std::uint16_t>(platform);
                s.encoding = static_cast<std::uint16_t>(encoding);
                s.language = static_cast<std::uint16_t>(language);
                const bool want4 = (platform == 3 && encoding == 1);
                const bool want12 =
                    (platform == 3 && encoding == 10) ||
                    (platform == 0 && (encoding == 3 || encoding == 4 || encoding == 6));
                if (is4 != want4 || is12 != want12) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                for (const io_ns::XmlNode* map : sub->children_named("map")) {
                    std::int64_t code = 0, gid = 0;
                    if (!need_num(*map, "code", code) || !need_num(*map, "gid", gid) ||
                        code < 0 || code > 0x10FFFFu || gid < 0 || gid > 0xFFFFu) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                    if (is4 && code > 0xFFFFu) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                    s.pairs.emplace_back(static_cast<std::uint32_t>(code),
                                         static_cast<std::uint16_t>(gid));
                }
                std::sort(s.pairs.begin(), s.pairs.end());
                subs.push_back(std::move(s));
            }
            std::sort(subs.begin(), subs.end(), [](const Sub& a, const Sub& b) {
                return a.platform != b.platform ? a.platform < b.platform
                                                : a.encoding < b.encoding;
            });
            for (std::size_t i = 1; i < subs.size(); ++i) {
                if (subs[i].platform == subs[i - 1].platform &&
                    subs[i].encoding == subs[i - 1].encoding) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);  // 平台重复
                }
            }
            tag = font_tag("cmap");
            detail::put16(bytes, 0);
            detail::put16(bytes, static_cast<std::uint32_t>(subs.size()));
            std::size_t off = 4 + 8 * subs.size();
            for (const Sub& s : subs) {
                detail::put16(bytes, s.platform);
                detail::put16(bytes, s.encoding);
                detail::put32(bytes, static_cast<std::uint32_t>(off));
                off += (s.platform == 3 && s.encoding == 1)
                           ? encode_cmap_format4(s.pairs).size()
                           : encode_cmap_format12(s.pairs).size();
            }
            for (const Sub& s : subs) {
                std::vector<std::uint8_t> sub_bytes = (s.platform == 3 && s.encoding == 1)
                                                          ? encode_cmap_format4(s.pairs)
                                                          : encode_cmap_format12(s.pairs);
                bytes.insert(bytes.end(), sub_bytes.begin(), sub_bytes.end());
            }
        } else if (name == "name") {
            std::int64_t version = 0;
            if (!need_num(node, "version", version)) {
                version = 0;  // dump 不产 version 属性；缺省 0
            }
            if (version != 0) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            struct Rec {
                std::uint16_t platform = 0, encoding = 0, lang = 0, id = 0;
                std::vector<std::uint8_t> bytes{};
            };
            std::vector<Rec> records;
            for (const io_ns::XmlNode* nr : node.children_named("namerecord")) {
                Rec r;
                std::int64_t name_id = 0, platform = 0, encoding = 0, lang = 0;
                if (!need_num(*nr, "nameID", name_id) || name_id < 0 || name_id > 0xFFFF ||
                    !need_num(*nr, "platformID", platform) || platform < 0 || platform > 0xFFFF ||
                    !need_num(*nr, "platEncID", encoding) || encoding < 0 ||
                    encoding > 0xFFFF || !need_num(*nr, "langID", lang) || lang < 0 ||
                    lang > 0xFFFF) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                if (platform != 0 && platform != 1 && platform != 3) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                r.platform = static_cast<std::uint16_t>(platform);
                r.encoding = static_cast<std::uint16_t>(encoding);
                r.lang = static_cast<std::uint16_t>(lang);
                r.id = static_cast<std::uint16_t>(name_id);
                if (platform == 0 || platform == 3) {
                    bool ok = true;
                    r.bytes = to_utf16be_strict(nr->text, ok);
                    if (!ok) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                } else {
                    for (const char ch : nr->text) {
                        const auto c = static_cast<unsigned char>(ch);
                        r.bytes.push_back(c < 0x80u ? c : static_cast<std::uint8_t>('?'));
                    }
                }
                records.push_back(std::move(r));
            }
            std::sort(records.begin(), records.end(), [](const Rec& a, const Rec& b) {
                if (a.platform != b.platform) return a.platform < b.platform;
                if (a.encoding != b.encoding) return a.encoding < b.encoding;
                if (a.lang != b.lang) return a.lang < b.lang;
                return a.id < b.id;
            });
            tag = font_tag("name");
            detail::put16(bytes, 0);
            detail::put16(bytes, static_cast<std::uint32_t>(records.size()));
            detail::put16(bytes, static_cast<std::uint32_t>(6 + 12 * records.size()));
            std::size_t off = 0;
            for (const Rec& r : records) {
                detail::put16(bytes, r.platform);
                detail::put16(bytes, r.encoding);
                detail::put16(bytes, r.lang);
                detail::put16(bytes, r.id);
                detail::put16(bytes, static_cast<std::uint32_t>(r.bytes.size()));
                detail::put16(bytes, static_cast<std::uint32_t>(off));
                off += r.bytes.size();
            }
            for (const Rec& r : records) {
                bytes.insert(bytes.end(), r.bytes.begin(), r.bytes.end());
            }
        } else if (name == "loca") {
            const std::vector<const io_ns::XmlNode*> entries = node.children_named("entry");
            for (std::size_t i = 0; i < entries.size(); ++i) {
                std::int64_t index = 0, offset = 0;
                if (!need_num(*entries[i], "index", index) ||
                    index != static_cast<std::int64_t>(i) || !need_num(*entries[i], "offset", offset) ||
                    offset < 0) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                xml_loca.push_back(static_cast<std::uint64_t>(offset));
            }
            continue;  // loca 在 glyf 之后统一编码
        } else if (name == "glyf") {
            has_glyf_xml = true;
            for (std::size_t gi = 0; gi < node.children.size(); ++gi) {
                const io_ns::XmlNode* glyph_node = &node.children[gi];
                if (glyph_node->name != "glyph") {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                std::int64_t id = 0;
                if (!need_num(*glyph_node, "id", id) || id != static_cast<std::int64_t>(gi)) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);  // 字形号必须连续
                }
                XmlGlyph g;
                if (const ErrorCode ec = parse_xml_glyph(*glyph_node, g); ec != ErrorCode::Ok) {
                    return Unexpected<ErrorCode>(ec);
                }
                glyphs.push_back(std::move(g));
            }
            continue;  // 与 loca 一并在下方编码
        } else if (name == "post") {
            std::int64_t version = 0, italic = 0, upos = 0, uthick = 0, fixed = 0;
            std::int64_t min42 = 0, max42 = 0, min1 = 0, max1 = 0;
            const bool ok = field_num(node, "version", version) &&
                            field_num(node, "italicAngle", italic) &&
                            field_num(node, "underlinePosition", upos) &&
                            field_num(node, "underlineThickness", uthick) &&
                            field_num(node, "isFixedPitch", fixed) &&
                            field_num(node, "minMemType42", min42) &&
                            field_num(node, "maxMemType42", max42) &&
                            field_num(node, "minMemType1", min1) &&
                            field_num(node, "maxMemType1", max1);
            if (!ok || version != 0x00030000u) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            tag = font_tag("post");
            detail::put32(bytes, 0x00030000u);
            detail::put32(bytes, static_cast<std::uint32_t>(italic) & 0xFFFFFFFFu);
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(upos)));
            detail::put16(bytes, static_cast<std::uint32_t>(static_cast<std::uint16_t>(uthick)));
            detail::put32(bytes, static_cast<std::uint32_t>(fixed) & 0xFFFFFFFFu);
            detail::put32(bytes, static_cast<std::uint32_t>(min42) & 0xFFFFFFFFu);
            detail::put32(bytes, static_cast<std::uint32_t>(max42) & 0xFFFFFFFFu);
            detail::put32(bytes, static_cast<std::uint32_t>(min1) & 0xFFFFFFFFu);
            detail::put32(bytes, static_cast<std::uint32_t>(max1) & 0xFFFFFFFFu);
        } else {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);  // 未知子元素
        }
        tables.push_back(SfntTable{tag, std::move(bytes)});
    }

    // glyf 编码与 loca 重建。
    if (has_glyf_xml) {
        if (maxp_num_glyphs >= 0 &&
            static_cast<std::int64_t>(glyphs.size()) != maxp_num_glyphs) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        if (glyphs.empty()) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
        std::vector<std::uint8_t> glyf_bytes;
        std::vector<std::uint64_t> offsets(glyphs.size() + 1, 0);
        for (std::size_t i = 0; i < glyphs.size(); ++i) {
        std::vector<std::uint8_t> bytes = encode_xml_glyph(glyphs[i]);
        if (!bytes.empty()) {
            // 字形字节原样落位（glyf 字形间无对齐要求；短 loca 的偶数约束在
            // loca 编码处按 head.indexToLocFormat 校验）。
            glyf_bytes.insert(glyf_bytes.end(), bytes.begin(), bytes.end());
            offsets[i + 1] = glyf_bytes.size();
        } else {
            offsets[i + 1] = glyf_bytes.size();
        }
        }
        if (xml_loca.size() == offsets.size()) {
            for (std::size_t i = 0; i < offsets.size(); ++i) {
                if (xml_loca[i] != offsets[i]) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
            }
        } else if (!xml_loca.empty()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);  // 条目数不符
        }
        const std::int16_t loc_fmt = have_head ? loc_format_from_head : 1;
        std::vector<std::uint8_t> loca_bytes;
        for (const std::uint64_t off : offsets) {
            if (loc_fmt == 0) {
                if (off % 2 != 0 || off > 0xFFFFu * 2u) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                detail::put16(loca_bytes, static_cast<std::uint32_t>(off / 2));
            } else {
                detail::put32(loca_bytes, static_cast<std::uint32_t>(off));
            }
        }
        tables.push_back(SfntTable{font_tag("glyf"), std::move(glyf_bytes)});
        tables.push_back(SfntTable{font_tag("loca"), std::move(loca_bytes)});
    } else if (!xml_loca.empty()) {
        // 独立 loca（无 glyf）：按 head 的 indexToLocFormat（缺省长格式）编码。
        const std::int16_t loc_fmt = have_head ? loc_format_from_head : 1;
        std::vector<std::uint8_t> loca_bytes;
        for (const std::uint64_t off : xml_loca) {
            if (loc_fmt == 0) {
                if (off % 2 != 0 || off / 2 > 0xFFFFu) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                detail::put16(loca_bytes, static_cast<std::uint32_t>(off / 2));
            } else {
                if (off > 0xFFFFFFFFull) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                detail::put32(loca_bytes, static_cast<std::uint32_t>(off));
            }
        }
        tables.push_back(SfntTable{font_tag("loca"), std::move(loca_bytes)});
    }

    if (tables.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    // tag 重复检查。
    {
        std::vector<std::uint32_t> seen;
        seen.reserve(tables.size());
        for (const SfntTable& t : tables) {
            seen.push_back(t.tag);
        }
        std::sort(seen.begin(), seen.end());
        if (std::adjacent_find(seen.begin(), seen.end()) != seen.end()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
    }
    return write_sfnt(static_cast<std::uint32_t>(flavor) & 0xFFFFFFFFu, tables);
}

}  // namespace termchart::font::transform
