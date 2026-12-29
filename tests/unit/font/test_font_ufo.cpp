// test_font_ufo.cpp —— UFO（目录结构）后端单测：临时目录合成 UFO，零外部资产
#include <doctest.h>

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "src/font/parse/ufo_font.hpp"
#include "termchart/core/error.hpp"
#include "termchart/core/point.hpp"
#include "termchart/font/font_face.hpp"
#include "termchart/font/parse/ttf_font.hpp"

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::font::parse::GlyphOutline;
using termchart::font::parse::TtfMetrics;
using termchart::font::parse::detail::UfoBackend;

namespace {

namespace fs = std::filesystem;

// 在当前工作目录（构建目录）下建临时 UFO 目录，析构自动清理。
struct TempUfoDir {
    fs::path dir;

    explicit TempUfoDir(const std::string& tag) {
        static int counter = 0;
        ++counter;
        dir = fs::current_path() / ("termchart_ufo_tmp_" + tag + "_" + std::to_string(counter));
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
  <key>familyName</key><string>Termchart UFO Test</string>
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
  <key>B</key><string>B.glif</string>
  <key>Bcomp</key><string>Bcomp.glif</string>
  <key>Q</key><string>Q.glif</string>
  <key>C</key><string>C.glif</string>
  <key>space</key><string>space.glif</string>
  <key>.notdef</key><string>notdef.glif</string>
</dict>
</plist>
)";

const char* kNotdef = R"(<glyph name=".notdef" format="2"><advance width="500"/></glyph>)";

// 'A'：方形 (200,0)-(400,200)（y 向上），与 synthetic_font.hpp 的 TTF 'A' 同形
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

// 'B'：方形 (0,0)-(100,100)
const char* kB = R"(<glyph name="B" format="2">
  <advance width="650"/>
  <unicode hex="0042"/>
  <outline>
    <contour>
      <point x="0" y="0" type="line"/>
      <point x="100" y="0" type="line"/>
      <point x="100" y="100" type="line"/>
      <point x="0" y="100" type="line"/>
    </contour>
  </outline>
</glyph>)";

// Bcomp：引用 B，缩放 2 倍并平移 (300,100)
const char* kBcomp = R"(<glyph name="Bcomp" format="2">
  <advance width="0"/>
  <outline>
    <component base="B" xScale="2" yScale="2" xOffset="300" yOffset="100"/>
  </outline>
</glyph>)";

// Q：二次样条，(100,0) --ctrl(200,100)--> (300,0)，t=0.5 过 (200,50)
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

// C：三次曲线 (0,0) ctrl(0,100) ctrl(100,100) -> (100,0)，t=0.5 过 (50,75)；
// 另加一个以 move 开头的开轮廓 (0,0)-(50,0)-(50,50) 验证 move 起点语义。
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
    <contour>
      <point x="0" y="0" type="move"/>
      <point x="50" y="0" type="line"/>
      <point x="50" y="50" type="line"/>
    </contour>
  </outline>
</glyph>)";

const char* kSpace = R"(<glyph name="space" format="2">
  <advance width="250"/>
  <unicode hex="0020"/>
</glyph>)";

void build_basic_ufo(const TempUfoDir& t) {
    t.write("metainfo.plist", kMeta);
    t.write("fontinfo.plist", kInfo);
    t.write("glyphs/contents.plist", kContents);
    t.write("glyphs/notdef.glif", kNotdef);
    t.write("glyphs/A.glif", kA);
    t.write("glyphs/B.glif", kB);
    t.write("glyphs/Bcomp.glif", kBcomp);
    t.write("glyphs/Q.glif", kQ);
    t.write("glyphs/C.glif", kC);
    t.write("glyphs/space.glif", kSpace);
}

bool has_point_near(const std::vector<std::vector<termchart::Point>>& contours, double x, double y,
                    double eps) {
    for (const auto& contour : contours) {
        for (const termchart::Point& p : contour) {
            if (std::abs(p.x - x) <= eps && std::abs(p.y - y) <= eps) return true;
        }
    }
    return false;
}

}  // namespace

