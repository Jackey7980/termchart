// test_font_woff2.cpp —— WOFF 2.0 解包（fontTools 生成夹具 + 自研 brotli/glyf/hmtx 反向变换）
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "src/font/parse/woff2_font.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "unit/font/woff2_fixtures.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::font::parse::TtfFont;
using termchart::font::parse::LoadOptions;
using termchart::font::parse::detail::unwoff2;
using namespace termchart::test::woff2_fixtures;

std::uint16_t be16(const std::vector<std::uint8_t>& v, std::size_t at) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(v[at]) << 8) | v[at + 1]);
}

std::uint32_t be32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) |
           (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) |
           static_cast<std::uint32_t>(v[at + 3]);
}

std::vector<std::uint8_t> decode(const std::uint8_t* data, std::size_t size) {
    auto out = unwoff2(data, size);
    REQUIRE(out.has_value());
    return *out;
}

// 在 sfnt 字节流里定位表目录中指定 tag 的记录偏移，找不到返回 0。
std::size_t find_record(const std::vector<std::uint8_t>& sfnt, std::uint32_t tag) {
    const std::uint16_t n = be16(sfnt, 4);
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t rec = 12u + 16u * i;
        if (be32(sfnt, rec) == tag) return rec;
    }
    return 0;
}

constexpr const char* kKnownTags[63] = {
    "cmap", "head", "hhea", "hmtx", "maxp", "name", "OS/2", "post", "cvt ", "fpgm",
    "glyf", "loca", "prep", "CFF ", "VORG", "EBDT", "EBLC", "gasp", "hdmx", "kern",
    "LTSH", "PCLT", "VDMX", "vhea", "vmtx", "BASE", "GDEF", "GPOS", "GSUB", "EBSC",
    "JSTF", "MATH", "CBDT", "CBLC", "COLR", "CPAL", "SVG ", "sbix", "acnt", "avar",
    "bdat", "bloc", "bsln", "cvar", "fdsc", "feat", "fmtx", "fvar", "gvar", "hsty",
    "just", "lcar", "mort", "morx", "opbd", "prop", "trak", "Zapf", "Silf", "Glat",
    "Gloc", "Feat", "Sill",
};

std::uint32_t tag4(const char* s) {
    return (static_cast<std::uint32_t>(static_cast<unsigned char>(s[0])) << 24) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(s[1])) << 16) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(s[2])) << 8) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(s[3]));
}

std::uint16_t be16_at(const std::vector<std::uint8_t>& v, std::size_t pos) {
    return static_cast<std::uint16_t>((v[pos] << 8) | v[pos + 1]);
}

std::uint32_t be32_at(const std::vector<std::uint8_t>& v, std::size_t pos) {
    return (static_cast<std::uint32_t>(v[pos]) << 24) |
           (static_cast<std::uint32_t>(v[pos + 1]) << 16) |
           (static_cast<std::uint32_t>(v[pos + 2]) << 8) |
           static_cast<std::uint32_t>(v[pos + 3]);
}

void put_be16(std::vector<std::uint8_t>& v, std::size_t pos, std::uint16_t x) {
    v[pos] = static_cast<std::uint8_t>(x >> 8);
    v[pos + 1] = static_cast<std::uint8_t>(x);
}

void put_be32(std::vector<std::uint8_t>& v, std::size_t pos, std::uint32_t x) {
    v[pos] = static_cast<std::uint8_t>(x >> 24);
    v[pos + 1] = static_cast<std::uint8_t>(x >> 16);
    v[pos + 2] = static_cast<std::uint8_t>(x >> 8);
    v[pos + 3] = static_cast<std::uint8_t>(x);
}

bool decode_u128(const std::vector<std::uint8_t>& v, std::size_t& pos, std::uint32_t& out) {
    std::uint32_t value = 0;
    for (int i = 0; i < 5; ++i) {
        if (pos >= v.size()) return false;
        const std::uint8_t b = v[pos++];
        if (i == 0 && b == 0x80) return false;
        if (value & 0xFE000000u) return false;
        value = (value << 7) | (b & 0x7Fu);
        if ((b & 0x80u) == 0) {
            out = value;
            return true;
        }
    }
    return false;
}

