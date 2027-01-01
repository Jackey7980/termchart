// test_font_convert.cpp —— L06 字体写侧：跨格式转换（font_convert）与保留曲线通道
#include <doctest.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "src/font/parse/cff_font.hpp"
#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/ufo_font.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/parse/glyph_curve.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/font_convert.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/woff_writer.hpp"
#include "unit/font/synthetic_font.hpp"
#include "unit/font/transform_fixture.hpp"

namespace {

namespace fs = std::filesystem;
namespace parse = termchart::font::parse;
namespace pd = termchart::font::parse::detail;
namespace transform = termchart::font::transform;

using termchart::ErrorCode;
using transform::ConvertReport;
using transform::ConvertRequest;
using transform::OutlineFormat;
using transform::SfntTable;
using transform::SfntWriteOptions;
using transform::convert_font;
using transform::convert_font_to_ufo;
using transform::convert_ufo_to_sfnt;
using transform::font_tag;
using transform::read_tables;
using transform::write_sfnt;
using termchart::testing::build_font;
using termchart::testing::append_required_tables;

fs::path current_dir() { return fs::current_path(); }

struct TempUfoDir {
    fs::path dir;

    explicit TempUfoDir(const std::string& tag) {
        static int counter = 0;
        ++counter;
        dir = current_dir() / ("termchart_conv_ufo_" + tag + "_" + std::to_string(counter));
        std::error_code ec;
        fs::remove_all(dir, ec);
        fs::create_directories(dir, ec);
    }
    ~TempUfoDir() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
    TempUfoDir(const TempUfoDir&) = delete;
    TempUfoDir& operator=(const TempUfoDir&) = delete;

    void write(const std::string& rel, const std::string& content) const {
        const fs::path p = dir / fs::path(rel);
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        std::ofstream out(p, std::ios::binary | std::ios::trunc);
        out << content;
    }
};

const char* kMeta = R"(<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0">
<dict>
  <key>creator</key><string>termchart-test</string>
  <key>formatVersion</key><integer>3</integer>
</dict>
</plist>
)";

const char* kInfo = R"(<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0">
<dict>
  <key>familyName</key><string>Termchart Convert UFO</string>
  <key>unitsPerEm</key><integer>1000</integer>
  <key>ascender</key><integer>800</integer>
  <key>descender</key><integer>-200</integer>
</dict>
</plist>
)";

const char* kContents = R"(<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0">
<dict>
  <key>A</key><string>A.glif</string>
  <key>Q</key><string>Q.glif</string>
  <key>C</key><string>C.glif</string>
  <key>space</key><string>space.glif</string>
  <key>.notdef</key><string>notdef.glif</string>
</dict>
</plist>
)";

const char* kNotdef = R"(<glyph name=".notdef" format="2"><advance width="500"/></glyph>)";

const char* kA = R"(<glyph name="A" format="2">
  <advance width="600"/>
  <unicode hex="0041"/>
  <outline>
    <contour>
      <point x="200" y="0" type="line"/>
      <point x="400" y="0" type="line"/>
      <point x="400" y="200" type="line"/>
      <point x="200" y="200" type="line"/>
    </contour>
  </outline>
</glyph>)";

const char* kQ = R"(<glyph name="Q" format="2">
  <advance width="500"/>
  <unicode hex="0051"/>
  <outline>
    <contour>
      <point x="100" y="0" type="line"/>
      <point x="200" y="100"/>
      <point x="300" y="0" type="qcurve"/>
    </contour>
  </outline>
</glyph>)";

const char* kC = R"(<glyph name="C" format="2">
  <advance width="300"/>
  <unicode hex="0043"/>
  <outline>
    <contour>
      <point x="0" y="0" type="line"/>
      <point x="0" y="100"/>
      <point x="100" y="100"/>
      <point x="100" y="0" type="curve"/>
    </contour>
  </outline>
</glyph>)";

const char* kSpace = R"(<glyph name="space" format="2">
  <advance width="250"/>
  <unicode hex="0020"/>
</glyph>)";

