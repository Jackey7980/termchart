// test_symbol_catalog.cpp —— §20.7 数学符号与命令表（2,022 真项）机检
//
// 三道验收：实分配 1,812 码位 + 210 TeX 命令逐块可数；未分配码位不计；
// 按码位/命令 fail-loud 查询；2,022 行 golden 逐字节一致。
#include <doctest.h>

#include <array>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>

#include "termchart/style/symbol_catalog.hpp"

namespace {

using namespace termchart::style;

}  // namespace

TEST_CASE("symbol_catalog/base: 2022 条逐块可数、未分配不计（§20.7）") {
    CHECK(kSymbolCatalogCount == 2022);
    const std::array<std::size_t, 6> expected{996, 256, 48, 256, 256, 210};
    std::array<std::size_t, 6> got{};
    std::set<std::uint32_t> cps;
    std::set<std::string_view> cmds;
    for (const SymbolEntry& s : kSymbolCatalog) {
        const auto f = static_cast<std::size_t>(s.family);
        REQUIRE(f < 6);
        ++got[f];
        if (s.cp != 0) {
            CHECK(cps.insert(s.cp).second);  // 码位唯一
            CHECK(s.command.empty());
        } else {
            CHECK(cmds.insert(s.command).second);  // 命令唯一
            CHECK_FALSE(s.command.empty());
        }
    }
    CHECK(got == expected);
    // 纪律 3：未分配码位不计（U+1D400–1D7FF 中 28 个未分配，逐一抽查）
    CHECK(find_symbol(0x1D400) != nullptr);
    for (const std::uint32_t cp : {0x1D455u, 0x1D49Du, 0x1D4A0u, 0x1D4A1u, 0x1D4A3u,
                                   0x1D4A4u, 0x1D4A7u, 0x1D4A8u, 0x1D4ADu, 0x1D4BAu}) {
        CHECK(find_symbol(cp) == nullptr);
    }
}

TEST_CASE("symbol_catalog/lookup: 码位与 TeX 命令 fail-loud 查询") {
    const auto* a = find_symbol(0x1D400);
    REQUIRE(a != nullptr);
    CHECK(a->family == SymbolFamily::MathAlphanumeric);
    const auto* sum = find_symbol(0x2211);
    REQUIRE(sum != nullptr);
    CHECK(find_symbol(0x0041) == nullptr);  // 拉丁 A 不在本轴

    const auto* alpha = find_tex_command("\\alpha");
    REQUIRE(alpha != nullptr);
    CHECK(alpha->name == "alpha");
    const auto* frac = find_tex_command("\\frac");
    REQUIRE(frac != nullptr);
    CHECK(find_tex_command("\\unknowncmd") == nullptr);
}

TEST_CASE("symbol_catalog/golden: 2022 行与 golden 逐字节一致") {
    std::ifstream f(std::string("tests/golden/symbol_catalog.txt"));
    if (!f.is_open()) f.open(std::string("../../tests/golden/symbol_catalog.txt"));    // cwd=build/ninja
    if (!f.is_open()) f.open(std::string("../../../tests/golden/symbol_catalog.txt"));  // cwd=build/ninja/tests
    REQUIRE(f.is_open());
    std::size_t n = 0;
    std::string line;
    for (const SymbolEntry& s : kSymbolCatalog) {
        REQUIRE(static_cast<bool>(std::getline(f, line)));
        char buf[256];
        std::string expected;
        if (s.cp != 0) {
            std::snprintf(buf, sizeof(buf), "U+%04X %s", s.cp, std::string(s.name).c_str());
            expected = buf;
        } else {
            std::snprintf(buf, sizeof(buf), "TEX %s %s", std::string(s.command).c_str(),
                          std::string(s.tex).c_str());
            expected = buf;
        }
        CHECK(line == expected);
        ++n;
    }
    CHECK(n == 2022);
    CHECK_FALSE(static_cast<bool>(std::getline(f, line)));
}
