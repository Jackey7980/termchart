// test_instance_transform.cpp —— L06 字体写侧：可变字体静态实例固化（P6）
#include <doctest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "termchart/core/error.hpp"
#include "termchart/font/font_face.hpp"
#include "termchart/font/parse/font_backend.hpp"
#include "termchart/font/parse/ttf_font.hpp"
#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/instance.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "unit/font/p6_fixture.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::parse::LoadOptions;
using termchart::font::parse::TtfFont;
using termchart::font::transform::font_tag;
using termchart::font::transform::instantiate_font;
using termchart::font::transform::InstanceReport;
using termchart::font::transform::InstanceRequest;
using termchart::font::transform::read_tables;
using termchart::font::FontFace;
using termchart::testing::build_cff2_variable_font;
using termchart::testing::build_composite_vf;
using termchart::testing::build_font;
using termchart::testing::build_variable_font;
using termchart::testing::build_variable_font_full;
using termchart::testing::tag4;

constexpr std::uint32_t kWght = tag4('w', 'g', 'h', 't');

LoadOptions coords(double value) {
    LoadOptions options;
    options.variations.emplace_back(kWght, value);
    return options;
}

/// 收集轮廓外接框（像素空间）。
struct BBox {
    double min_x = 0;
    double max_x = 0;
    double min_y = 0;
    double max_y = 0;
    bool valid = false;
};

BBox outline_bbox(const termchart::font::parse::GlyphOutline& outline) {
    BBox box;
    for (const auto& c : outline.contours) {
        for (const auto& p : c) {
            if (!box.valid) {
                box.min_x = box.max_x = p.x;
                box.min_y = box.max_y = p.y;
                box.valid = true;
            } else {
                box.min_x = std::min(box.min_x, p.x);
                box.max_x = std::max(box.max_x, p.x);
                box.min_y = std::min(box.min_y, p.y);
                box.max_y = std::max(box.max_y, p.y);
            }
        }
    }
    return box;
}

bool has_table(const std::vector<termchart::font::transform::SfntTable>& tables,
               std::uint32_t tag) {
    return std::any_of(tables.begin(), tables.end(),
                       [tag](const termchart::font::transform::SfntTable& t) {
                           return t.tag == tag;
                       });
}

}  // namespace

TEST_CASE("font/instance: glyf VF 在 wght=900 固化为静态字体") {
    const auto bytes = build_variable_font_full();
    InstanceRequest request;
    request.variations.emplace_back(kWght, 900.0);
    InstanceReport report;
    auto out = instantiate_font(bytes.data(), bytes.size(), request, &report);
    REQUIRE_MESSAGE(out.has_value(), "instantiate err=", static_cast<int>(out.error()));

    CHECK(report.source_format == "TrueType-glyf");
    REQUIRE(report.pinned_axes.size() == 1);
    CHECK(report.pinned_axes[0] == kWght);
    // 可变表全部丢弃。
    for (const std::uint32_t tag :
         {tag4('f', 'v', 'a', 'r'), tag4('g', 'v', 'a', 'r'), tag4('a', 'v', 'a', 'r'),
          tag4('H', 'V', 'A', 'R')}) {
        CHECK(std::find(report.dropped_tables.begin(), report.dropped_tables.end(), tag) !=
              report.dropped_tables.end());
    }
    auto tables = read_tables(out->data(), out->size());
    REQUIRE(tables.has_value());
    CHECK_FALSE(has_table(*tables, tag4('f', 'v', 'a', 'r')));
    CHECK_FALSE(has_table(*tables, tag4('g', 'v', 'a', 'r')));
    CHECK(has_table(*tables, font_tag("cmap")));
    CHECK(has_table(*tables, font_tag("glyf")));

    // 产物可直接加载，advance 与轮廓等于读侧同坐标实例。
    auto inst_res = TtfFont::load(out->data(), out->size());
    REQUIRE(inst_res.has_value());
    const TtfFont& inst = *inst_res;
    CHECK(inst.advance_units(1) == 800);  // 600 + HVAR 200
    CHECK(inst.advance_units(0) == 700);  // HVAR 对全部字形 +200（夹具口径）
    auto inst_outline = inst.glyph_outline(U'A', 1000.0);
    REQUIRE(inst_outline.has_value());
    const BBox got = outline_bbox(*inst_outline);
    CHECK(got.min_x == doctest::Approx(200.0));
    CHECK(got.max_x == doctest::Approx(500.0));

    // 与读侧同坐标加载逐点一致（点数与坐标）。
    auto ref_res = TtfFont::load(bytes.data(), bytes.size(), coords(900.0));
    REQUIRE(ref_res.has_value());
    const TtfFont& ref = *ref_res;
    auto ref_outline = ref.glyph_outline(U'A', 1000.0);
    REQUIRE(ref_outline.has_value());
    REQUIRE(ref_outline->contours.size() == inst_outline->contours.size());
    for (std::size_t c = 0; c < ref_outline->contours.size(); ++c) {
        REQUIRE(ref_outline->contours[c].size() == inst_outline->contours[c].size());
        for (std::size_t i = 0; i < ref_outline->contours[c].size(); ++i) {
            CHECK(ref_outline->contours[c][i].x ==
                  doctest::Approx(inst_outline->contours[c][i].x));
            CHECK(ref_outline->contours[c][i].y ==
                  doctest::Approx(inst_outline->contours[c][i].y));
        }
    }
    CHECK(ref_outline->advance_x == doctest::Approx(inst_outline->advance_x));

    const auto validation =
        termchart::font::transform::validate_font(out->data(), out->size());
    CHECK_FALSE(validation.has_errors());
}

