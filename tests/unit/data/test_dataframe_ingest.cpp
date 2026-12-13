// dataframe_ingest —— ingest(RawTable) → data(DataFrame) 唯一桥的回归测试
//
// 守三件事：
//   1. CSV 走 ingest 的严格 lexer 后，Cell 语义与宽容读取器 parse_dataframe 完全一致；
//   2. 空单元格/null 落到 Empty+Missing，不丢信息；
//   3. 桥本身不额外改写 token（列名、原文、单位原样传递）。
#include <doctest.h>

#include <string>

#include "termchart/data/frame/dataframe.hpp"
#include "termchart/data/frame/dataframe_ingest.hpp"
#include "termchart/ingest/ingest.hpp"

using namespace termchart;

TEST_CASE("data::read_csv 经 ingest 桥产出带类型的 DataFrame") {
    const auto frame = data::read_csv("a,b\n1,2.5\n3,hello\n");
    REQUIRE(frame.has_value());
    CHECK(frame->headers.size() == 2);
    CHECK(frame->headers[0] == "a");
    CHECK(frame->row_count == 2);
    CHECK(frame->columns[0][0].is_numeric());
    CHECK(frame->columns[0][0].num == doctest::Approx(1.0));
    CHECK(frame->columns[0][1].num == doctest::Approx(3.0));
    CHECK(frame->columns[1][1].is_text());
    CHECK(frame->columns[1][1].raw == "hello");
}

TEST_CASE("data::read_csv 空单元格记 Empty + Missing") {
    const auto frame = data::read_csv("a,b\n1,\n");
    REQUIRE(frame.has_value());
    CHECK(frame->columns[1][0].type == data::CellType::Empty);
    CHECK(data::has_cell_flag(frame->columns[1][0].flags, data::CellFlag::Missing));
}

TEST_CASE("data::read_csv 与宽容解析器口径一致（脏数值/单位/原文）") {
    // 带分隔符的脏数值必须加引号，否则按 RFC 4180 会切成两个字段（那是列数错位，不是脏值）。
    const std::string csv = "v\n\"$1,200\"\n15%\nunknown\n";
    const auto strict = data::read_csv(csv);
    const data::DataFrame lenient = data::parse_dataframe(csv);
    REQUIRE(strict.has_value());
    REQUIRE(strict->columns.size() == lenient.columns.size());
    REQUIRE(strict->row_count == lenient.row_count);
    for (std::size_t r = 0; r < strict->row_count; ++r) {
        const data::Cell& a = strict->columns[0][r];
        const data::Cell& b = lenient.columns[0][r];
        CHECK(a.type == b.type);
        CHECK(a.flags == b.flags);
        CHECK(a.raw == b.raw);
        CHECK(a.unit == b.unit);
        if (a.is_numeric()) {
            CHECK(a.num == doctest::Approx(b.num));
        }
    }
}

TEST_CASE("data::read_csv 空输入返回空表") {
    const auto frame = data::read_csv("");
    REQUIRE(frame.has_value());
    CHECK(frame->row_count == 0);
    CHECK(frame->columns.empty());
}

TEST_CASE("data::dataframe_from_raw_table 保留列名顺序与拼接原文") {
    const auto table = ingest::csv_to_table("x;y\n1;2\n", ingest::CsvAdapterOptions{.delimiter = ';'});
    REQUIRE(table.has_value());
    const data::DataFrame frame = data::dataframe_from_raw_table(*table);
    REQUIRE(frame.headers.size() == 2);
    CHECK(frame.headers[0] == "x");
    CHECK(frame.headers[1] == "y");
    CHECK(frame.row_count == 1);
    CHECK(frame.columns[0][0].num == doctest::Approx(1.0));
    CHECK(frame.columns[1][0].num == doctest::Approx(2.0));
}

TEST_CASE("data::read_csv 未闭合引号报格式错误而不是静默出表") {
    const auto frame = data::read_csv("a,b\n\"unterminated,1\n");
    CHECK(frame.has_value() == false);
}
