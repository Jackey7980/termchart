// test_cluster_width.cpp —— 簇宽真值 + 整形输出里的簇度量（S1.6 / S1.7）
//
// 这组断言锁住"1.5.7 七条规则"的**优先级**：一条链上走错一步就会让整行错位
// （emoji 家族算成 6 格、旗标算成 4 格、缺字撑成 2 格）。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "termchart/font/font_face.hpp"
#include "termchart/font/font_set.hpp"
#include "termchart/text_shaping/cluster_width.hpp"
#include "termchart/text_shaping/pipeline/shape_pipeline.hpp"
#include "termchart/util/wcwidth.hpp"
#include "unit/font/synthetic_font.hpp"

using namespace termchart;
using namespace termchart::text_shaping;

namespace {

ClusterWidth width_of(std::span<const char32_t> text, bool missing = false,
                      std::uint8_t probed = 0) {
    return cluster_cell_width(text, missing, probed);
}

template <std::size_t N>
ClusterWidth width_of_array(const char32_t (&arr)[N], bool missing = false,
                            std::uint8_t probed = 0) {
    return width_of(std::span<const char32_t>(arr, N), missing, probed);
}

}  // namespace

TEST_CASE("text_shaping/cluster_width: 规则 5 基字决定宽度") {
    const char32_t ascii[] = {U'A'};
    const char32_t cjk[] = {U'\u4E2D'};
    const char32_t combining[] = {U'e', 0x0301u};  // e + 组合尖音符
    const char32_t lone_mark[] = {0x0301u};

    const ClusterWidth a = width_of_array(ascii);
    CHECK(a.cell_width == 1);
    CHECK((a.flags & kClusterWide) == 0);

    const ClusterWidth c = width_of_array(cjk);
    CHECK(c.cell_width == 2);
    CHECK((c.flags & kClusterWide) != 0);

    // 组合序列是 1 格，不是"基字 + 组合记号"的 2 格。
    CHECK(width_of_array(combining).cell_width == 1);
    // 孤立组合记号宽 0。
    CHECK(width_of_array(lone_mark).cell_width == 0);
}

TEST_CASE("text_shaping/cluster_width: 规则 1 ZWJ 家族是 2 格不是 6 格") {
    const char32_t family[] = {0x1F468u, 0x200Du, 0x1F469u, 0x200Du, 0x1F467u};
    const ClusterWidth w = width_of_array(family);
    CHECK(w.cell_width == 2);
    CHECK((w.flags & kClusterEmoji) != 0);
    CHECK((w.flags & kClusterWide) != 0);

    // ZWJ 优先于基字判定：即便基字本身是窄的（U+2764 ❤），含 ZWJ 也按 2 格。
    const char32_t heart_zwj[] = {0x2764u, 0x200Du, 0x1F525u};
    CHECK(width_of_array(heart_zwj).cell_width == 2);
}

TEST_CASE("text_shaping/cluster_width: 规则 2 旗标成对才是 2 格") {
    const char32_t flag[] = {0x1F1E8u, 0x1F1F3u};  // 🇨🇳
    CHECK(width_of_array(flag).cell_width == 2);

    // 单个旗标不是"一对"：按基字宽度（2）算，但**不带** emoji 标志位时
    // 仍应稳定输出 2（地区旗标在多数终端里是宽的）。
    const char32_t single[] = {0x1F1E8u};
    CHECK(width_of_array(single).cell_width == 2);

    // 三个旗标 = 一对 + 一个；簇内出现两对仍只算 2 格（不会累加成 4/6）。
    const char32_t triple[] = {0x1F1E8u, 0x1F1F3u, 0x1F1EFu};
    CHECK(width_of_array(triple).cell_width == 2);
}

TEST_CASE("text_shaping/cluster_width: 规则 3 / 4 vs16 与肤色修饰") {
    const char32_t heart_vs16[] = {0x2764u, 0xFE0Fu};      // ❤️
    const char32_t thumb_tone[] = {0x1F44Du, 0x1F3FDu};    // 👍🏽

    const ClusterWidth heart = width_of_array(heart_vs16);
    CHECK(heart.cell_width == 2);
    CHECK((heart.flags & kClusterEmoji) != 0);

    const ClusterWidth thumb = width_of_array(thumb_tone);
    CHECK(thumb.cell_width == 2);
    CHECK((thumb.flags & kClusterEmoji) != 0);
}

