// Type 1（PFA/PFB）、CID-keyed Type 1、Type 42 后端测试：全部程序合成最小字体。
#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "src/font/parse/type1_font.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::font::parse::GlyphOutline;
using termchart::font::parse::GlyphBitmap;
using termchart::font::parse::detail::Type1Backend;
using termchart::font::parse::detail::extract_type42_sfnts;
using Bytes = std::vector<std::uint8_t>;

void put_ascii(Bytes& out, const std::string& s) {
    out.insert(out.end(), s.begin(), s.end());
}

void put_bytes(Bytes& out, const std::vector<std::uint8_t>& b) {
    out.insert(out.end(), b.begin(), b.end());
}

// Type 1 流密码：加密/解密都用密文字节更新密钥。
Bytes t1_encrypt(const Bytes& plain, std::uint16_t seed) {
    Bytes out;
    out.reserve(plain.size());
    std::uint32_t r = seed;
    for (std::uint8_t p : plain) {
        const std::uint8_t c = static_cast<std::uint8_t>(p ^ (r >> 8));
        out.push_back(c);
        r = ((static_cast<std::uint32_t>(c) + r) * 52845u + 22719u) & 0xFFFFu;
    }
    return out;
}

Bytes hex_encode(const Bytes& in) {
    static const char kHex[] = "0123456789abcdef";
    Bytes out;
    out.reserve(in.size() * 2);
    for (std::uint8_t b : in) {
        out.push_back(static_cast<std::uint8_t>(kHex[b >> 4]));
        out.push_back(static_cast<std::uint8_t>(kHex[b & 0x0F]));
    }
    return out;
}

// CharString 数字编码（Type 1 / Type 2 通用）。
Bytes cs_number(int n) {
    Bytes out;
    if (n >= -107 && n <= 107) {
        out.push_back(static_cast<std::uint8_t>(n + 139));
    } else if (n >= 108 && n <= 1131) {
        const int m = n - 108;
        out.push_back(static_cast<std::uint8_t>(247 + (m >> 8)));
        out.push_back(static_cast<std::uint8_t>(m & 0xFF));
    } else if (n >= -1131 && n <= -108) {
        const int m = -n - 108;
        out.push_back(static_cast<std::uint8_t>(251 + (m >> 8)));
        out.push_back(static_cast<std::uint8_t>(m & 0xFF));
    } else {
        out.push_back(255);
        const std::uint32_t u = static_cast<std::uint32_t>(n);
        out.push_back(static_cast<std::uint8_t>((u >> 24) & 0xFF));
        out.push_back(static_cast<std::uint8_t>((u >> 16) & 0xFF));
        out.push_back(static_cast<std::uint8_t>((u >> 8) & 0xFF));
        out.push_back(static_cast<std::uint8_t>(u & 0xFF));
    }
    return out;
}

void cs_num(Bytes& cs, int n) { put_bytes(cs, cs_number(n)); }
void cs_op(Bytes& cs, std::uint8_t op) { cs.push_back(op); }
void cs_esc(Bytes& cs, std::uint8_t sub) {
    cs.push_back(12);
    cs.push_back(sub);
}

// CharString 加密：lenIV 前缀随机字节 + 明文，整体以 seed 4330 加密。
Bytes cs_encrypt(const Bytes& plain, int len_iv) {
    Bytes buf;
    const std::size_t prefix = len_iv > 0 ? static_cast<std::size_t>(len_iv) : 0;
    for (std::size_t i = 0; i < prefix; ++i) {
        buf.push_back(static_cast<std::uint8_t>(0x5A + i));
    }
    buf.insert(buf.end(), plain.begin(), plain.end());
    return t1_encrypt(buf, 4330u);
}

