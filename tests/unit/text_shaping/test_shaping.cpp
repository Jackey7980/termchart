// test_shaping.cpp —— basic 整形器 + 注册表
//
// 整形器的断言全部走合成字体（'A'=glyph1/600、' '=glyph2/250、.notdef=glyph0/500），
// 这样 advance 与 glyph id 是确定值，能真查出"度量读错表"这类错误。
#include <doctest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "termchart/font/font_face.hpp"
#include "termchart/font/font_set.hpp"
#include "termchart/text_shaping/builtin/basic_shaper.hpp"
#include "termchart/text_shaping/i_text_shaper.hpp"
#include "termchart/text_shaping/core/script.hpp"
#include "termchart/text_shaping/shaper_registry.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::Result;
using termchart::font::FontFace;
using termchart::font::FontSet;
using termchart::testing::build_font;
using namespace termchart::text_shaping;

struct Fixture {
    FontSet fonts;

    Fixture() {
        const std::vector<std::uint8_t> bytes = build_font();
        auto face = FontFace::from_memory(bytes.data(), bytes.size());
        REQUIRE(face.has_value());
        fonts.set_primary(std::move(*face));
    }
};

ShapeInput make_input(std::span<const char32_t> text, const FontSet& fonts, Direction dir,
                      Script script = Script::Latin) {
    ShapeInput input;
    input.text = text;
    input.direction = dir;
    input.script = script;
    input.fonts = &fonts;
    return input;
}

// 只覆盖拉丁的假插件：用来验证"插件优先 + 越界不抢 basic"。
class FakeLatinShaper final : public ITextShaper {
public:
    explicit FakeLatinShaper(std::string label) : label_(std::move(label)) {}

    [[nodiscard]] std::string_view name() const noexcept override { return label_; }
    [[nodiscard]] std::uint64_t coverage() const noexcept override { return script_bit(Script::Latin); }

    [[nodiscard]] Result<ShapeOutput> shape(const ShapeInput& input, GlyphResource* alloc) override {
        ShapeOutput out(alloc);
        out.direction = input.direction;
        GlyphInfo glyph{};
        glyph.glyph = 7;
        glyph.advance_x = 1;
        out.glyphs.push_back(glyph);
        return out;
    }

private:
    std::string label_;
};

}  // namespace

TEST_CASE("text_shaping/basic: 一比一 advance 与 cluster 起点") {
    Fixture fixture;
    const std::u32string text = U"A A";
    const auto input = make_input({text.data(), text.size()}, fixture.fonts, Direction::LeftToRight);

    BasicShaper shaper;
    auto out = shaper.shape(input, nullptr);
    REQUIRE(out.has_value());
    REQUIRE(out->glyphs.size() == 3);

    CHECK(out->glyphs[0].glyph == 1);
    CHECK(out->glyphs[0].advance_x == 600);
    CHECK(out->glyphs[0].cluster == 0);
    CHECK(out->glyphs[1].glyph == 2);
    CHECK(out->glyphs[1].advance_x == 250);
    CHECK(out->glyphs[1].cluster == 1);
    CHECK(out->glyphs[2].glyph == 1);
    CHECK(out->glyphs[2].cluster == 2);

    for (const GlyphInfo& glyph : out->glyphs) {
        CHECK((glyph.flags & kGlyphClusterStart) != 0);
        CHECK((glyph.flags & kGlyphMissing) == 0);
        CHECK((glyph.flags & kGlyphRtl) == 0);
        CHECK(glyph.font == fixture.fonts.primary().identity());
    }
    CHECK_FALSE(out->missing_glyphs);
    CHECK(out->direction == Direction::LeftToRight);
}