TEST_CASE("font/instance: 默认实例钉住后与静态默认一致") {
    const auto bytes = build_variable_font_full();
    InstanceRequest request;
    request.variations.emplace_back(kWght, 400.0);
    auto out = instantiate_font(bytes.data(), bytes.size(), request);
    REQUIRE(out.has_value());
    auto inst_res = TtfFont::load(out->data(), out->size());
    REQUIRE(inst_res.has_value());
    const TtfFont& inst = *inst_res;
    CHECK(inst.advance_units(1) == 600);
    auto outline = inst.glyph_outline(U'A', 1000.0);
    REQUIRE(outline.has_value());
    const BBox got = outline_bbox(*outline);
    CHECK(got.min_x == doctest::Approx(200.0));
    CHECK(got.max_x == doctest::Approx(400.0));
}

TEST_CASE("font/instance: 复合字形 VF 固化（分量继承子字形增量 + 偏移）") {
    const auto bytes = build_composite_vf();
    InstanceRequest request;
    request.variations.emplace_back(kWght, 900.0);
    auto out = instantiate_font(bytes.data(), bytes.size(), request);
    REQUIRE(out.has_value());
    auto inst_res = TtfFont::load(out->data(), out->size());
    REQUIRE(inst_res.has_value());
    const TtfFont& inst = *inst_res;
    // 复合字形 = 子字形（gvar 后 (200..500, 0..200)）+ (50, 10) 偏移。
    auto outline = inst.glyph_outline_by_id(3, 1000.0);
    REQUIRE(outline.has_value());
    const BBox got = outline_bbox(*outline);
    CHECK(got.min_x == doctest::Approx(250.0));
    CHECK(got.max_x == doctest::Approx(550.0));
    CHECK(-got.max_y == doctest::Approx(10.0).epsilon(0.001));
    CHECK(-got.min_y == doctest::Approx(210.0).epsilon(0.001));
    CHECK(inst.advance_units(3) == 900);  // 700 + HVAR 200（夹具对全部字形 +200）
}

TEST_CASE("font/instance: family_name 重建 name 表") {
    const auto bytes = build_variable_font_full();
    InstanceRequest request;
    request.variations.emplace_back(kWght, 900.0);
    request.family_name = "Instanced";
    auto out = instantiate_font(bytes.data(), bytes.size(), request);
    REQUIRE(out.has_value());
    auto tables = read_tables(out->data(), out->size());
    REQUIRE(tables.has_value());
    const auto name_it = std::find_if(
        tables->begin(), tables->end(),
        [](const termchart::font::transform::SfntTable& t) {
            return t.tag == font_tag("name");
        });
    REQUIRE(name_it != tables->end());
    // build_name_table 的 family 记录：platform 3/1、UTF-16BE（ASCII 家族名每字符
    // 前导 0x00）。"Instanced" 的首字符 'I' 应出现在字符串区。
    const auto& data = name_it->data;
    bool found_i = false;
    for (std::size_t i = 0; i + 1 < data.size(); ++i) {
        if (data[i] == 0x00 && data[i + 1] == 'I' && i + 2 < data.size() &&
            data[i + 2] == 0x00 && data[i + 3] == 'n') {
            found_i = true;
        }
    }
    CHECK(found_i);
}