TEST_SUITE("font/ufo") {
TEST_CASE("目录加载、基础信息与度量") {
    TempUfoDir t("basic");
    build_basic_ufo(t);

    UfoBackend be(t.dir);
    REQUIRE(be.valid());
    CHECK(be.last_error() == ErrorCode::Ok);
    CHECK(be.format_name() == "ufo");
    CHECK(be.family_name() == "Termchart UFO Test");
    CHECK(be.units_per_em() == doctest::Approx(1000.0));
    CHECK(be.glyph_count() == 7);
    CHECK(be.identity() != 0);

    // 同一目录两次构造 identity 不同（进程内唯一）
    UfoBackend be2(t.dir);
    REQUIRE(be2.valid());
    CHECK(be2.identity() != be.identity());

    const TtfMetrics m = be.metrics(100.0);
    CHECK(m.ascent == doctest::Approx(80.0));
    CHECK(m.descent == doctest::Approx(-20.0));
    CHECK(m.line_gap == doctest::Approx(0.0));
    CHECK(m.line_height() == doctest::Approx(100.0));
    CHECK(be.metrics(0.0).line_height() == doctest::Approx(0.0));
}

TEST_CASE("cmap、advance、位图与轮廓查询") {
    TempUfoDir t("query");
    build_basic_ufo(t);
    UfoBackend be(t.dir);
    REQUIRE(be.valid());

    // 编号：.notdef=0，其后按 contents 文档顺序 A..space
    CHECK(be.glyph_index(U'A') == 1);
    CHECK(be.glyph_index(U'B') == 2);
    CHECK(be.glyph_index(U'Q') == 4);
    CHECK(be.glyph_index(U'C') == 5);
    CHECK(be.glyph_index(U' ') == 6);
    CHECK(be.glyph_index(U'*') == 0);

    CHECK(be.advance_units(0) == 500);
    CHECK(be.advance_units(1) == 600);
    CHECK(be.advance_units(6) == 250);
    CHECK(be.advance_units(99) == 0);

    // 'A' 在 px=1000（s=1）：x 200..400，y -200..0（y 已翻转为向下）
    const auto g = be.glyph(U'A', 1000.0);
    REQUIRE(g.has_value());
    CHECK(g->bitmap.width() == 202);
    CHECK(g->bitmap.height() == 202);
    CHECK(g->bitmap.channels() == 4);
    CHECK(g->left == 199);
    CHECK(g->top == -201);
    CHECK(g->advance_x == doctest::Approx(600.0));
    CHECK(g->bitmap.at(101, 101, 3) == 255);  // 中心全覆盖
    CHECK(g->bitmap.at(0, 0, 3) == 0);        // 余量角透明
    CHECK(g->bitmap.at(0, 101, 3) == 0);
    CHECK(g->bitmap.at(201, 201, 3) == 0);

    // 半尺寸线性缩放：200x200 → 100x100，多留 1px 余量 = 102
    const auto half = be.glyph(U'A', 500.0);
    REQUIRE(half.has_value());
    CHECK(half->bitmap.width() == 102);
    CHECK(half->bitmap.height() == 102);
    CHECK(half->left == 99);
    CHECK(half->top == -101);
    CHECK(half->advance_x == doctest::Approx(300.0));

    // 空字形 space：空位图但有 advance
    const auto space = be.glyph(U' ', 1000.0);
    REQUIRE(space.has_value());
    CHECK(space->bitmap.empty());
    CHECK(space->advance_x == doctest::Approx(250.0));

    // 缺失码点回退 .notdef（空轮廓，advance 500）
    const auto missing = be.glyph(U'*', 1000.0);
    REQUIRE(missing.has_value());
    CHECK(missing->bitmap.empty());
    CHECK(missing->advance_x == doctest::Approx(500.0));

    // 轮廓：px=500 时 s=0.5，点序列按原顺序存 4 点
    const auto ol = be.glyph_outline(U'A', 500.0);
    REQUIRE(ol.has_value());
    REQUIRE(ol->contours.size() == 1);
    REQUIRE(ol->contours[0].size() == 4);
    CHECK(ol->contours[0][0].x == doctest::Approx(100.0));
    CHECK(ol->contours[0][0].y == doctest::Approx(0.0));
    CHECK(ol->contours[0][1].x == doctest::Approx(200.0));
    CHECK(ol->contours[0][1].y == doctest::Approx(0.0));
    CHECK(ol->contours[0][2].x == doctest::Approx(200.0));
    CHECK(ol->contours[0][2].y == doctest::Approx(-100.0));
    CHECK(ol->contours[0][3].x == doctest::Approx(100.0));
    CHECK(ol->contours[0][3].y == doctest::Approx(-100.0));
    CHECK(ol->advance_x == doctest::Approx(300.0));

    // 越界字形号 → OutOfRange
    const auto bad_glyph = be.glyph_id(99, 16.0);
    CHECK_FALSE(bad_glyph.has_value());
    if (!bad_glyph.has_value()) CHECK(bad_glyph.error() == ErrorCode::OutOfRange);
    const auto bad_ol = be.glyph_outline_id(99, 16.0);
    CHECK_FALSE(bad_ol.has_value());
    if (!bad_ol.has_value()) CHECK(bad_ol.error() == ErrorCode::OutOfRange);
}

TEST_CASE("component 变换展开（缩放+平移，y 翻转后落位）") {
    TempUfoDir t("comp");
    build_basic_ufo(t);
    UfoBackend be(t.dir);
    REQUIRE(be.valid());

    // B 方形 (0,0)-(100,100) 经 x'=2x+300, y'=2y+100 → x 300..500, y 100..300（向上）
    // 翻转 y 向下后 y 落在 [-300,-100]。
    const auto ol = be.glyph_outline(U'B', 1000.0);
    REQUIRE(ol.has_value());
    const auto comp_ol = be.glyph_outline(U'*', 1000.0);  // 对照基准 notdef 为空
    REQUIRE(comp_ol.has_value());

    // 通过字形名找 Bcomp：contents 顺序 Bcomp=3
    const auto g = be.glyph_outline_id(3, 1000.0);
    REQUIRE(g.has_value());
    REQUIRE(g->contours.size() == 1);
    CHECK(g->advance_x == doctest::Approx(0.0));
    CHECK(has_point_near(g->contours, 300.0, -100.0, 1e-6));
    CHECK(has_point_near(g->contours, 500.0, -100.0, 1e-6));
    CHECK(has_point_near(g->contours, 500.0, -300.0, 1e-6));
    CHECK(has_point_near(g->contours, 300.0, -300.0, 1e-6));
    for (const auto& contour : g->contours) {
        for (const termchart::Point& p : contour) {
            CHECK(p.x >= 300.0 - 1e-6);
            CHECK(p.x <= 500.0 + 1e-6);
            CHECK(p.y >= -300.0 - 1e-6);
            CHECK(p.y <= -100.0 + 1e-6);
        }
    }
}

TEST_CASE("二次与三次曲线展平") {
    TempUfoDir t("curve");
    build_basic_ufo(t);
    UfoBackend be(t.dir);
    REQUIRE(be.valid());

    // Q：二次样条 t=0.5 点 (200,50)（向上）→ (200,-50)（向下）
    const auto q = be.glyph_outline_id(4, 1000.0);
    REQUIRE(q.has_value());
    REQUIRE(q->contours.size() == 1);
    CHECK(q->contours[0].size() > 10);  // 已展平成折线
    CHECK(has_point_near(q->contours, 200.0, -50.0, 1e-6));
    for (const termchart::Point& p : q->contours[0]) {
        CHECK(p.x >= 100.0 - 1e-6);
        CHECK(p.x <= 300.0 + 1e-6);
        CHECK(p.y >= -50.0 - 1e-6);
        CHECK(p.y <= 0.0 + 1e-6);
    }

    // C：三次曲线 t=0.5 点 (50,75)（向上）→ (50,-75)（向下）；第二段为 move 起点轮廓
    const auto c = be.glyph_outline_id(5, 1000.0);
    REQUIRE(c.has_value());
    REQUIRE(c->contours.size() == 2);
    CHECK(c->contours[0].size() > 10);
    CHECK(has_point_near(c->contours, 50.0, -75.0, 1e-6));
    for (const termchart::Point& p : c->contours[0]) {
        CHECK(p.x >= 0.0 - 1e-6);
        CHECK(p.x <= 100.0 + 1e-6);
        CHECK(p.y >= -75.0 - 1e-6);
        CHECK(p.y <= 0.0 + 1e-6);
    }
    REQUIRE(c->contours[1].size() == 3);
    CHECK(c->contours[1][0].x == doctest::Approx(0.0));
    CHECK(c->contours[1][0].y == doctest::Approx(0.0));
    CHECK(c->contours[1][1].x == doctest::Approx(50.0));
    CHECK(c->contours[1][1].y == doctest::Approx(0.0));
    CHECK(c->contours[1][2].x == doctest::Approx(50.0));
    CHECK(c->contours[1][2].y == doctest::Approx(-50.0));
}

TEST_CASE("FontFace::load_file 集成分派与诊断信息") {
    TempUfoDir t("face");
    build_basic_ufo(t);

    auto face = FontFace::load_file(t.dir.string());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "ufo");
    CHECK(face->units_per_em() == doctest::Approx(1000.0));
    CHECK(face->glyph_count() == 7);
    CHECK(face->glyph_index(U'A') == 1);
    CHECK(face->has_glyph(U'A'));
    CHECK_FALSE(face->has_glyph(U'*'));
    CHECK(face->advance_px(U'A', 500.0) == doctest::Approx(300.0));

    const auto bmp = face->glyph(U'A', 1000.0);
    REQUIRE(bmp.has_value());
    CHECK(bmp->bitmap.width() == 202);
    CHECK(bmp->advance_x == doctest::Approx(600.0));

    const auto ol = face->glyph_outline(U'B', 1000.0);
    REQUIRE(ol.has_value());
    REQUIRE(ol->contours.size() == 1);
    CHECK(has_point_near(ol->contours, 0.0, -100.0, 1e-6));

    const TtfMetrics m = face->metrics(100.0);
    CHECK(m.ascent == doctest::Approx(80.0));
    CHECK(m.descent == doctest::Approx(-20.0));

    // 不存在的路径 → IoError
    const auto missing = FontFace::load_file((t.dir / "nope").string());
    CHECK_FALSE(missing.has_value());
    if (!missing.has_value()) CHECK(missing.error() == ErrorCode::IoError);

    // 存在但不是 UFO 的目录 → Unsupported
    TempUfoDir empty("notufo");
    const auto not_ufo = FontFace::load_file(empty.dir.string());
    CHECK_FALSE(not_ufo.has_value());
    if (!not_ufo.has_value()) CHECK(not_ufo.error() == ErrorCode::Unsupported);
}