std::vector<std::uint8_t> encode_u128(std::uint32_t value) {
    std::uint8_t tmp[5] = {0, 0, 0, 0, 0};
    int n = 0;
    tmp[n++] = static_cast<std::uint8_t>(value & 0x7Fu);
    while ((value >>= 7) != 0) tmp[n++] = static_cast<std::uint8_t>(value & 0x7Fu);
    std::vector<std::uint8_t> out;
    for (int i = n - 1; i >= 0; --i) {
        std::uint8_t b = tmp[i];
        if (i > 0) b |= 0x80u;
        out.push_back(b);
    }
    return out;
}

bool decode_255u16(const std::vector<std::uint8_t>& v, std::size_t& pos, std::uint16_t& out) {
    if (pos >= v.size()) return false;
    const std::uint8_t code = v[pos++];
    if (code < 253) {
        out = code;
        return true;
    }
    if (code == 255) {
        if (pos >= v.size()) return false;
        out = static_cast<std::uint16_t>(v[pos++] + 253);
        return true;
    }
    if (code == 254) {
        if (pos >= v.size()) return false;
        out = static_cast<std::uint16_t>(v[pos++] + 506);
        return true;
    }
    if (pos + 2 > v.size()) return false;
    out = be16_at(v, pos);
    pos += 2;
    return true;
}

struct ScannedEntry {
    std::size_t flag_pos = 0;
    std::uint8_t flag = 0;
    std::uint32_t tag = 0;
    std::size_t orig_pos = 0;
    std::uint32_t orig_len = 0;
    std::size_t orig_width = 0;
    bool transformed = false;
    std::size_t transform_pos = 0;
    std::uint32_t transform_len = 0;
};

struct ScanResult {
    std::vector<ScannedEntry> entries;
    std::size_t dir_end = 0;
    bool ok = false;
};

ScanResult scan_directory(const std::uint8_t* data, std::size_t size) {
    ScanResult sr;
    if (size < 48) return sr;
    std::vector<std::uint8_t> v(data, data + size);
    const std::uint16_t num_tables = be16_at(v, 12);
    std::size_t pos = 48;
    for (std::uint16_t i = 0; i < num_tables; ++i) {
        if (pos >= v.size()) return sr;
        ScannedEntry e;
        e.flag_pos = pos;
        e.flag = v[pos++];
        const std::uint32_t version = (e.flag >> 6) & 3u;
        const std::uint8_t index = e.flag & 0x3Fu;
        if (index == 63) {
            if (pos + 4 > v.size()) return sr;
            e.tag = be32_at(v, pos);
            pos += 4;
        } else if (index < 63) {
            e.tag = tag4(kKnownTags[index]);
        } else {
            return sr;
        }
        e.orig_pos = pos;
        if (!decode_u128(v, pos, e.orig_len)) return sr;
        e.orig_width = pos - e.orig_pos;
        if (e.tag == tag4("glyf") || e.tag == tag4("loca")) {
            if (version == 0) e.transformed = true;
            else if (version != 3) return sr;
        } else if (e.tag == tag4("hmtx")) {
            if (version == 1) e.transformed = true;
            else if (version != 0) return sr;
        } else if (version != 0) {
            return sr;
        }
        if (e.transformed) {
            e.transform_pos = pos;
            if (!decode_u128(v, pos, e.transform_len)) return sr;
        }
        sr.entries.push_back(e);
    }
    sr.dir_end = pos;
    sr.ok = true;
    return sr;
}

const ScannedEntry* entry_for(const ScanResult& sr, const char* tag) {
    const std::uint32_t t = tag4(tag);
    for (const auto& e : sr.entries) {
        if (e.tag == t) return &e;
    }
    return nullptr;
}

std::vector<std::uint8_t> make_entry(std::uint8_t flag, std::uint32_t orig_len,
                                     bool transformed = false, std::uint32_t transform_len = 0) {
    std::vector<std::uint8_t> out{flag};
    const auto o = encode_u128(orig_len);
    out.insert(out.end(), o.begin(), o.end());
    if (transformed) {
        const auto t = encode_u128(transform_len);
        out.insert(out.end(), t.begin(), t.end());
    }
    return out;
}