TEST_CASE("font/instance: 负例——缺轴 / 多轴 / 非可变 / 非有限坐标") {
    const auto bytes = build_variable_font_full();
    // 缺轴：coords 为空。
    CHECK(instantiate_font(bytes.data(), bytes.size()).error() ==
          ErrorCode::InvalidArgument);
    // 多轴：未知轴 tag。
    {
        InstanceRequest request;
        request.variations.emplace_back(tag4('b', 'a', 'd', '!'), 1.0);
        request.variations.emplace_back(kWght, 900.0);
        CHECK(instantiate_font(bytes.data(), bytes.size(), request).error() ==
              ErrorCode::InvalidArgument);
    }
    // 非可变字体。
    CHECK(instantiate_font(build_font().data(), build_font().size()).error() ==
          ErrorCode::Unsupported);
    // 非有限坐标。
    {
        InstanceRequest request;
        request.variations.emplace_back(
            kWght, std::numeric_limits<double>::quiet_NaN());
        CHECK(instantiate_font(bytes.data(), bytes.size(), request).error() ==
              ErrorCode::InvalidArgument);
    }
}

TEST_CASE("font/instance: CFF2 可变字体按坐标 blend 后固化为静态 CFF1") {
    const auto bytes = build_cff2_variable_font();
    auto src_face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(src_face.has_value());
    CHECK(src_face->format_name() == "cff2");

    InstanceRequest request;
    request.variations.emplace_back(kWght, 900.0);
    InstanceReport report;
    auto out = instantiate_font(bytes.data(), bytes.size(), request, &report);
    REQUIRE_MESSAGE(out.has_value(),
                    "CFF2 instance err=", static_cast<int>(out.error()));
    CHECK(report.source_format == "OpenType-CFF2");
    auto tables = read_tables(out->data(), out->size());
    REQUIRE(tables.has_value());
    CHECK_FALSE(has_table(*tables, tag4('C', 'F', 'F', '2')));
    CHECK_FALSE(has_table(*tables, tag4('f', 'v', 'a', 'r')));
    CHECK(has_table(*tables, font_tag("CFF ")));

    auto face = FontFace::from_memory(out->data(), out->size());
    REQUIRE(face.has_value());
    CHECK(face->format_name() == "cff");
    auto inst_outline = face->glyph_outline(U'A', 1000.0);
    REQUIRE(inst_outline.has_value());
    const BBox got = outline_bbox(*inst_outline);
    // blend [200,100,1] 在 wght=900（scalar=1）→ x=300；方框宽 200 → [300,500]。
    CHECK(got.min_x == doctest::Approx(300.0));
    CHECK(got.max_x == doctest::Approx(500.0));

    // 与源可变字体在 wght=900 的读侧轮廓逐边一致。
    auto ref_face = FontFace::from_memory(bytes.data(), bytes.size(), coords(900.0));
    REQUIRE(ref_face.has_value());
    auto ref_outline = ref_face->glyph_outline(U'A', 1000.0);
    REQUIRE(ref_outline.has_value());
    const BBox ref_box = outline_bbox(*ref_outline);
    CHECK(got.min_x == doctest::Approx(ref_box.min_x));
    CHECK(got.max_x == doctest::Approx(ref_box.max_x));
    CHECK(got.min_y == doctest::Approx(ref_box.min_y));
    CHECK(got.max_y == doctest::Approx(ref_box.max_y));

    // 默认实例（wght=400，scalar=0）→ [200,400]。
    InstanceRequest def_req;
    def_req.variations.emplace_back(kWght, 400.0);
    auto out_def = instantiate_font(bytes.data(), bytes.size(), def_req);
    REQUIRE(out_def.has_value());
    auto def_face = FontFace::from_memory(out_def->data(), out_def->size());
    REQUIRE(def_face.has_value());
    auto def_outline = def_face->glyph_outline(U'A', 1000.0);
    REQUIRE(def_outline.has_value());
    const BBox def_box = outline_bbox(*def_outline);
    CHECK(def_box.min_x == doctest::Approx(200.0));
    CHECK(def_box.max_x == doctest::Approx(400.0));

    // 负例：CFF2 可变字体缺轴同样 InvalidArgument。
    CHECK(instantiate_font(bytes.data(), bytes.size()).error() == ErrorCode::InvalidArgument);
}
