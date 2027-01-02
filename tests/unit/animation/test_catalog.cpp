// test_catalog.cpp —— §7.1 动画目录（312 基础项 / 1,028 catalog 记录）机检
//
// 真源：设计正本 §7.1 12 张基础表，由 tools/gen_animation_catalog.py 逐条抽取。
// 三道验收（B14 计数口径 + §17.30 反偷懒）：
//   1. 312 基础项逐组可数、编号与动词名唯一；
//   2. 维度展开恰为 1,028 条记录，逐组展开数与 §7.1 表一致；
//   3. 1,028 条与 tests/golden/animation_catalog.txt 逐字节一致。
#include <doctest.h>

#include <array>
#include <fstream>
#include <set>
#include <string>
#include <string_view>

#include "termchart/animation/catalog.hpp"

namespace {

using namespace termchart::animation;

}  // namespace

TEST_CASE("catalog/base: 312 基础项逐组可数（§7.1）") {
    CHECK(kVerbBaseCount == 312);
    CHECK(kVerbRecordCount == 1028);
    const std::array<std::size_t, 12> expected{40, 20, 30, 30, 30, 20, 30, 40, 20, 20, 20, 12};
    std::array<std::size_t, 12> got{};
    std::set<std::string_view> codes;
    std::set<std::pair<VerbGroup, std::string_view>> names;  // 同组内唯一（跨组可同名，如 A/B 组 fade）
    for (const VerbBase& v : kVerbBases) {
        const auto g = static_cast<std::size_t>(v.group);
        REQUIRE(g < 12);
        ++got[g];
        CHECK(codes.insert(v.code).second);  // 编号唯一
        CHECK(names.insert({v.group, v.name}).second);  // 组内动词名唯一
        CHECK_FALSE(v.op.empty());
    }
    CHECK(got == expected);
    for (std::size_t g = 0; g < 12; ++g) {
        CHECK(group_variants(static_cast<VerbGroup>(g)) > 0);
    }
    CHECK(group_variants(VerbGroup::A) == 4);
    CHECK(group_variants(VerbGroup::H) == 5);
    CHECK(group_variants(VerbGroup::K) == 3);
}

TEST_CASE("catalog/lookup: 按编号查真动词，未命中返回 nullptr（fail-loud）") {
    const auto* a01 = find_verb_base("A01");
    REQUIRE(a01 != nullptr);
    CHECK(a01->name == "grow");
    CHECK(a01->group == VerbGroup::A);
    const auto* l12 = find_verb_base("L12");
    REQUIRE(l12 != nullptr);
    CHECK(l12->group == VerbGroup::L);
    CHECK(find_verb_base("Z99") == nullptr);
    CHECK(find_verb_base("") == nullptr);
}

TEST_CASE("catalog/records: 312 × 维度展开恰为 1,028 条，逐组计数对齐") {
    std::array<std::size_t, 12> got{};
    std::size_t total = 0;
    std::set<std::string> ids;
    for_each_verb_record([&](std::size_t idx, std::string_view code, const VerbBase& v, std::string_view variant) {
        CHECK(idx == total);
        ++got[static_cast<std::size_t>(v.group)];
        const std::string id = std::string(code) + "-" + std::string(variant);
        CHECK(ids.insert(id).second);
        ++total;
    });
    CHECK(total == 1028);
    const std::array<std::size_t, 12> expected{160, 80, 60, 60, 120, 40, 60, 200, 80, 60, 60, 48};
    CHECK(got == expected);
}

TEST_CASE("catalog/golden: 1,028 条记录清单与 golden 逐字节一致") {
    std::ifstream f(std::string("tests/golden/animation_catalog.txt"));
    if (!f.is_open()) f.open(std::string("../../tests/golden/animation_catalog.txt"));    // cwd=build/ninja
    if (!f.is_open()) f.open(std::string("../../../tests/golden/animation_catalog.txt"));  // cwd=build/ninja/tests
    REQUIRE(f.is_open());
    std::size_t lines = 0;
    std::string line;
    for_each_verb_record([&](std::size_t, std::string_view code, const VerbBase& v, std::string_view variant) {
        REQUIRE(static_cast<bool>(std::getline(f, line)));
        const std::string expected = std::string(code) + "-" + std::string(variant) + " " +
                                     std::string(v.name) + " " + std::string(variant);
        CHECK(line == expected);
        ++lines;
    });
    CHECK(lines == 1028);
    CHECK_FALSE(static_cast<bool>(std::getline(f, line)));  // 无多余行
}