// ── 字形程序 ────────────────────────────────────────────────────────────
// 矩形轮廓：hsbw sbx wx；相对画 (w,0),(0,h),(-w,0),(0,-h)，起点在 (sbx,0)。
Bytes cs_box(int sbx, int wx, int w, int h) {
    Bytes cs;
    cs_num(cs, sbx);
    cs_num(cs, wx);
    cs_op(cs, 13);  // hsbw
    cs_num(cs, w);
    cs_num(cs, 0);
    cs_op(cs, 5);  // rlineto
    cs_num(cs, 0);
    cs_num(cs, h);
    cs_op(cs, 5);
    cs_num(cs, -w);
    cs_num(cs, 0);
    cs_op(cs, 5);
    cs_num(cs, 0);
    cs_num(cs, -h);
    cs_op(cs, 5);
    cs_op(cs, 14);  // endchar
    return cs;
}

struct GlyphDef {
    std::string name;
    Bytes plain;
};

struct FontSpec {
    std::string name{"TestSans"};
    int len_iv{4};
    std::vector<GlyphDef> glyphs;
    std::vector<std::pair<int, Bytes>> subrs;  // 序号 + 明文
    std::vector<int> fd_select;                // 非空则写 /FDSelect，并按 FDArray 数量写私有字典
    std::string encoding_line{"/Encoding StandardEncoding def\n"};
    std::string extra_ascii;  // CIDFontName / CIDFontType 等
};

struct BuiltFont {
    Bytes pfa;          // %! 开头，eexec 十六进制
    Bytes pfb;          // 二进制分段容器
    Bytes plain_eexec;  // eexec 解密后的明文（不含 4 字节前缀）
};

Bytes glyph_or_raw(const FontSpec& spec, const Bytes& plain) {
    return spec.len_iv < 0 ? plain : cs_encrypt(plain, spec.len_iv);
}

BuiltFont build_font(const FontSpec& spec) {
    std::string ascii;
    ascii += "%!PS-AdobeFont-1.0: " + spec.name + " 1.0\n";
    ascii += "/FontName /" + spec.name + " def\n";
    ascii += "/FontType 1 def\n";
    ascii += "/FontMatrix [0.001 0 0 0.001 0 0] def\n";
    ascii += "/FontBBox [-100 -200 1100 800] def\n";
    ascii += spec.encoding_line;
    ascii += spec.extra_ascii;

    std::string body;
    if (!spec.fd_select.empty()) {
        const std::size_t n_fd =
            static_cast<std::size_t>(*std::max_element(spec.fd_select.begin(), spec.fd_select.end())) + 1;
        body += "dup /FDArray " + std::to_string(n_fd) + " array\n";
        for (std::size_t i = 0; i < n_fd; ++i) {
            body += "dup " + std::to_string(i) + " << /Private 8 dict dup begin\n";
            body += "/lenIV " + std::to_string(spec.len_iv) + " def\n";
            body += "/Subrs 0 array\nend >> put\n";
        }
        body += "def\n/FDSelect [";
        for (std::size_t i = 0; i < spec.fd_select.size(); ++i) {
            if (i != 0) body += ' ';
            body += std::to_string(spec.fd_select[i]);
        }
        body += "] def\n";
    } else {
        body += "dup /Private 8 dict dup begin\n";
        body += "/lenIV " + std::to_string(spec.len_iv) + " def\n";
        body += "/Subrs " + std::to_string(spec.subrs.size()) + " array\n";
        for (const auto& s : spec.subrs) {
            const Bytes raw = glyph_or_raw(spec, s.second);
            body += "dup " + std::to_string(s.first) + " " + std::to_string(raw.size()) + " RD ";
            body.append(reinterpret_cast<const char*>(raw.data()), raw.size());
            body += " NP\n";
        }
        body += "readonly def\nend\nreadonly put\nnoaccess put\n";
    }
    body += "dup /CharStrings " + std::to_string(spec.glyphs.size()) + " dict dup begin\n";
    for (const GlyphDef& g : spec.glyphs) {
        const Bytes raw = glyph_or_raw(spec, g.plain);
        body += "/" + g.name + " " + std::to_string(raw.size()) + " RD ";
        body.append(reinterpret_cast<const char*>(raw.data()), raw.size());
        body += " ND\n";
    }
    body += "end\nreadonly put\nnoaccess put\n";

    // PFA：ASCII 头 + eexec <十六进制> + cleartomark
    Bytes pfa;
    put_ascii(pfa, ascii);
    put_ascii(pfa, "currentfile eexec\n");
    Bytes plain_eexec;
    plain_eexec.push_back(0x11);
    plain_eexec.push_back(0x22);
    plain_eexec.push_back(0x33);
    plain_eexec.push_back(0x44);
    for (char c : body) plain_eexec.push_back(static_cast<std::uint8_t>(c));
    const Bytes cipher = t1_encrypt(plain_eexec, 55665u);
    put_bytes(pfa, hex_encode(cipher));
    put_ascii(pfa, "\ncleartomark\n");

    // PFB：0x80 0x01 ASCII 段 + 0x80 0x02 二进制段 + 0x80 0x03 结束段
    Bytes pfb;
    auto seg = [&](std::uint8_t type, const Bytes& payload) {
        pfb.push_back(0x80);
        pfb.push_back(type);
        const std::size_t n = payload.size();
        pfb.push_back(static_cast<std::uint8_t>(n & 0xFF));
        pfb.push_back(static_cast<std::uint8_t>((n >> 8) & 0xFF));
        pfb.push_back(static_cast<std::uint8_t>((n >> 16) & 0xFF));
        pfb.push_back(static_cast<std::uint8_t>((n >> 24) & 0xFF));
        put_bytes(pfb, payload);
    };
    Bytes ascii_seg;
    put_ascii(ascii_seg, ascii);
    put_ascii(ascii_seg, "currentfile eexec\n");
    seg(1, ascii_seg);
    seg(2, cipher);
    seg(3, {});

    return BuiltFont{std::move(pfa), std::move(pfb), std::move(plain_eexec)};
}

