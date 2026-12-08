// test_script_analyzer.cpp —— 脚本判定 + run 切分
//
// 断言的都是"句子级可观察结果"：切出几个 run、每个 run 的脚本与方向、段落方向。
// 不去断言中性字符内部的逐码点归类 —— 那是实现细节，中性跟随规则一变就全红。
#include <doctest.h>

#include <span>
#include <string>
#include <vector>

#include "termchart/text_shaping/core/script.hpp"
#include "termchart/text_shaping/core/script_analyzer.hpp"

namespace {

using termchart::text_shaping::analyze_runs;
using termchart::text_shaping::Direction;
using termchart::text_shaping::is_rtl;
using termchart::text_shaping::paragraph_direction;
using termchart::text_shaping::script_bit;
using termchart::text_shaping::script_name;
using termchart::text_shaping::script_of;
using termchart::text_shaping::Script;
using termchart::text_shaping::TextRun;

std::vector<char32_t> u32(const std::u32string& text) { return {text.begin(), text.end()}; }

std::span<const char32_t> span_of(const std::vector<char32_t>& text) {
    return {text.data(), text.size()};
}

}  // namespace

TEST_CASE("text_shaping/script: 典型码点归类") {
    CHECK(script_of(U'A') == Script::Latin);
    CHECK(script_of(U'z') == Script::Latin);
    CHECK(script_of(U' ') == Script::Common);
    CHECK(script_of(U'1') == Script::Common);
    CHECK(script_of(U'\u4F60') == Script::Han);        // 你
    CHECK(script_of(U'\u3042') == Script::Hiragana);   // あ
    CHECK(script_of(U'\uAC00') == Script::Hangul);     // 가
    CHECK(script_of(U'\u05D0') == Script::Hebrew);     // א
    CHECK(script_of(U'\u0627') == Script::Arabic);     // ا
    CHECK(script_of(U'\u0301') == Script::Inherited);  // 组合尖音符
    CHECK(script_of(U'\U0001F600') == Script::Common); // emoji
    CHECK(script_of(U'\U000E0001') == Script::Unknown);// 未分配

    CHECK(is_rtl(Script::Hebrew));
    CHECK(is_rtl(Script::Arabic));
    CHECK_FALSE(is_rtl(Script::Latin));
    CHECK_FALSE(is_rtl(Script::Common));

    CHECK(script_name(Script::Han) == std::string_view("Han"));
    CHECK(script_name(Script::Unknown) == std::string_view("Unknown"));

    // coverage 位图：同一脚本恒同位、不同脚本不撞位。
    CHECK(script_bit(Script::Latin) == script_bit(Script::Latin));
    CHECK((script_bit(Script::Latin) & script_bit(Script::Han)) == 0);
    CHECK((script_bit(Script::Hebrew) | script_bit(Script::Arabic)) != 0);
}

TEST_CASE("text_shaping/analyzer: 空输入不切出 run") {
    CHECK(analyze_runs({}).empty());
    CHECK(paragraph_direction({}) == Direction::LeftToRight);
}

TEST_CASE("text_shaping/analyzer: 纯拉丁带空格仍是一个 run") {
    const auto text = u32(U"hello world");
    const auto runs = analyze_runs(span_of(text));
    REQUIRE(runs.size() == 1);
    CHECK(runs[0].begin == 0);
    CHECK(runs[0].end == text.size());
    CHECK(runs[0].script == Script::Latin);
    CHECK(runs[0].direction == Direction::LeftToRight);
    CHECK(runs[0].length() == text.size());
}

TEST_CASE("text_shaping/analyzer: 中英混排按脚本切两段") {
    const auto mixed = u32(U"\u4F60\u597Dabc");  // 你好abc
    const auto runs = analyze_runs(span_of(mixed));
    REQUIRE(runs.size() == 2);
    CHECK(runs[0].script == Script::Han);
    CHECK(runs[0].begin == 0);
    CHECK(runs[0].end == 2);
    CHECK(runs[1].script == Script::Latin);
    CHECK(runs[1].begin == 2);
    CHECK(runs[1].end == 5);
    CHECK(runs[0].direction == Direction::LeftToRight);
    CHECK(runs[1].direction == Direction::LeftToRight);

    const auto reversed = u32(U"abc\u4F60\u597D");
    const auto reversed_runs = analyze_runs(span_of(reversed));
    REQUIRE(reversed_runs.size() == 2);
    CHECK(reversed_runs[0].script == Script::Latin);
    CHECK(reversed_runs[1].script == Script::Han);
}

TEST_CASE("text_shaping/analyzer: 纯数字保持 LTR（Common 不继承成 RTL）") {
    const auto digits = u32(U"123 456");
    const auto runs = analyze_runs(span_of(digits));
    REQUIRE(runs.size() == 1);
    CHECK(runs[0].direction == Direction::LeftToRight);
    CHECK(paragraph_direction(span_of(digits)) == Direction::LeftToRight);
}

TEST_CASE("text_shaping/analyzer: 希伯来与拉丁混排的方向与段落方向") {
    const auto rtl_first = u32(U"\u05D0a");  // אa
    const auto runs = analyze_runs(span_of(rtl_first));
    REQUIRE(runs.size() == 2);
    CHECK(runs[0].script == Script::Hebrew);
    CHECK(runs[0].direction == Direction::RightToLeft);
    CHECK(runs[1].script == Script::Latin);
    CHECK(runs[1].direction == Direction::LeftToRight);
    CHECK(paragraph_direction(span_of(rtl_first)) == Direction::RightToLeft);

    const auto ltr_first = u32(U"a\u05D0");  // aא
    CHECK(paragraph_direction(span_of(ltr_first)) == Direction::LeftToRight);
    CHECK(analyze_runs(span_of(ltr_first)).size() == 2);
}

TEST_CASE("text_shaping/analyzer: 希伯来里的数字夹在中间归 LTR 段") {
    const auto text = u32(U"\u05D0 1");  // א 1
    const auto runs = analyze_runs(span_of(text));
    REQUIRE(runs.size() == 2);
    CHECK(runs[0].script == Script::Hebrew);
    CHECK(runs[0].direction == Direction::RightToLeft);
    CHECK(runs[0].begin == 0);
    CHECK(runs[0].end == 1);
    // 空格与数字：左侧 RTL、右侧无强字符 → 中性按"两侧都是 RTL"才算 RTL，故为 LTR
    CHECK(runs[1].direction == Direction::LeftToRight);
    CHECK(runs[1].begin == 1);
    CHECK(runs[1].end == 3);
}

TEST_CASE("text_shaping/analyzer: run 首尾相接且覆盖全段") {
    const std::u32string text = U"a\u4F60 \u05D0b1";  // a你 אb1
    const auto codepoints = u32(text);
    const auto runs = analyze_runs(span_of(codepoints));
    REQUIRE_FALSE(runs.empty());

    std::size_t cursor = 0;
    for (const TextRun& run : runs) {
        CHECK(run.begin == cursor);   // 无空洞
        CHECK(run.end > run.begin);   // 无空 run
        cursor = run.end;
    }
    CHECK(cursor == codepoints.size());  // 无遗漏
}