TEST_CASE("无 .notdef 时自动补 0 号位；缺 fontinfo 用默认度量") {
    TempUfoDir t("nonotdef");
    t.write("metainfo.plist", kMeta);
    t.write("glyphs/contents.plist",
            R"(<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0">
<dict>
  <key>A</key><string>A.glif</string>
</dict>
</plist>
)");
    t.write("glyphs/A.glif", kA);

    UfoBackend be(t.dir);
    REQUIRE(be.valid());
    CHECK(be.glyph_count() == 2);
    CHECK(be.glyph_index(U'A') == 1);
    CHECK(be.advance_units(0) == 0);
    CHECK(be.advance_units(1) == 600);
    CHECK(be.family_name().empty());
    const TtfMetrics m = be.metrics(1000.0);
    CHECK(m.ascent == doctest::Approx(800.0));
    CHECK(m.descent == doctest::Approx(-200.0));
}

TEST_CASE("GLIF format 1：contour 直接位于 glyph 下") {
    TempUfoDir t("fmt1");
    t.write("metainfo.plist", kMeta);
    t.write("glyphs/contents.plist",
            R"(<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0">
<dict>
  <key>A</key><string>A.glif</string>
</dict>
</plist>
)");
    t.write("glyphs/A.glif", R"(<glyph name="A" format="1">
  <advance width="600"/>
  <unicode hex="0041"/>
  <contour>
    <point x="0" y="0" type="line"/>
    <point x="100" y="0" type="line"/>
    <point x="100" y="100" type="line"/>
    <point x="0" y="100" type="line"/>
  </contour>
</glyph>)");
    UfoBackend be(t.dir);
    REQUIRE(be.valid());
    const auto ol = be.glyph_outline(U'A', 1000.0);
    REQUIRE(ol.has_value());
    REQUIRE(ol->contours.size() == 1);
    CHECK(ol->contours[0].size() == 4);
    CHECK(has_point_near(ol->contours, 0.0, -100.0, 1e-6));
}