FontSpec base_spec() {
    FontSpec spec;
    spec.glyphs.push_back({".notdef", cs_box(0, 500, 400, 600)});
    spec.glyphs.push_back({"A", cs_box(50, 600, 100, 700)});
    return spec;
}

double outline_min(const std::vector<std::vector<termchart::Point>>& cs, bool x, bool want_max) {
    double v = want_max ? -1e30 : 1e30;
    for (const auto& c : cs) {
        for (const auto& p : c) {
            const double t = x ? p.x : p.y;
            v = want_max ? std::max(v, t) : std::min(v, t);
        }
    }
    return v;
}

}  // namespace

TEST_CASE("font/type1: PFA（十六进制 eexec + 加密 CharString）") {
    const BuiltFont built = build_font(base_spec());
    auto face_r = FontFace::from_memory(built.pfa.data(), built.pfa.size());
    REQUIRE(face_r.has_value());
    const FontFace& face = *face_r;
    CHECK(face.format_name() == "type1");
    CHECK(face.units_per_em() == doctest::Approx(1000.0));
    CHECK(face.glyph_count() == 2);
    CHECK(face.glyph_index(U'A') == 1);
    CHECK(face.glyph_index(U'Z') == 0);
    CHECK(face.advance_units(1) == 600);
    CHECK_FALSE(face.ttf().valid());

    const auto metrics = face.metrics(16.0);
    CHECK(metrics.ascent == doctest::Approx(12.8));
    CHECK(metrics.descent == doctest::Approx(-3.2));

    auto outline_r = face.glyph_outline(U'A', 1000.0);
    REQUIRE(outline_r.has_value());
    const GlyphOutline& ol = *outline_r;
    CHECK(ol.advance_x == doctest::Approx(600.0));
    REQUIRE(!ol.contours.empty());
    // 矩形 (50,0)-(150,700)，y 轴翻转后 y ∈ [-700, 0]
    CHECK(outline_min(ol.contours, true, false) == doctest::Approx(50.0));
    CHECK(outline_min(ol.contours, true, true) == doctest::Approx(150.0));
    CHECK(outline_min(ol.contours, false, false) == doctest::Approx(-700.0));
    CHECK(outline_min(ol.contours, false, true) == doctest::Approx(0.0));

    auto bmp_r = face.glyph(U'A', 16.0);
    REQUIRE(bmp_r.has_value());
    const GlyphBitmap& bmp = *bmp_r;
    CHECK(bmp.advance_x == doctest::Approx(9.6));
    CHECK(bmp.bitmap.width() > 0);
    CHECK(bmp.bitmap.height() > 0);
}