void build_ufo(const TempUfoDir& t) {
    t.write("metainfo.plist", kMeta);
    t.write("fontinfo.plist", kInfo);
    t.write("glyphs/contents.plist", kContents);
    t.write("glyphs/notdef.glif", kNotdef);
    t.write("glyphs/A.glif", kA);
    t.write("glyphs/Q.glif", kQ);
    t.write("glyphs/C.glif", kC);
    t.write("glyphs/space.glif", kSpace);
}

std::vector<SfntTable> base_tables() {
    const auto font = build_font();
    auto res = read_tables(font.data(), font.size(), 0);
    REQUIRE(res.has_value());
    auto tables = *res;
    append_required_tables(tables);
    return tables;
}

std::vector<std::uint8_t> write_font() {
    auto bytes = write_sfnt(0x00010000u, base_tables());
    REQUIRE(bytes.has_value());
    return *bytes;
}

std::vector<std::uint8_t> make_ttf_with_dsig() {
    auto t = base_tables();
    t.push_back(SfntTable{font_tag("DSIG"), {0, 0, 0, 1, 0, 0, 0, 0}});
    SfntWriteOptions opts;
    opts.drop_dsig = false;
    auto bytes = write_sfnt(0x00010000u, t, opts);
    REQUIRE(bytes.has_value());
    return *bytes;
}

int count_kind(const parse::GlyphCurve& curve, parse::CurveSegmentKind kind) {
    int n = 0;
    for (const auto& contour : curve.contours) {
        for (const auto& seg : contour.segments) {
            if (seg.kind == kind) ++n;
        }
    }
    return n;
}

}  // namespace

