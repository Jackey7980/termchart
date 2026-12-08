// test_shape_pipeline.cpp —— 整形入口 + 字形缓存
//
// 这里锁三件容易悄悄错的事：
//   * 缓存键必须区分方向/脚本/特性/cluster 覆盖（否则互相命中到错的下标）；
//   * LRU 淘汰的是**最久未使用**，不是最早插入；
//   * 整段整形的 cluster 是"整段码点下标"，不是 run 局部下标。
#include <doctest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "termchart/font/font_face.hpp"
#include "termchart/font/font_set.hpp"
#include "termchart/text_shaping/glyph_allocator.hpp"
#include "termchart/text_shaping/core/shape_cache.hpp"
#include "termchart/text_shaping/pipeline/shape_pipeline.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::FontFace;
using termchart::font::FontSet;
using termchart::testing::build_font;
using namespace termchart::text_shaping;

struct Fixture {
    FontSet fonts;
    std::u32string storage;

    explicit Fixture(std::u32string text) : storage(std::move(text)) {
        const std::vector<std::uint8_t> bytes = build_font();
        auto face = FontFace::from_memory(bytes.data(), bytes.size());
        REQUIRE(face.has_value());
        fonts.set_primary(std::move(*face));
    }

    std::span<const char32_t> span() const { return {storage.data(), storage.size()}; }
};

ShapeInput input_for(std::span<const char32_t> text, const FontSet& fonts) {
    ShapeInput input;
    input.text = text;
    input.fonts = &fonts;
    input.script = Script::Latin;
    return input;
}

}  // namespace

TEST_CASE("text_shaping/cache: 未命中计数、存入后命中、空输入不入缓存") {
    Fixture fixture(U"A A");
    ShapeCache cache(8);

    const ShapeInput input = input_for(fixture.span(), fixture.fonts);
    CHECK(cache.find(input) == nullptr);
    CHECK(cache.misses() == 1);
    CHECK(cache.hits() == 0);

    CachedShape value;
    value.glyphs.resize(3);
    value.missing_glyphs = false;
    cache.store(input, value);
    CHECK(cache.size() == 1);

    const CachedShape* hit = cache.find(input);
    REQUIRE(hit != nullptr);
    CHECK(hit->glyphs.size() == 3);
    CHECK(cache.hits() == 1);
    CHECK(cache.misses() == 1);

    // 空文本：查算 miss，存是 no-op —— 否则空键会永久占一个坑
    const std::u32string empty;
    const ShapeInput empty_input = input_for({empty.data(), empty.size()}, fixture.fonts);
    CHECK(cache.find(empty_input) == nullptr);
    cache.store(empty_input, value);
    CHECK(cache.size() == 1);
}

TEST_CASE("text_shaping/cache: 键区分方向、脚本、特性、cluster 覆盖与字体链") {
    Fixture fixture(U"AB");
    const ShapeInput base = input_for(fixture.span(), fixture.fonts);
    const std::string key = ShapeCache::make_key(base);

    ShapeInput rtl = base;
    rtl.direction = Direction::RightToLeft;
    CHECK(ShapeCache::make_key(rtl) != key);

    ShapeInput han = base;
    han.script = Script::Han;
    CHECK(ShapeCache::make_key(han) != key);

    ShapeInput kerning = base;
    kerning.features = kFeatureKerning;
    CHECK(ShapeCache::make_key(kerning) != key);

    const std::vector<std::uint32_t> clusters{0, 0};
    ShapeInput merged = base;
    merged.clusters = {clusters.data(), clusters.size()};
    CHECK(ShapeCache::make_key(merged) != key);

    ShapeInput no_fonts = base;
    no_fonts.fonts = nullptr;
    CHECK(ShapeCache::make_key(no_fonts) != key);

    // 同一输入两次算出的键必须完全相同（否则缓存永远不命中）
    CHECK(ShapeCache::make_key(base) == key);
}

TEST_CASE("text_shaping/cache: LRU 淘汰最久未使用项") {
    ShapeCache cache(2);
    Fixture a(U"A");
    Fixture b(U"A ");
    Fixture c(U" A");

    const ShapeInput ia = input_for(a.span(), a.fonts);
    const ShapeInput ib = input_for(b.span(), b.fonts);
    const ShapeInput ic = input_for(c.span(), c.fonts);

    CachedShape value;
    value.glyphs.resize(1);
    cache.store(ia, value);
    cache.store(ib, value);
    REQUIRE(cache.size() == 2);

    REQUIRE(cache.find(ia) != nullptr);   // ia 变成最近使用
    cache.store(ic, value);               // 容量 2 → 淘汰最久未用的 ib
    CHECK(cache.size() == 2);
    CHECK(cache.find(ib) == nullptr);
    CHECK(cache.find(ia) != nullptr);
    CHECK(cache.find(ic) != nullptr);

    cache.set_capacity(1);
    CHECK(cache.size() == 1);
    cache.clear();
    CHECK(cache.size() == 0);
    CHECK(cache.hits() == 0);
    CHECK(cache.misses() == 0);
}