TEST_CASE("font/type1: PFB 分段容器与 PFA 结果一致") {
    const BuiltFont built = build_font(base_spec());
    auto pfa = FontFace::from_memory(built.pfa.data(), built.pfa.size());
    auto pfb = FontFace::from_memory(built.pfb.data(), built.pfb.size());
    REQUIRE(pfa.has_value());
    REQUIRE(pfb.has_value());
    CHECK(pfb->format_name() == "type1");
    CHECK(pfb->glyph_index(U'A') == 1);
    CHECK(pfb->advance_units(1) == 600);

    auto a = pfa->glyph_outline(U'A', 1000.0);
    auto b = pfb->glyph_outline(U'A', 1000.0);
    REQUIRE(a.has_value());
    REQUIRE(b.has_value());
    CHECK(a->advance_x == doctest::Approx(b->advance_x));
    REQUIRE(a->contours.size() == b->contours.size());
}

TEST_CASE("font/type1: Subrs + callsubr（直接下标，无 Type 2 偏置）") {
    FontSpec spec = base_spec();
    // subr 0：画矩形剩余三条边（进入时当前点已在 (150,0)）
    Bytes sub;
    cs_num(sub, 0);
    cs_num(sub, 700);
    cs_op(sub, 5);
    cs_num(sub, -100);
    cs_num(sub, 0);
    cs_op(sub, 5);
    cs_num(sub, 0);
    cs_num(sub, -700);
    cs_op(sub, 5);
    cs_op(sub, 11);  // return
    spec.subrs.push_back({0, sub});
    Bytes a;
    cs_num(a, 50);
    cs_num(a, 600);
    cs_op(a, 13);
    cs_num(a, 100);
    cs_num(a, 0);
    cs_op(a, 5);
    cs_num(a, 0);
    cs_op(a, 10);  // callsubr 0
    cs_op(a, 14);
    spec.glyphs[1].plain = a;

    const BuiltFont built = build_font(spec);
    auto face_r = FontFace::from_memory(built.pfa.data(), built.pfa.size());
    REQUIRE(face_r.has_value());
    auto ol = face_r->glyph_outline(U'A', 1000.0);
    REQUIRE(ol.has_value());
    CHECK(outline_min(ol->contours, true, true) == doctest::Approx(150.0));
    CHECK(outline_min(ol->contours, false, false) == doctest::Approx(-700.0));
}