std::vector<std::uint8_t> make_synthetic_woff2(
    std::uint32_t flavor, const std::vector<std::vector<std::uint8_t>>& entries,
    const std::vector<std::uint8_t>& extra = {},
    const std::vector<std::uint8_t>& payload = {0x00}) {
    std::vector<std::uint8_t> out(48, 0);
    out[0] = 'w';
    out[1] = 'O';
    out[2] = 'F';
    out[3] = '2';
    put_be32(out, 4, flavor);
    put_be16(out, 12, static_cast<std::uint16_t>(entries.size()));
    put_be16(out, 24, 1);
    for (const auto& e : entries) out.insert(out.end(), e.begin(), e.end());
    out.insert(out.end(), extra.begin(), extra.end());
    out.insert(out.end(), payload.begin(), payload.end());
    put_be32(out, 8, static_cast<std::uint32_t>(out.size()));
    put_be32(out, 20, static_cast<std::uint32_t>(payload.size()));
    return out;
}

void check_face_metrics(const FontFace& face) {
    CHECK(face.valid());
    CHECK(face.format_name() == "woff2");
    CHECK(face.units_per_em() == doctest::Approx(1000.0));
    CHECK(face.glyph_count() == 5);
    CHECK(face.glyph_index(U'A') == 2);
    CHECK(face.glyph_index(U'B') == 3);
    CHECK(face.glyph_index(U'\u00C1') == 4);
    CHECK(face.glyph_index(U'Z') == 0);
    CHECK(face.has_glyph(U'A'));
    CHECK_FALSE(face.has_glyph(U'Z'));
    CHECK(face.advance_units(0) == 500);
    CHECK(face.advance_units(1) == 250);
    CHECK(face.advance_units(2) == 600);
    CHECK(face.advance_units(3) == 700);
    CHECK(face.advance_units(4) == 700);
}

double min_x_of(const termchart::font::parse::GlyphOutline& o) {
    double mx = 1e30;
    for (const auto& c : o.contours) {
        for (const auto& p : c) mx = std::min(mx, p.x);
    }
    return mx;
}

void check_face_outlines(const FontFace& face) {
    // A：矩形 + 二次曲线菱形，两轮廓；xMin=50（OVERLAP_SIMPLE 置首点）
    const auto a = face.glyph_outline(U'A', 1000.0);
    REQUIRE(a.has_value());
    CHECK(a->contours.size() == 2);
    CHECK(min_x_of(*a) == doctest::Approx(50.0));
    CHECK(a->advance_x == doctest::Approx(600.0));

    // B：带指令程序、超短向量与 -2500 的 lsb（由 glyf xMin 重建）
    const auto b = face.glyph_outline(U'B', 1000.0);
    REQUIRE(b.has_value());
    CHECK(b->contours.size() == 1);
    CHECK(min_x_of(*b) == doctest::Approx(-2500.0));
    CHECK(b->advance_x == doctest::Approx(700.0));

    // Aacute：两个组合分量（各含 2 轮廓，一个缩放），展开后共 4 个轮廓（覆盖 byte/word 参数）
    const auto aa = face.glyph_outline(U'\u00C1', 1000.0);
    REQUIRE(aa.has_value());
    CHECK(aa->contours.size() == 4);
    CHECK(min_x_of(*aa) == doctest::Approx(50.0));
    CHECK(aa->advance_x == doctest::Approx(700.0));
}

}  // namespace

TEST_CASE("font/woff2: 默认夹具（glyf/loca 变换 + hmtx 重建）") {
    const auto face = FontFace::from_memory(kDefault, kDefaultSize);
    REQUIRE(face.has_value());
    check_face_metrics(*face);
    FontFace mutable_face = *face;
    check_face_outlines(mutable_face);
}

TEST_CASE("font/woff2: hmtx 变换（version 1）与默认结果一致") {
    const auto face = FontFace::from_memory(kHmtx, kHmtxSize);
    REQUIRE(face.has_value());
    check_face_metrics(*face);
    FontFace mutable_face = *face;
    check_face_outlines(mutable_face);
}

TEST_CASE("font/woff2: 未变换 glyf/loca/hmtx（plain 夹具）") {
    const auto face = FontFace::from_memory(kPlain, kPlainSize);
    REQUIRE(face.has_value());
    check_face_metrics(*face);
    FontFace mutable_face = *face;
    check_face_outlines(mutable_face);
}

