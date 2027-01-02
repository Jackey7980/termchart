// test_color_names.cpp —— 命名色轴首批（P3.1）的规格对拍
//
// 三道验收（§17.30 反偷懒纪律）：
//   1. 数量真：388 = CSS4 148 + xterm256 240，少一条即红；
//   2. 值真：抽样 16 条与 CSS 规范值 / xterm 索引公式逐字节一致；
//   3. 唯一名：同名不同值必须为 0（冲突登记口径，错误清单 A5）。
#include <doctest.h>

#include <cstdint>
#include <set>
#include <string>
#include <string_view>

#include "termchart/style/color_names.hpp"

namespace {

using termchart::style::kColorNames;
using termchart::style::kColorNameCount;
using termchart::style::find_color;

std::size_t count_family(std::string_view family) {
    std::size_t n = 0;
    for (const auto& c : kColorNames) {
        if (c.family == family) ++n;
    }
    return n;
}

}  // namespace

TEST_CASE("style/color_names: 数量真——388 = CSS4 148 + xterm256 240") {
    CHECK(kColorNameCount == 388);
    std::size_t css4 = 0;
    std::size_t xterm = 0;
    for (const auto& c : kColorNames) {
        if (c.family == "css4") ++css4;
        if (c.family == "xterm256") ++xterm;
    }
    CHECK(css4 == 148);  // CSS Color 4 §6.1 全部命名色（rebeccapurple 在内）
    CHECK(xterm == 240);  // 索引 16..255（0..15 是 ANSI 基色，归 ANSI16 族不在此轴）
    CHECK(css4 + xterm == kColorNameCount);
}

TEST_CASE("style/color_names: 值真——抽样 16 条对拍规格值") {
    struct Expect {
        std::string_view name;
        std::uint8_t r, g, b;
    };
    // CSS 侧 8 条取自 CSS Color 4 §6.1 规范表；xterm 侧 8 条来自索引公式。
    const Expect samples[] = {
        {"steelblue", 70, 130, 180}, {"rebeccapurple", 102, 51, 153},
        {"crimson", 220, 20, 60},    {"darkolivegreen", 85, 107, 47},
        {"teal", 0, 128, 128},       {"navajowhite", 255, 222, 173},
        {"slategray", 112, 128, 144}, {"whitesmoke", 245, 245, 245},
        {"xterm16", 0, 0, 0},        {"xterm21", 0, 0, 255},
        {"xterm160", 215, 0, 0},  {"xterm201", 255, 0, 255},
        {"xterm232", 8, 8, 8},       {"xterm244", 128, 128, 128},
        {"xterm255", 238, 238, 238}, {"xterm196", 255, 0, 0},
    };
    for (const auto& s : samples) {
        const auto* hit = find_color(s.name);
        REQUIRE_MESSAGE(hit != nullptr, "missing color: ", s.name);
        CHECK(hit->r == s.r);
        CHECK(hit->g == s.g);
        CHECK(hit->b == s.b);
    }
}

TEST_CASE("style/color_names: 唯一名与 fail-loud——未命中返回 nullptr") {
    std::set<std::string_view> names;
    for (const auto& c : kColorNames) {
        CHECK(c.name.size() > 0);
        CHECK(names.insert(c.name).second);  // 同名即红（冲突必须登记 conflicts）
        const bool rgb_ok = c.r <= 255 && c.g <= 255 && c.b <= 255;
        CHECK(rgb_ok);
    }
    CHECK(find_color("css4-nonexistent") == nullptr);
    CHECK(find_color("not-a-color") == nullptr);
    // 名字查得到就能渲染：steelblue 是真实 RGB。
    const auto* steel = find_color("steelblue");
    CHECK(steel->family == "css4");
}