TEST_CASE("text_shaping/cluster_width: 规则 6 缺字不撑宽") {
    const char32_t cjk[] = {U'\u4E2D'};
    CHECK(width_of_array(cjk).cell_width == 2);
    // 缺字回退成方块：占 1 格，且不能带 kClusterWide（否则对齐按 2 格算会串位）。
    const ClusterWidth miss = width_of_array(cjk, true);
    CHECK(miss.cell_width == 1);
    CHECK((miss.flags & kClusterWide) == 0);

    const char32_t ascii[] = {U'A'};
    CHECK(width_of_array(ascii, true).cell_width == 1);
}

TEST_CASE("text_shaping/cluster_width: 规则 7 实测值覆盖规范表") {
    const char32_t cjk[] = {U'\u4E2D'};
    // 某些 Windows 控制台把 CJK 渲染成 1 格：实测优先。
    const ClusterWidth one = width_of_array(cjk, false, 1);
    CHECK(one.cell_width == 1);
    CHECK((one.flags & kClusterWide) == 0);

    // 某些终端给 emoji 4 格（双宽字体 + 双格 padding），也照单接受。
    const char32_t family[] = {0x1F468u, 0x200Du, 0x1F469u};
    CHECK(width_of_array(family, false, 4).cell_width == 4);
    // probed = 0 表示"没测到"，必须回退规范表而不是当 0 宽。
    CHECK(width_of_array(family, false, 0).cell_width == 2);
}

TEST_CASE("text_shaping/cluster_width: 空簇宽 0（不 panic、不返回 1）") {
    CHECK(width_of(std::span<const char32_t>()).cell_width == 0);
}

TEST_CASE("text_shaping/cluster_width: 与 util 的单码点宽度在非 emoji 输入上一致") {
    // 两处实现的分工：util 回答"码点多宽"，本层回答"簇多宽"并补 emoji 规则。
    // 非 emoji 输入上二者必须给出同一个数，否则下游会出现两套宽度。
    const std::array<char32_t, 6> samples{U'A', U'Z', U'\u4E2D', U'\u3042', U' ', U'0'};
    for (char32_t cp : samples) {
        const std::array<char32_t, 1> one{cp};
        const int util_w = util::codepoint_width(cp);
        CHECK(width_of(std::span<const char32_t>(one)).cell_width ==
              (util_w == 2 ? 2 : (util_w <= 0 ? 0 : 1)));
    }
}

namespace {

struct Fixture {
    font::FontSet fonts;

    Fixture() {
        const std::vector<std::uint8_t> bytes = termchart::testing::build_font();
        auto face = font::FontFace::from_memory(bytes.data(), bytes.size());
        REQUIRE(face.has_value());
        fonts.set_primary(std::move(*face));
    }
};

}  // namespace

TEST_CASE("text_shaping/pipeline: ShapeOutput 带簇度量且按簇分组") {
    Fixture fixture;

    // "A" + "e" + 组合尖音符：3 个码点、2 个簇（A / é）。
    const std::vector<char32_t> text{U'A', U'e', 0x0301u};
    auto out = shape_text(std::span<const char32_t>(text), fixture.fonts);
    REQUIRE(out.has_value());
    CHECK(out->glyphs.size() == 3);
    REQUIRE(out->clusters.size() == 2);
    CHECK(out->clusters[0].glyph_count == 1);
    CHECK(out->clusters[1].glyph_count == 2);
    CHECK(out->clusters[1].codepoint == 1);
    // 合成字体里没有组合记号 → 规则 6 生效：簇宽 1（缺字不许撑成 2 格）。
    CHECK(out->clusters[1].cell_width == 1);

    // ZWJ 家族：1 个簇 3 个字形，codepoint 指向簇首。
    const std::vector<char32_t> emoji{0x1F468u, 0x200Du, 0x1F469u};
    auto shaped = shape_text(std::span<const char32_t>(emoji), fixture.fonts);
    REQUIRE(shaped.has_value());
    REQUIRE(shaped->clusters.size() == 1);
    CHECK(shaped->clusters[0].glyph_count == 3);
    CHECK(shaped->clusters[0].codepoint == 0);
    // 缺 3 个字形 → 规则 6 兜成 1 格（而不是规则 1 的 2 格）。
    CHECK(shaped->clusters[0].cell_width == 1);
}