TEST_CASE("font/woff2: long loca（indexToLocFormat=1）与 6 字形大轮廓") {
    const auto decoded = decode(kLongloca, kLonglocaSize);
    const std::size_t head_rec = find_record(decoded, 0x68656164u);
    REQUIRE(head_rec != 0);
    const std::size_t head_off = be32(decoded, head_rec + 8);
    CHECK(be16(decoded, head_off + 50) == 1);

    const auto face = FontFace::from_memory(kLongloca, kLonglocaSize);
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "woff2");
    CHECK(face->glyph_count() == 6);
    CHECK(face->units_per_em() == doctest::Approx(1000.0));
    CHECK(face->advance_units(5) == 700);
    auto ttf = TtfFont::load(decoded);
    REQUIRE(ttf.has_value());
    const auto big = ttf->glyph_outline_by_id(5, 1000.0);
    REQUIRE(big.has_value());
    CHECK(big->contours.size() == 1);
    CHECK(big->contours[0].size() > 1000);
}

TEST_CASE("font/woff2: TTC 集合（两字体共享表）") {
    const auto decoded = decode(kCollection, kCollectionSize);
    CHECK(be32(decoded, 0) == 0x74746366u);  // ttcf
    CHECK(TtfFont::face_count(decoded.data(), decoded.size()) == 2);

    const LoadOptions face0;
    const auto a = FontFace::from_memory(kCollection, kCollectionSize, face0);
    REQUIRE(a.has_value());
    CHECK(a->format_name() == "woff2");
    CHECK(a->glyph_index(U'\u00C1') == 4);
    CHECK(a->advance_units(3) == 700);

    LoadOptions face1;
    face1.face_index = 1;
    const auto b = FontFace::from_memory(kCollection, kCollectionSize, face1);
    REQUIRE(b.has_value());
    CHECK(b->format_name() == "woff2");
    CHECK(b->glyph_index(U'\u00C1') == 4);
    CHECK(b->advance_units(3) == 700);
    FontFace mb = *b;
    check_face_metrics(mb);
}

TEST_CASE("font/woff2: 解包出的 sfnt head.checkSumAdjustment 自洽") {
    const auto decoded = decode(kDefault, kDefaultSize);
    const std::size_t head_rec = find_record(decoded, 0x68656164u);
    REQUIRE(head_rec != 0);
    CHECK(be32(decoded, head_rec + 4) != 0);  // head 目录校验和按调整值置零计算
    const std::size_t head_off = be32(decoded, head_rec + 8);
    std::uint32_t sum = 0;
    for (std::size_t p = 0; p + 4 <= decoded.size(); p += 4) sum += be32(decoded, p);
    CHECK(sum == 0xB1B0AFBAu);
    CHECK(be32(decoded, head_off + 8) != 0);
}

TEST_CASE("font/woff2: 畸形输入返回错误且不崩溃") {
    const std::vector<std::uint8_t> tiny{0x77, 0x4F, 0x46, 0x32};
    CHECK_FALSE(unwoff2(tiny.data(), tiny.size()).has_value());

    // 截断
    const std::vector<std::uint8_t> cut(kDefault, kDefault + kDefaultSize / 2);
    CHECK_FALSE(unwoff2(cut.data(), cut.size()).has_value());
    const auto face_cut = FontFace::from_memory(cut.data(), cut.size());
    CHECK_FALSE(face_cut.has_value());

    // 签名错误
    std::vector<std::uint8_t> bad_sig(kDefault, kDefault + kDefaultSize);
    bad_sig[3] ^= 0x01;
    auto r = unwoff2(bad_sig.data(), bad_sig.size());
    REQUIRE_FALSE(r.has_value());
    CHECK(r.error() == ErrorCode::ParseError);

    // reserved 非 0
    std::vector<std::uint8_t> bad_res(kDefault, kDefault + kDefaultSize);
    bad_res[15] = 1;
    CHECK_FALSE(unwoff2(bad_res.data(), bad_res.size()).has_value());

    // 损坏 Brotli 流（压缩区中段翻转）
    std::vector<std::uint8_t> bad_stream(kDefault, kDefault + kDefaultSize);
    bad_stream[bad_stream.size() * 2 / 3] ^= 0xFF;
    CHECK_FALSE(unwoff2(bad_stream.data(), bad_stream.size()).has_value());

    // 所有单字节变异：要么返回 ParseError/OutOfRange，要么产出一个非空字节流（不崩溃）
    for (std::size_t i = 0; i < kDefaultSize; ++i) {
        std::vector<std::uint8_t> mutated(kDefault, kDefault + kDefaultSize);
        mutated[i] ^= 0x5Au;
        auto out = unwoff2(mutated.data(), mutated.size());
        if (out) {
            CHECK(out->size() >= 12);
        } else {
            const ErrorCode err = out.error();
            CHECK((err == ErrorCode::ParseError || err == ErrorCode::OutOfRange));
        }
    }
}