TEST_CASE("font/type1: lenIV=-1 未加密 CharString 与 seac 复合字形") {
    FontSpec spec;
    spec.len_iv = -1;
    spec.glyphs.push_back({".notdef", cs_box(0, 500, 400, 600)});
    spec.glyphs.push_back({"A", cs_box(50, 600, 100, 700)});
    Bytes acute;
    cs_num(acute, 0);
    cs_num(acute, 0);
    cs_op(acute, 13);
    cs_num(acute, 50);
    cs_num(acute, 0);
    cs_op(acute, 21);  // rmoveto
    cs_num(acute, 100);
    cs_num(acute, 0);
    cs_op(acute, 5);
    cs_num(acute, 0);
    cs_num(acute, 100);
    cs_op(acute, 5);
    cs_num(acute, -100);
    cs_num(acute, 0);
    cs_op(acute, 5);
    cs_num(acute, 0);
    cs_num(acute, -100);
    cs_op(acute, 5);
    cs_op(acute, 14);
    spec.glyphs.push_back({"acute", acute});
    // asb=0 adx=200 ady=500 bchar=65('A') achar=194('acute') seac
    Bytes comp;
    cs_num(comp, 0);
    cs_num(comp, 600);
    cs_op(comp, 13);
    cs_num(comp, 0);
    cs_num(comp, 200);
    cs_num(comp, 500);
    cs_num(comp, 65);
    cs_num(comp, 194);
    cs_esc(comp, 6);
    cs_op(comp, 14);
    spec.glyphs.push_back({"Aacute", comp});

    const BuiltFont built = build_font(spec);
    Type1Backend backend(built.pfa.data(), built.pfa.size());
    REQUIRE(backend.valid());
    CHECK(backend.family_name() == "TestSans");

    // gid 3 = Aacute（StandardEncoding 无此码位，直接按 gid 取）
    auto ol_r = backend.glyph_outline_id(3, 1000.0);
    REQUIRE(ol_r.has_value());
    const GlyphOutline& ol = *ol_r;
    CHECK(ol.advance_x == doctest::Approx(600.0));
    CHECK(ol.contours.size() == 2);
    CHECK(outline_min(ol.contours, true, false) == doctest::Approx(50.0));
    CHECK(outline_min(ol.contours, true, true) == doctest::Approx(350.0));
    CHECK(outline_min(ol.contours, false, false) == doctest::Approx(-700.0));
    CHECK(outline_min(ol.contours, false, true) == doctest::Approx(0.0));
    // acute 组件平移后 y ∈ [-600, -500]
    double accent_top = -1e30;
    for (const auto& c : ol.contours) {
        for (const auto& p : c) accent_top = std::max(accent_top, p.y);
    }
    CHECK(accent_top == doctest::Approx(0.0));
}

TEST_CASE("font/type1: 自定义 Encoding 数组与 CID-keyed Type 1") {
    FontSpec spec;
    spec.name = "CIDTest";
    spec.extra_ascii = "/CIDFontName /CIDTest def\n/CIDFontType 0 def\n";
    spec.glyphs.push_back({".notdef", cs_box(0, 500, 400, 600)});
    spec.glyphs.push_back({"cid00001", cs_box(10, 700, 200, 500)});
    spec.glyphs.push_back({"cid00002", cs_box(20, 800, 300, 400)});
    spec.fd_select = {0, 1, 1};
    const BuiltFont built = build_font(spec);
    auto face_r = FontFace::from_memory(built.pfa.data(), built.pfa.size());
    REQUIRE(face_r.has_value());
    CHECK(face_r->format_name() == "type1-cid");
    CHECK(face_r->glyph_index(1) == 1);
    CHECK(face_r->glyph_index(2) == 2);
    CHECK(face_r->advance_units(1) == 700);
    CHECK(face_r->advance_units(2) == 800);
    auto ol = face_r->glyph_outline(2, 1000.0);
    REQUIRE(ol.has_value());
    CHECK(ol->advance_x == doctest::Approx(800.0));
    CHECK(outline_min(ol->contours, true, true) == doctest::Approx(320.0));
}

TEST_CASE("font/type1: FDSelect 长度不匹配 → ParseError") {
    FontSpec spec;
    spec.name = "CIDTest";
    spec.extra_ascii = "/CIDFontName /CIDTest def\n/CIDFontType 0 def\n";
    spec.glyphs.push_back({".notdef", cs_box(0, 500, 400, 600)});
    spec.glyphs.push_back({"cid00001", cs_box(10, 700, 200, 500)});
    spec.fd_select = {0, 1, 1};  // 3 项但只有 2 个字形
    const BuiltFont built = build_font(spec);
    auto face_r = FontFace::from_memory(built.pfa.data(), built.pfa.size());
    REQUIRE_FALSE(face_r.has_value());
    CHECK(face_r.error() == ErrorCode::ParseError);
}