TEST_CASE("text_shaping/pipeline: shape_run 未命中整形、命中走缓存") {
    Fixture fixture(U"A A");
    ShapeCache cache(8);
    const ShapeInput input = input_for(fixture.span(), fixture.fonts);

    auto first = shape_run(input, &cache);
    REQUIRE(first.has_value());
    REQUIRE(first->glyphs.size() == 3);
    CHECK(cache.misses() == 1);
    CHECK(cache.size() == 1);

    auto second = shape_run(input, &cache);
    REQUIRE(second.has_value());
    CHECK(cache.hits() == 1);
    CHECK(second->glyphs.size() == first->glyphs.size());
    for (std::size_t i = 0; i < first->glyphs.size(); ++i) {
        CHECK(second->glyphs[i].glyph == first->glyphs[i].glyph);
        CHECK(second->glyphs[i].cluster == first->glyphs[i].cluster);
        CHECK(second->glyphs[i].advance_x == first->glyphs[i].advance_x);
        CHECK(second->glyphs[i].font == first->glyphs[i].font);
    }

    // purge_font 只清"用了该字体"的条目
    cache.purge_font(fixture.fonts.primary().identity());
    CHECK(cache.size() == 0);
    cache.purge_font(0xDEADBEEFull);
    CHECK(cache.size() == 0);
}

TEST_CASE("text_shaping/pipeline: shape_run 空文本成功、空字体报错") {
    Fixture fixture(U"A");
    ShapeCache cache(4);

    const std::u32string empty;
    auto out = shape_run(input_for({empty.data(), empty.size()}, fixture.fonts), &cache);
    REQUIRE(out.has_value());
    CHECK(out->glyphs.empty());
    CHECK(cache.size() == 0);

    ShapeInput no_fonts = input_for(fixture.span(), fixture.fonts);
    no_fonts.fonts = nullptr;
    auto failed = shape_run(no_fonts, &cache);
    REQUIRE_FALSE(failed.has_value());
    CHECK(failed.error() == ErrorCode::InvalidArgument);
}

TEST_CASE("text_shaping/pipeline: 整段整形给出整段码点下标与总步进") {
    Fixture fixture(U"A A");
    auto out = shape_text(fixture.span(), fixture.fonts);
    REQUIRE(out.has_value());
    REQUIRE(out->glyphs.size() == 3);
    CHECK(out->glyphs[0].cluster == 0);
    CHECK(out->glyphs[1].cluster == 1);
    CHECK(out->glyphs[2].cluster == 2);
    CHECK(total_advance_units(*out) == 600 + 250 + 600);
    CHECK(out->direction == Direction::LeftToRight);
    CHECK_FALSE(out->missing_glyphs);
}

TEST_CASE("text_shaping/pipeline: 中英混排的 run 归并保留绝对 cluster") {
    Fixture fixture(U"A\u4F60A");  // A你A：拉丁/Han/拉丁 → 3 个 run
    auto out = shape_text(fixture.span(), fixture.fonts);
    REQUIRE(out.has_value());
    REQUIRE(out->glyphs.size() == 3);
    CHECK(out->glyphs[0].cluster == 0);
    CHECK(out->glyphs[1].cluster == 1);   // Han 在合成字体缺字，但下标必须对
    CHECK(out->glyphs[2].cluster == 2);
    CHECK(out->missing_glyphs);           // 你 缺字
}

TEST_CASE("text_shaping/pipeline: RTL 段落倒序拼接 run，字形内 cluster 仍是逻辑下标") {
    Fixture fixture(U"\u05D0A");  // אA：希伯来 RTL + 拉丁 LTR，段落方向 RTL
    auto out = shape_text(fixture.span(), fixture.fonts);
    REQUIRE(out.has_value());
    REQUIRE(out->glyphs.size() == 2);
    CHECK(out->direction == Direction::RightToLeft);
    // 视觉顺序：拉丁 run 在前（logical index 1），希伯来 run 在后（index 0）
    CHECK(out->glyphs[0].cluster == 1);
    CHECK(out->glyphs[0].glyph == 1);
    CHECK(out->glyphs[1].cluster == 0);
    CHECK(out->missing_glyphs);
}

TEST_CASE("text_shaping/pipeline: 空文本成功，空字体链 InvalidArgument") {
    Fixture fixture(U"A");
    const std::u32string empty;

    auto ok = shape_text({empty.data(), empty.size()}, fixture.fonts);
    REQUIRE(ok.has_value());
    CHECK(ok->glyphs.empty());
    CHECK(ok->direction == Direction::LeftToRight);

    const FontSet no_fonts;
    auto failed = shape_text(fixture.span(), no_fonts);
    REQUIRE_FALSE(failed.has_value());
    CHECK(failed.error() == ErrorCode::InvalidArgument);
}

TEST_CASE("text_shaping/pipeline: FrameArena 提供的字形缓冲可复用") {
    Fixture fixture(U"A A");
    FrameArena arena(1024);
    ShapeCache cache(4);

    for (int frame = 0; frame < 3; ++frame) {
        arena.reset();
        auto out = shape_text(fixture.span(), fixture.fonts, &cache, arena.resource());
        REQUIRE(out.has_value());
        CHECK(out->glyphs.size() == 3);
        CHECK(total_advance_units(*out) == 1450);
    }
    CHECK(cache.size() == 1);  // 三帧同一段文本，只整形一次
}
