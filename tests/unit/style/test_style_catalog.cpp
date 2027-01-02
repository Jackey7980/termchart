// test_style_catalog.cpp —— §5 样式预设目录（20 家族 1,221 条）机检
//
// 三道验收：1,221 逐家族可数（A81..T40）、编号唯一、与 golden 逐字节一致。
#include <doctest.h>

#include <array>
#include <fstream>
#include <set>
#include <string>

#include "termchart/style/style_catalog.hpp"

namespace {

using namespace termchart::style;

}  // namespace

TEST_CASE("style_catalog/base: 1221 条逐家族可数（§5）") {
    CHECK(kStylePresetCount == 1221);
    const std::array<std::size_t, 20> expected{
        81, 60, 80, 90, 120, 90, 80, 80, 60, 60,
        50, 50, 50, 40, 40, 40, 30, 30, 50, 40};
    std::array<std::size_t, 20> got{};
    std::set<std::string_view> codes;
    for (const StylePreset& s : kStylePresets) {
        const auto f = static_cast<std::size_t>(s.family);
        REQUIRE(f < 20);
        ++got[f];
        CHECK(codes.insert(s.code).second);
        CHECK_FALSE(s.name.empty());
    }
    CHECK(got == expected);
}

TEST_CASE("style_catalog/lookup: 按编号查真样式，未命中返回 nullptr（fail-loud）") {
    const auto* a01 = find_style_preset("A01");
    REQUIRE(a01 != nullptr);
    CHECK(a01->name == "sketch");
    CHECK(a01->family == StyleFamily::Handdrawn);
    const auto* t40 = find_style_preset("T40");
    REQUIRE(t40 != nullptr);
    CHECK(t40->family == StyleFamily::Astronomy);
    CHECK(find_style_preset("Z99") == nullptr);
    CHECK(find_style_preset("") == nullptr);
}

TEST_CASE("style_catalog/golden: 1221 条样式参数与 golden 逐字节一致") {
    std::ifstream f(std::string("tests/golden/style_catalog.txt"));
    if (!f.is_open()) f.open(std::string("../../tests/golden/style_catalog.txt"));    // cwd=build/ninja
    if (!f.is_open()) f.open(std::string("../../../tests/golden/style_catalog.txt"));  // cwd=build/ninja/tests
    REQUIRE(f.is_open());
    std::size_t n = 0;
    std::string line;
    for (const StylePreset& s : kStylePresets) {
        REQUIRE(static_cast<bool>(std::getline(f, line)));
        CHECK(line == std::string(s.code) + " " + std::string(s.name) + " " + std::string(s.params));
        ++n;
    }
    CHECK(n == 1221);
    CHECK_FALSE(static_cast<bool>(std::getline(f, line)));
}