TEST_CASE("text_shaping/basic: 缺字打 kGlyphMissing 并置 missing_glyphs") {
    Fixture fixture;
    const std::u32string text = U"Z";
    const auto input = make_input({text.data(), text.size()}, fixture.fonts, Direction::LeftToRight);

    BasicShaper shaper;
    auto out = shaper.shape(input, nullptr);
    REQUIRE(out.has_value());
    REQUIRE(out->glyphs.size() == 1);
    CHECK(out->glyphs[0].glyph == 0);  // .notdef
    CHECK((out->glyphs[0].flags & kGlyphMissing) != 0);
    CHECK(out->missing_glyphs);
}

TEST_CASE("text_shaping/basic: RTL 反转字形序但保留逻辑 cluster") {
    Fixture fixture;
    const std::u32string text = U"A A";
    const auto input = make_input({text.data(), text.size()}, fixture.fonts, Direction::RightToLeft);

    BasicShaper shaper;
    auto out = shaper.shape(input, nullptr);
    REQUIRE(out.has_value());
    REQUIRE(out->glyphs.size() == 3);
    CHECK(out->glyphs[0].cluster == 2);
    CHECK(out->glyphs[1].cluster == 1);
    CHECK(out->glyphs[2].cluster == 0);
    for (const GlyphInfo& glyph : out->glyphs) {
        CHECK((glyph.flags & kGlyphRtl) != 0);
    }
    CHECK(out->direction == Direction::RightToLeft);
}

TEST_CASE("text_shaping/basic: 字体链为空或缺省直接 InvalidArgument") {
    BasicShaper shaper;
    const std::u32string text = U"A";

    ShapeInput input;
    input.text = {text.data(), text.size()};
    auto no_fonts = shaper.shape(input, nullptr);
    REQUIRE_FALSE(no_fonts.has_value());
    CHECK(no_fonts.error() == ErrorCode::InvalidArgument);

    const FontSet empty;
    input.fonts = &empty;
    auto empty_fonts = shaper.shape(input, nullptr);
    REQUIRE_FALSE(empty_fonts.has_value());
    CHECK(empty_fonts.error() == ErrorCode::InvalidArgument);
}

TEST_CASE("text_shaping/registry: 默认只有 basic，且兜底覆盖所有脚本") {
    ShaperRegistry& registry = ShaperRegistry::instance();
    registry.reset();

    CHECK(registry.size() == 1);
    const auto names = registry.names();
    REQUIRE(names.size() == 1);
    CHECK(names[0] == "basic");
    CHECK_FALSE(registry.frozen());

    for (const Script script : {Script::Latin, Script::Han, Script::Hebrew, Script::Unknown}) {
        ITextShaper* shaper = registry.select(script);
        REQUIRE(shaper != nullptr);
        CHECK(shaper->name() == std::string_view("basic"));
    }

    CHECK_FALSE(registry.add(nullptr));
    registry.reset();
}

TEST_CASE("text_shaping/registry: 插件按注册顺序优先，越出覆盖范围仍走 basic") {
    ShaperRegistry& registry = ShaperRegistry::instance();
    registry.reset();

    REQUIRE(registry.add(std::make_unique<FakeLatinShaper>("fake-first")));
    REQUIRE(registry.add(std::make_unique<FakeLatinShaper>("fake-second")));
    CHECK(registry.size() == 3);

    ITextShaper* latin = registry.select(Script::Latin);
    REQUIRE(latin != nullptr);
    CHECK(latin->name() == std::string_view("fake-first"));  // 先注册先选中
    CHECK(latin->supports(Script::Latin));
    CHECK_FALSE(latin->supports(Script::Han));

    ITextShaper* han = registry.select(Script::Han);
    REQUIRE(han != nullptr);
    CHECK(han->name() == std::string_view("basic"));

    registry.freeze();
    CHECK(registry.frozen());
    CHECK_FALSE(registry.add(std::make_unique<FakeLatinShaper>("too-late")));
    // 冻结只封注册，不影响选择
    CHECK(registry.select(Script::Latin)->name() == std::string_view("fake-first"));

    registry.reset();
    CHECK_FALSE(registry.frozen());
    CHECK(registry.size() == 1);
}