TEST_CASE("font/type1: 解释器错误（callothersubr/越界/递归/未知操作码）") {
    auto make_face = [](std::vector<GlyphDef> glyphs) {
        FontSpec spec;
        spec.glyphs = std::move(glyphs);
        const BuiltFont built = build_font(spec);
        return FontFace::from_memory(built.pfa.data(), built.pfa.size());
    };

    SUBCASE("callothersubr → Unsupported") {
        Bytes cs;
        cs_num(cs, 0);
        cs_num(cs, 0);
        cs_esc(cs, 16);
        cs_op(cs, 14);
        auto face_r = make_face({{".notdef", cs}});
        REQUIRE(face_r.has_value());
        auto ol = face_r->glyph_outline(U'Z', 1000.0);  // 未映射码点 → gid 0（.notdef）
        REQUIRE_FALSE(ol.has_value());
        CHECK(ol.error() == ErrorCode::Unsupported);
    }
    SUBCASE("子程序越界 → ParseError") {
        Bytes cs;
        cs_num(cs, 5);
        cs_op(cs, 10);
        cs_op(cs, 14);
        auto face_r = make_face({{".notdef", cs}});
        REQUIRE(face_r.has_value());
        auto ol = face_r->glyph_outline(U'Z', 1000.0);  // 未映射码点 → gid 0（.notdef）
        REQUIRE_FALSE(ol.has_value());
        CHECK(ol.error() == ErrorCode::ParseError);
    }
    SUBCASE("子程序自递归 → ParseError") {
        Bytes sub;
        cs_num(sub, 0);
        cs_op(sub, 10);
        cs_op(sub, 11);
        Bytes cs;
        cs_num(cs, 0);
        cs_op(cs, 10);
        cs_op(cs, 14);
        FontSpec spec;
        spec.subrs.push_back({0, sub});
        spec.glyphs.push_back({".notdef", cs});
        const BuiltFont built = build_font(spec);
        auto face_r = FontFace::from_memory(built.pfa.data(), built.pfa.size());
        REQUIRE(face_r.has_value());
        auto ol = face_r->glyph_outline(U'Z', 1000.0);  // 未映射码点 → gid 0（.notdef）
        REQUIRE_FALSE(ol.has_value());
        CHECK(ol.error() == ErrorCode::ParseError);
    }
    SUBCASE("未知转义操作码 → Unsupported") {
        Bytes cs;
        cs_num(cs, 0);
        cs_num(cs, 0);
        cs_esc(cs, 99);
        cs_op(cs, 14);
        auto face_r = make_face({{".notdef", cs}});
        REQUIRE(face_r.has_value());
        auto ol = face_r->glyph_outline(U'Z', 1000.0);  // 未映射码点 → gid 0（.notdef）
        REQUIRE_FALSE(ol.has_value());
        CHECK(ol.error() == ErrorCode::Unsupported);
    }
}

namespace {

// PostScript 字面字符串转义：可打印字符直出，特殊字符反斜杠转义，其余八进制转义。
std::string ps_literal(const Bytes& in) {
    std::string s;
    for (std::uint8_t b : in) {
        if (b == '(' || b == ')' || b == '\\') {
            s.push_back('\\');
            s.push_back(static_cast<char>(b));
        } else if (b >= 0x20 && b <= 0x7E) {
            s.push_back(static_cast<char>(b));
        } else {
            char buf[8];
            std::snprintf(buf, sizeof(buf), "\\%03o", static_cast<unsigned>(b));
            s += buf;
        }
    }
    return s;
}

Bytes build_type42_hex(const Bytes& sfnt) {
    Bytes prog;
    put_ascii(prog, "%!PS-TrueTypeFont-1.0: TestT42 1.0\n");
    put_ascii(prog, "/FontName /TestT42 def\n/FontType 42 def\n");
    put_ascii(prog, "/FontMatrix [0.001 0 0 0.001 0 0] def\n");
    put_ascii(prog, "/FontBBox [0 0 1000 1000] def\n/sfnts [\n");
    const std::size_t chunk = 64;  // 每 64 字节一个十六进制串
    for (std::size_t i = 0; i < sfnt.size(); i += chunk) {
        const std::size_t n = std::min(chunk, sfnt.size() - i);
        std::string hex;
        static const char kHex[] = "0123456789abcdef";
        for (std::size_t k = 0; k < n; ++k) {
            const std::uint8_t b = sfnt[i + k];
            hex.push_back(kHex[b >> 4]);
            hex.push_back(kHex[b & 0x0F]);
        }
        put_ascii(prog, "<" + hex + ">\n");
    }
    put_ascii(prog, "] def\n");
    return prog;
}

Bytes build_type42_literal(const Bytes& sfnt) {
    Bytes prog;
    put_ascii(prog, "%!PS-TrueTypeFont-1.0: TestT42 1.0\n");
    put_ascii(prog, "/FontName /TestT42 def\n/FontType 42 def\n");
    put_ascii(prog, "/sfnts (" + ps_literal(sfnt) + ") def\n");
    return prog;
}

}  // namespace