TEST_CASE("错误路径：无效目录/格式版本/结构/glif/component") {
    // 目录不存在 → IoError
    {
        UfoBackend be(fs::current_path() / "termchart_ufo_definitely_missing_dir");
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::IoError);
        const auto g = be.glyph(U'A', 16.0);
        CHECK_FALSE(g.has_value());
        if (!g.has_value()) CHECK(g.error() == ErrorCode::Unsupported);
    }
    // formatVersion 不支持 → Unsupported
    {
        TempUfoDir t("badver");
        t.write("metainfo.plist",
                R"(<plist version="1.0"><dict><key>formatVersion</key><integer>4</integer></dict></plist>)");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::Unsupported);
    }
    // metainfo XML 损坏 → ParseError
    {
        TempUfoDir t("badmeta");
        t.write("metainfo.plist", "<plist><dict>");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // 缺 contents.plist → ParseError
    {
        TempUfoDir t("nocontents");
        t.write("metainfo.plist", kMeta);
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // 非法 glif 点（缺 x）→ ParseError
    {
        TempUfoDir t("badpt");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string></dict></plist>)");
        t.write("glyphs/A.glif",
                R"(<glyph name="A" format="2"><outline><contour><point y="0" type="line"/></contour></outline></glyph>)");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // 未知点类型 → ParseError
    {
        TempUfoDir t("badtype");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string></dict></plist>)");
        t.write("glyphs/A.glif",
                R"(<glyph name="A" format="2"><outline><contour><point x="0" y="0" type="bogus"/></contour></outline></glyph>)");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // 非法 unicode hex → ParseError
    {
        TempUfoDir t("badhex");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string></dict></plist>)");
        t.write("glyphs/A.glif",
                R"(<glyph name="A" format="2"><unicode hex="00ZZ"/><advance width="600"/></glyph>)");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // 负 advance → ParseError
    {
        TempUfoDir t("negadv");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string></dict></plist>)");
        t.write("glyphs/A.glif", R"(<glyph name="A" format="2"><advance width="-10"/></glyph>)");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // component 悬空引用 → ParseError
    {
        TempUfoDir t("dangling");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string></dict></plist>)");
        t.write("glyphs/A.glif",
                R"(<glyph name="A" format="2"><outline><component base="NOPE"/></outline></glyph>)");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // component 成环 → ParseError
    {
        TempUfoDir t("cycle");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>X</key><string>X.glif</string><key>Y</key><string>Y.glif</string></dict></plist>)");
        t.write("glyphs/X.glif",
                R"(<glyph name="X" format="2"><outline><component base="Y"/></outline></glyph>)");
        t.write("glyphs/Y.glif",
                R"(<glyph name="Y" format="2"><outline><component base="X"/></outline></glyph>)");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // glif 文件名目录穿越 → ParseError
    {
        TempUfoDir t("traversal");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>../evil.glif</string></dict></plist>)");
        t.write("evil.glif", kA);
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // 字形名重复 → ParseError
    {
        TempUfoDir t("dup");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string><key>A</key><string>A.glif</string></dict></plist>)");
        t.write("glyphs/A.glif", kA);
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // glif 根元素不是 <glyph> → ParseError
    {
        TempUfoDir t("badroot");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string></dict></plist>)");
        t.write("glyphs/A.glif", "<notglyph/>");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::ParseError);
    }
    // 缺 glif 文件 → IoError
    {
        TempUfoDir t("missingglif");
        t.write("metainfo.plist", kMeta);
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string></dict></plist>)");
        UfoBackend be(t.dir);
        CHECK_FALSE(be.valid());
        CHECK(be.last_error() == ErrorCode::IoError);
    }
}