TEST_SUITE("font/convert") {

TEST_CASE("TTF→CFF：保留度量与 cmap，丢弃 glyf/loca/DSIG") {
    const auto ttf = make_ttf_with_dsig();
    ConvertRequest req;
    req.target = OutlineFormat::Cff;
    ConvertReport rep;
    auto out = convert_font(ttf.data(), ttf.size(), req, &rep);
    REQUIRE(out.has_value());
    REQUIRE(rep.source_format == "TrueType");
    REQUIRE(rep.target_format == "OpenType-CFF");
    REQUIRE(out->size() >= 4);
    CHECK((*out)[0] == 'O');
    CHECK((*out)[1] == 'T');
    CHECK((*out)[2] == 'T');
    CHECK((*out)[3] == 'O');

    auto tables = read_tables(out->data(), out->size());
    REQUIRE(tables.has_value());
    bool has_cff = false, has_head = false, has_maxp = false, has_glyf = false, has_loca = false;
    for (const auto& t : *tables) {
        if (t.tag == font_tag("CFF ")) has_cff = true;
        if (t.tag == font_tag("head")) has_head = true;
        if (t.tag == font_tag("maxp")) has_maxp = true;
        if (t.tag == font_tag("glyf")) has_glyf = true;
        if (t.tag == font_tag("loca")) has_loca = true;
    }
    CHECK(has_cff);
    CHECK(has_head);
    CHECK(has_maxp);
    CHECK_FALSE(has_glyf);
    CHECK_FALSE(has_loca);

    const auto dropped = [&rep](std::uint32_t tag) {
        return std::find(rep.dropped_tables.begin(), rep.dropped_tables.end(), tag) !=
               rep.dropped_tables.end();
    };
    CHECK(dropped(font_tag("glyf")));
    CHECK(dropped(font_tag("loca")));
    CHECK(dropped(font_tag("DSIG")));

    auto sr = pd::SfntReader::open(out->data(), out->size());
    REQUIRE(sr.has_value());
    CHECK(sr->glyph_count() == 3);
    CHECK(sr->glyph_index(U'A') == 1);
    CHECK(sr->advance_units(1) == 600);
    pd::CffBackend backend(*sr);
    REQUIRE(backend.valid());
    auto curve = backend.outline_curve(1);
    REQUIRE(curve.has_value());
    REQUIRE(curve->contours.size() == 1);
    CHECK(count_kind(*curve, parse::CurveSegmentKind::Line) >= 3);
}

TEST_CASE("CFF→TTF：往返后度量与轮廓保持，近似字形计数") {
    const auto ttf = write_font();
    ConvertRequest to_cff;
    to_cff.target = OutlineFormat::Cff;
    ConvertReport rep;
    auto otto = convert_font(ttf.data(), ttf.size(), to_cff, &rep);
    REQUIRE(otto.has_value());

    ConvertRequest back;
    back.target = OutlineFormat::TrueType;
    auto ttf2 = convert_font(otto->data(), otto->size(), back, &rep);
    REQUIRE(ttf2.has_value());
    REQUIRE(rep.target_format == "TrueType");
    CHECK(rep.approximated_glyphs == 0);

    auto tables = read_tables(ttf2->data(), ttf2->size());
    REQUIRE(tables.has_value());
    bool has_glyf = false, has_loca = false, has_cff = false;
    for (const auto& t : *tables) {
        if (t.tag == font_tag("glyf")) has_glyf = true;
        if (t.tag == font_tag("loca")) has_loca = true;
        if (t.tag == font_tag("CFF ")) has_cff = true;
    }
    CHECK(has_glyf);
    CHECK(has_loca);
    CHECK_FALSE(has_cff);
    CHECK((*ttf2)[0] == 0x00);
    CHECK((*ttf2)[1] == 0x01);
    CHECK((*ttf2)[2] == 0x00);
    CHECK((*ttf2)[3] == 0x00);

    auto loaded = parse::TtfFont::load(*ttf2);
    REQUIRE(loaded.has_value());
    REQUIRE(loaded->valid());
    CHECK(loaded->glyph_count() == 3);
    CHECK(loaded->glyph_index(U'A') == 1);
    CHECK(loaded->advance_units(1) == 600);
    auto curve = loaded->glyph_curve_by_id(1);
    REQUIRE(curve.has_value());
    REQUIRE(curve->contours.size() == 1);
    CHECK(count_kind(*curve, parse::CurveSegmentKind::Line) >= 3);
}

TEST_CASE("Auto / WOFF / WOFF2 / TTC 解包直通与 face_index") {
    const auto ttf = write_font();
    ConvertRequest auto_req;
    ConvertReport rep;
    auto bare = convert_font(ttf.data(), ttf.size(), auto_req, &rep);
    REQUIRE(bare.has_value());
    CHECK(rep.source_format == "TrueType");
    CHECK(rep.target_format == "TrueType");

    auto woff = transform::write_woff(0x00010000u, base_tables());
    REQUIRE(woff.has_value());
    auto woff_out = convert_font(woff->data(), woff->size(), auto_req, &rep);
    REQUIRE(woff_out.has_value());
    CHECK(rep.source_format == "WOFF");
    CHECK(rep.target_format == "TrueType");
    auto sr = pd::SfntReader::open(woff_out->data(), woff_out->size());
    REQUIRE(sr.has_value());
    CHECK(sr->glyph_count() == 3);
    CHECK(sr->glyph_index(U'A') == 1);

    auto woff2 = transform::write_woff2(0x00010000u, base_tables());
    REQUIRE(woff2.has_value());
    auto w2_out = convert_font(woff2->data(), woff2->size(), auto_req, &rep);
    REQUIRE(w2_out.has_value());
    CHECK(rep.source_format == "WOFF2");
    CHECK(rep.target_format == "TrueType");

    ConvertRequest to_cff;
    to_cff.target = OutlineFormat::Cff;
    auto woff_cff = convert_font(woff->data(), woff->size(), to_cff, &rep);
    REQUIRE(woff_cff.has_value());
    CHECK(rep.source_format == "WOFF");
    CHECK(rep.target_format == "OpenType-CFF");
    CHECK((*woff_cff)[0] == 'O');

    std::vector<transform::SfntFace> faces;
    faces.push_back(transform::SfntFace{0x00010000u, base_tables()});
    faces.push_back(transform::SfntFace{0x00010000u, base_tables()});
    auto ttc = transform::write_ttc(faces);
    REQUIRE(ttc.has_value());
    ConvertRequest face1;
    face1.face_index = 1;
    auto ttc_out = convert_font(ttc->data(), ttc->size(), face1, &rep);
    REQUIRE(ttc_out.has_value());
    CHECK(rep.source_format == "TTC");
    CHECK(rep.target_format == "TrueType");

    ConvertRequest bad;
    bad.face_index = 9;
    auto bad_res = convert_font(ttc->data(), ttc->size(), bad, &rep);
    REQUIRE_FALSE(bad_res.has_value());
    CHECK(bad_res.error() == ErrorCode::OutOfRange);
}

TEST_CASE("UFO→sfnt：默认 TrueType，target=Cff 生成 OTTO 并可回切 TrueType") {
    TempUfoDir u("sfnt");
    build_ufo(u);

    ConvertRequest req;
    ConvertReport rep;
    auto tt_bytes = convert_ufo_to_sfnt(u.dir, req, &rep);
    REQUIRE(tt_bytes.has_value());
    CHECK(rep.source_format == "UFO");
    CHECK(rep.target_format == "TrueType");
    CHECK(rep.approximated_glyphs == 1);

    auto loaded = parse::TtfFont::load(*tt_bytes);
    REQUIRE(loaded.has_value());
    REQUIRE(loaded->valid());
    CHECK(loaded->glyph_count() == 5);
    CHECK(loaded->glyph_index(U'A') == 1);
    CHECK(loaded->glyph_index(U'Q') == 2);
    CHECK(loaded->advance_units(1) == 600);
    auto q_curve = loaded->glyph_curve_by_id(2);
    REQUIRE(q_curve.has_value());
    CHECK(count_kind(*q_curve, parse::CurveSegmentKind::Quadratic) >= 1);

    ConvertRequest req_cff;
    req_cff.target = OutlineFormat::Cff;
    auto otto = convert_ufo_to_sfnt(u.dir, req_cff, &rep);
    REQUIRE(otto.has_value());
    CHECK(rep.target_format == "OpenType-CFF");
    CHECK(rep.approximated_glyphs == 0);
    REQUIRE(otto->size() >= 4);
    CHECK((*otto)[0] == 'O');
    CHECK((*otto)[3] == 'O');

    auto sr = pd::SfntReader::open(otto->data(), otto->size());
    REQUIRE(sr.has_value());
    CHECK(sr->glyph_count() == 5);
    CHECK(sr->glyph_index(U'C') == 3);
    CHECK(sr->advance_units(3) == 300);
    pd::CffBackend backend(*sr);
    REQUIRE(backend.valid());
    auto c_curve = backend.outline_curve(3);
    REQUIRE(c_curve.has_value());
    CHECK(count_kind(*c_curve, parse::CurveSegmentKind::Cubic) >= 1);
    auto q_cff = backend.outline_curve(2);
    REQUIRE(q_cff.has_value());
    CHECK(count_kind(*q_cff, parse::CurveSegmentKind::Cubic) >= 1);
    CHECK(count_kind(*q_cff, parse::CurveSegmentKind::Quadratic) == 0);

    ConvertRequest back;
    back.target = OutlineFormat::TrueType;
    auto tt2 = convert_font(otto->data(), otto->size(), back, &rep);
    REQUIRE(tt2.has_value());
    CHECK(rep.target_format == "TrueType");
    CHECK(rep.approximated_glyphs >= 2);
    auto loaded2 = parse::TtfFont::load(*tt2);
    REQUIRE(loaded2.has_value());
    REQUIRE(loaded2->valid());
    CHECK(loaded2->glyph_count() == 5);
    CHECK(loaded2->glyph_index(U'A') == 1);
}

TEST_CASE("sfnt→UFO：写出 glif 目录并可被 UFO 后端回读与回切") {
    const auto ttf = write_font();
    TempUfoDir u("to_ufo");
    ConvertReport rep;
    auto rs = convert_font_to_ufo(ttf.data(), ttf.size(), u.dir, ConvertRequest{}, &rep);
    REQUIRE(rs == ErrorCode::Ok);
    CHECK(rep.source_format == "TrueType");
    CHECK(rep.target_format == "UFO");
    CHECK(fs::exists(u.dir / "metainfo.plist"));
    CHECK(fs::exists(u.dir / "fontinfo.plist"));
    CHECK(fs::exists(u.dir / "glyphs" / "contents.plist"));

    parse::detail::UfoBackend ufo(u.dir);
    REQUIRE(ufo.valid());
    CHECK(ufo.glyph_count() == 3);
    CHECK(ufo.glyph_index(U'A') == 1);
    CHECK(ufo.glyph_index(U' ') == 2);
    CHECK(ufo.advance_units(1) == 600);
    auto curve = ufo.outline_curve(1);
    REQUIRE(curve.has_value());
    CHECK(!curve->contours.empty());

    auto back_ttf = convert_ufo_to_sfnt(u.dir, ConvertRequest{}, &rep);
    REQUIRE(back_ttf.has_value());
    auto l = parse::TtfFont::load(*back_ttf);
    REQUIRE(l.has_value());
    REQUIRE(l->valid());
    CHECK(l->glyph_count() == 3);
    CHECK(l->glyph_index(U'A') == 1);
    CHECK(l->advance_units(1) == 600);
}

TEST_CASE("CFF→UFO：三次曲线保留且二次轮廓转三次") {
    TempUfoDir src("to_ufo_cff_src");
    build_ufo(src);
    ConvertRequest cff_req;
    cff_req.target = OutlineFormat::Cff;
    auto otto = convert_ufo_to_sfnt(src.dir, cff_req);
    REQUIRE(otto.has_value());

    TempUfoDir dst("to_ufo_cff");
    ConvertReport rep;
    auto rs = convert_font_to_ufo(otto->data(), otto->size(), dst.dir, ConvertRequest{}, &rep);
    REQUIRE(rs == ErrorCode::Ok);
    CHECK(rep.source_format == "OpenType-CFF");
    CHECK(rep.target_format == "UFO");

    parse::detail::UfoBackend ufo(dst.dir);
    REQUIRE(ufo.valid());
    CHECK(ufo.glyph_count() == 5);
    CHECK(ufo.glyph_index(U'C') == 3);
    auto c_curve = ufo.outline_curve(3);
    REQUIRE(c_curve.has_value());
    CHECK(count_kind(*c_curve, parse::CurveSegmentKind::Cubic) >= 1);
    auto q_curve = ufo.outline_curve(2);
    REQUIRE(q_curve.has_value());
    CHECK(count_kind(*q_curve, parse::CurveSegmentKind::Cubic) >= 1);
    CHECK(count_kind(*q_curve, parse::CurveSegmentKind::Quadratic) == 0);
}

TEST_CASE("错误语义：空输入/乱码/缺失目录") {
    ConvertReport rep;
    const std::uint8_t junk[4] = {'j', 'u', 'n', 'k'};
    auto r1 = convert_font(junk, sizeof(junk), ConvertRequest{}, &rep);
    REQUIRE_FALSE(r1.has_value());
    CHECK(r1.error() == ErrorCode::Unsupported);

    auto r2 = convert_font(nullptr, 0);
    REQUIRE_FALSE(r2.has_value());
    CHECK(r2.error() == ErrorCode::Unsupported);

    ConvertRequest req;
    auto r3 = convert_ufo_to_sfnt(current_dir() / "termchart_no_such_ufo_dir_xyz", req);
    REQUIRE_FALSE(r3.has_value());
    CHECK(r3.error() == ErrorCode::IoError);

    auto r4 = convert_font_to_ufo(junk, sizeof(junk), current_dir() / "termchart_no_ufo_out",
                                  ConvertRequest{}, &rep);
    REQUIRE(r4 == ErrorCode::Unsupported);

    auto r5 = convert_font_to_ufo(nullptr, 0, current_dir() / "termchart_no_ufo_out",
                                  ConvertRequest{}, nullptr);
    REQUIRE(r5 == ErrorCode::Unsupported);
}

}  // TEST_SUITE