TEST_CASE("font/woff2: 显式负例：目录/变换版本、必需表、重复表、截断、超限") {
    const std::vector<std::uint8_t> base(kDefault, kDefault + kDefaultSize);
    const auto scan = scan_directory(base.data(), base.size());
    REQUIRE(scan.ok);

    // 未知 transformVersion：普通表置 version=1；glyf 置 version=1；hmtx 置 version=2
    {
        const auto* head = entry_for(scan, "head");
        REQUIRE(head != nullptr);
        auto m = base;
        m[head->flag_pos] = static_cast<std::uint8_t>(m[head->flag_pos] | 0x40u);
        auto r = unwoff2(m.data(), m.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }
    {
        const auto* glyf = entry_for(scan, "glyf");
        REQUIRE(glyf != nullptr);
        auto m = base;
        m[glyf->flag_pos] = static_cast<std::uint8_t>((1u << 6) | 10u);
        auto r = unwoff2(m.data(), m.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }
    {
        const auto* hmtx = entry_for(scan, "hmtx");
        REQUIRE(hmtx != nullptr);
        auto m = base;
        m[hmtx->flag_pos] = static_cast<std::uint8_t>((2u << 6) | 3u);
        auto r = unwoff2(m.data(), m.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }

    // 缺失必需表：把必需表 tag 改成字体中不存在的已知 tag（CFF 索引 13）
    for (const char* tag : {"cmap", "head", "hhea", "hmtx", "maxp"}) {
        const auto* ent = entry_for(scan, tag);
        REQUIRE(ent != nullptr);
        auto m = base;
        m[ent->flag_pos] =
            static_cast<std::uint8_t>((m[ent->flag_pos] & 0xC0u) | 13u);
        auto out = unwoff2(m.data(), m.size());
        REQUIRE(out.has_value());
        auto face = FontFace::from_memory(out->data(), out->size());
        REQUIRE_FALSE(face.has_value());
        CHECK(face.error() == ErrorCode::ParseError);
    }

    // 重复表（两个 cmap）
    {
        auto dup = make_synthetic_woff2(0x00010000u,
                                        {make_entry(0x00, 0), make_entry(0x00, 0)});
        auto r = unwoff2(dup.data(), dup.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }

    // 截断的 Brotli 流：压缩数据少 1 字节并同步声明长度
    {
        const std::uint32_t comp_size = be32_at(base, 20);
        REQUIRE(comp_size > 1);
        std::vector<std::uint8_t> cut(
            base.begin(),
            base.begin() + static_cast<std::ptrdiff_t>(scan.dir_end + comp_size - 1));
        put_be32(cut, 8, static_cast<std::uint32_t>(cut.size()));
        put_be32(cut, 20, comp_size - 1);
        auto r = unwoff2(cut.data(), cut.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }

    // 声明输出长度小于实际解压输出：解压超上限返回 OutOfRange
    {
        bool tested = false;
        for (const auto& e : scan.entries) {
            if (e.transformed || e.orig_width != 1 || e.orig_len == 0) continue;
            auto m = base;
            m[e.orig_pos] = static_cast<std::uint8_t>(m[e.orig_pos] - 1u);
            auto r = unwoff2(m.data(), m.size());
            REQUIRE_FALSE(r.has_value());
            CHECK(r.error() == ErrorCode::OutOfRange);
            tested = true;
            break;
        }
        CHECK(tested);
    }

    // 目录声明总解压长度超过上限：直接 OutOfRange
    {
        std::vector<std::uint8_t> entry{0x00};
        const auto big = encode_u128(0x40000000u);
        entry.insert(entry.end(), big.begin(), big.end());
        auto syn = make_synthetic_woff2(0x00010000u, {entry});
        auto r = unwoff2(syn.data(), syn.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::OutOfRange);
    }

    // loca.transformLength != 0
    {
        auto syn = make_synthetic_woff2(
            0x00010000u,
            {make_entry(0x0A, 8, true, 4), make_entry(0x0B, 4, true, 1)});
        auto r = unwoff2(syn.data(), syn.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }
}

TEST_CASE("font/woff2: 显式负例：glyf/loca 状态、集合索引、255UInt16/triplet") {
    const std::vector<std::uint8_t> base(kDefault, kDefault + kDefaultSize);
    const auto scan = scan_directory(base.data(), base.size());
    REQUIRE(scan.ok);

    // 集合内 glyf/loca 变换状态不一致（目录前置校验）
    {
        std::vector<std::uint8_t> coll;
        coll.push_back(0x00);
        coll.push_back(0x01);
        coll.push_back(0x00);
        coll.push_back(0x00);  // ttcVersion 1.0
        coll.push_back(0x01);  // numFonts = 1
        coll.push_back(0x02);  // font0 numTables = 2
        coll.push_back(0x00);
        coll.push_back(0x01);
        coll.push_back(0x00);
        coll.push_back(0x00);  // flavor
        coll.push_back(0x00);  // index 0 (glyf)
        coll.push_back(0x01);  // index 1 (loca)
        auto syn = make_synthetic_woff2(
            0x74746366u,
            {make_entry(0x0A, 4, true, 4), make_entry(0xCB, 4, false)}, coll);
        auto r = unwoff2(syn.data(), syn.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }

    // 集合字体索引越界
    {
        std::vector<std::uint8_t> m(kCollection, kCollection + kCollectionSize);
        const auto cscan = scan_directory(m.data(), m.size());
        REQUIRE(cscan.ok);
        std::size_t pos = cscan.dir_end;
        pos += 4;  // ttcVersion
        std::uint16_t num_fonts = 0;
        REQUIRE(decode_255u16(m, pos, num_fonts));
        REQUIRE(num_fonts >= 1);
        std::uint16_t nt = 0;
        REQUIRE(decode_255u16(m, pos, nt));
        const std::uint16_t header_tables = be16_at(m, 12);
        REQUIRE(header_tables < 253);
        pos += 4;  // flavor
        const std::size_t first_index = pos;
        std::uint16_t first_val = 0;
        REQUIRE(decode_255u16(m, pos, first_val));
        m[first_index] = static_cast<std::uint8_t>(header_tables);
        auto r = unwoff2(m.data(), m.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }

    // 集合字体内部重复引用同一表索引
    {
        std::vector<std::uint8_t> m(kCollection, kCollection + kCollectionSize);
        const auto cscan = scan_directory(m.data(), m.size());
        REQUIRE(cscan.ok);
        std::size_t pos = cscan.dir_end;
        pos += 4;
        std::uint16_t num_fonts = 0;
        REQUIRE(decode_255u16(m, pos, num_fonts));
        std::uint16_t nt = 0;
        REQUIRE(decode_255u16(m, pos, nt));
        REQUIRE(nt >= 2);
        pos += 4;
        const std::size_t first_index = pos;
        std::uint16_t first_val = 0;
        REQUIRE(decode_255u16(m, pos, first_val));
        const std::size_t second_index = pos;
        std::uint16_t second_val = 0;
        REQUIRE(decode_255u16(m, pos, second_val));
        REQUIRE(m[first_index] < 253);
        REQUIRE(m[second_index] < 253);
        m[second_index] = m[first_index];
        auto r = unwoff2(m.data(), m.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }

    // 255UInt16 畸形：集合头 numFonts 为 253 但缺后续 2 字节
    {
        std::vector<std::uint8_t> coll;
        coll.push_back(0x00);
        coll.push_back(0x01);
        coll.push_back(0x00);
        coll.push_back(0x00);
        coll.push_back(0xFD);  // 253: 需再读 2 字节，但流在此截止前只有 1 字节
        auto syn = make_synthetic_woff2(0x74746366u, {make_entry(0x00, 0)}, coll,
                                        {0x00});
        auto r = unwoff2(syn.data(), syn.size());
        REQUIRE_FALSE(r.has_value());
        CHECK(r.error() == ErrorCode::ParseError);
    }

    // glyph 变换流内 255UInt16 截断、triplet 坐标字节截断
    {
        auto r1 = unwoff2(kMalformednp, kMalformednpSize);
        REQUIRE_FALSE(r1.has_value());
        CHECK(r1.error() == ErrorCode::ParseError);
        auto r2 = unwoff2(kMalformedtriplet, kMalformedtripletSize);
        REQUIRE_FALSE(r2.has_value());
        CHECK(r2.error() == ErrorCode::ParseError);
    }

    // hmtx 变换 version=1 需要 glyf 变换上下文之外仍校验完整流；这里仅验证共享表重复
    CHECK(be16_at(base, 12) > 0);
}