TEST_CASE("UFO v1 / v2 / v3 三版本最小夹具均可加载") {
    for (const int ver : {1, 2, 3}) {
        TempUfoDir t("ver" + std::to_string(ver));
        const std::string meta =
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<plist version=\"1.0\"><dict>"
            "<key>formatVersion</key><integer>" +
            std::to_string(ver) + "</integer></dict></plist>";
        t.write("metainfo.plist", meta);
        t.write("fontinfo.plist",
                "<plist version=\"1.0\"><dict><key>unitsPerEm</key><integer>1000</integer>"
                "<key>ascender</key><integer>800</integer><key>descender</key><integer>-200</integer>"
                "</dict></plist>");
        t.write("glyphs/contents.plist",
                R"(<plist version="1.0"><dict><key>A</key><string>A.glif</string></dict></plist>)");
        // format 1：contour 直接位于 glyph 下
        t.write("glyphs/A.glif",
                R"(<glyph name="A" format="1"><advance width="600"/>)"
                R"(<unicode hex="0041"/>)"
                R"(<contour>)"
                R"(<point x="100" y="0" type="line"/>)"
                R"(<point x="100" y="500" type="line"/>)"
                R"(<point x="300" y="500" type="line"/>)"
                R"(<point x="300" y="0" type="line"/>)"
                R"(</contour></glyph>)");
        UfoBackend be(t.dir);
        REQUIRE(be.valid());
        CHECK(be.units_per_em() == doctest::Approx(1000.0));
        CHECK(be.glyph_index(U'A') == 1);
        CHECK(be.advance_units(1) == 600);
        const auto g = be.glyph(U'A', 1000.0);
        REQUIRE(g.has_value());
        CHECK(g->bitmap.width() > 0);
        CHECK(g->bitmap.height() > 0);
    }
}

}  // TEST_SUITE