TEST_CASE("font/type42: /sfnts 十六进制数组与字面字符串均重建 sfnt") {
    const Bytes ttf = termchart::testing::build_font();

    const Bytes hex_prog = build_type42_hex(ttf);
    auto sfnt_hex = extract_type42_sfnts(hex_prog.data(), hex_prog.size());
    REQUIRE(sfnt_hex.has_value());
    CHECK(*sfnt_hex == ttf);

    const Bytes lit_prog = build_type42_literal(ttf);
    auto sfnt_lit = extract_type42_sfnts(lit_prog.data(), lit_prog.size());
    REQUIRE(sfnt_lit.has_value());
    CHECK(*sfnt_lit == ttf);

    // FontFace 分派到 Type 42 后备链（内层真走 TrueType，与直接加载一致）
    auto t42 = FontFace::from_memory(hex_prog.data(), hex_prog.size());
    auto raw = FontFace::from_memory(ttf.data(), ttf.size());
    REQUIRE(t42.has_value());
    REQUIRE(raw.has_value());
    CHECK(t42->format_name() == "type42");
    CHECK(t42->glyph_count() == raw->glyph_count());
    auto ol_t42 = t42->glyph_outline(U'A', 16.0);
    auto ol_raw = raw->glyph_outline(U'A', 16.0);
    REQUIRE(ol_t42.has_value());
    REQUIRE(ol_raw.has_value());
    CHECK(ol_t42->advance_x == doctest::Approx(ol_raw->advance_x));
    REQUIRE(ol_t42->contours.size() == ol_raw->contours.size());
    for (std::size_t i = 0; i < ol_raw->contours.size(); ++i) {
        REQUIRE(ol_t42->contours[i].size() == ol_raw->contours[i].size());
        for (std::size_t k = 0; k < ol_raw->contours[i].size(); ++k) {
            CHECK(ol_t42->contours[i][k].x == doctest::Approx(ol_raw->contours[i][k].x));
            CHECK(ol_t42->contours[i][k].y == doctest::Approx(ol_raw->contours[i][k].y));
        }
    }
}

TEST_CASE("font/type42: /sfnts 缺失 → Unsupported，非法十六进制 → ParseError") {
    const char* no_sfnts = "%!PS-TrueTypeFont\n/FontType 42 def\n/FontName /X def\n";
    auto r1 = extract_type42_sfnts(reinterpret_cast<const std::uint8_t*>(no_sfnts),
                                   std::char_traits<char>::length(no_sfnts));
    REQUIRE_FALSE(r1.has_value());
    CHECK(r1.error() == ErrorCode::Unsupported);

    const char* bad_hex = "%!PS-TrueTypeFont\n/sfnts [<0g>] def\n";
    auto r2 = extract_type42_sfnts(reinterpret_cast<const std::uint8_t*>(bad_hex),
                                   std::char_traits<char>::length(bad_hex));
    REQUIRE_FALSE(r2.has_value());
    CHECK(r2.error() == ErrorCode::ParseError);

    const char* unclosed = "%!PS-TrueTypeFont\n/sfnts [(abc] def\n";
    auto r3 = extract_type42_sfnts(reinterpret_cast<const std::uint8_t*>(unclosed),
                                   std::char_traits<char>::length(unclosed));
    REQUIRE_FALSE(r3.has_value());
    CHECK(r3.error() == ErrorCode::ParseError);
}
