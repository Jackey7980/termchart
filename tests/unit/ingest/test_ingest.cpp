// tests/unit/ingest/test_ingest.cpp —— L02_ingest 全量单元测试
//
// 覆盖口径：模型强持有/列长不变量、CSV/JSON 适配器、类型推断、UTC 时间、
// 缺失检测、schema 双模式、流水线短路、流式滑动窗口、扩展点显式 Unsupported。
#include <doctest.h>

#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "termchart/ingest/ingest.hpp"
#include "termchart/io/memory_stream.hpp"

using namespace termchart;
using namespace termchart::ingest;

namespace {

std::vector<std::string> texts_of(const RawTable& table, std::size_t column) {
    std::vector<std::string> out;
    for (std::size_t row = 0; row < table.rows(); ++row) {
        out.push_back(table.column(column).text_at(row));
    }
    return out;
}

}  // namespace

TEST_CASE("ingest: RawTable 按行 append、强持有内存与列长不变量") {
    RawTable table;
    REQUIRE(table.set_columns({"name", "value"}).has_value());
    std::string source = "alpha";
    CHECK(table.append_row(std::vector<std::string>{source, "1"}).has_value());
    source = "beta";  // 源被改写，表内必须是自己的拷贝
    CHECK(table.append_row(std::vector<std::string>{source, "2"}).has_value());
    const auto bad = table.append_row(std::vector<std::string>{"only-one"});
    CHECK_FALSE(bad.has_value());  // 列数不符：表不变，且能拿到期望/实收
    CHECK(bad.error().code == AppendError::ColumnCountMismatch);
    CHECK(bad.error().expected == 2);
    CHECK(bad.error().received == 1);

    CHECK(table.rows() == 2);
    CHECK(table.cols() == 2);
    CHECK(table.aligned());
    CHECK(table.column("name")->text_at(0) == "alpha");
    CHECK(table.column(1).text_at(1) == "2");
    CHECK(table.column_index("value") == std::optional<std::size_t>{1});
    CHECK_FALSE(table.column_index("nope").has_value());  // 统一的"找不到"表示
    CHECK(table.column(99).name().empty());  // 越界安全
    CHECK_FALSE(table.column("nope"));

    CHECK(table.append_null_row().has_value());
    CHECK(table.rows() == 3);
    CHECK(table.column(0).is_null(2));
    CHECK(table.aligned());
}

TEST_CASE("ingest: RawColumn typed 物化保留 dtype 且释放字符串缓冲") {
    RawColumn column("age");
    CHECK(column.push("12") == ErrorCode::Ok);
    CHECK(column.push_null() == ErrorCode::Ok);
    CHECK(column.push("not-a-number") == ErrorCode::Ok);
    InferOptions options;
    options.missing.extra_tokens.push_back("not-a-number");
    REQUIRE(materialize_column(column, RawDtype::Int64, options, false) == ErrorCode::Ok);
    CHECK(column.dtype() == RawDtype::Int64);
    CHECK(column.size() == 3);
    CHECK(column.int_at(0) == std::optional<std::int64_t>{12});
    CHECK_FALSE(column.int_at(1).has_value());
    CHECK_FALSE(column.int_at(2).has_value());

    RawColumn times("ts");
    CHECK(times.push("2024-01-02T03:04:05Z") == ErrorCode::Ok);
    REQUIRE(materialize_column(times, RawDtype::DateTime) == ErrorCode::Ok);
    CHECK(times.dtype() == RawDtype::DateTime);
    CHECK(times.int_at(0).has_value());

    RawColumn strict;
    CHECK(strict.push("oops") == ErrorCode::Ok);
    CHECK(materialize_column(strict, RawDtype::Int64, {}, true) == ErrorCode::ParseError);
}

TEST_CASE("ingest: CSV 适配器认表头、引号换行与缺值") {
    const std::string csv =
        "name,note,value\r\n"
        "a,\"line1\nline2\",1\r\n"
        "b,NA,2\r\n";
    const auto table = csv_to_table(csv);
    REQUIRE(table.has_value());
    CHECK(table->rows() == 2);
    CHECK(table->cols() == 3);
    CHECK(table->aligned());
    CHECK(texts_of(*table, 0) == std::vector<std::string>{"a", "b"});
    CHECK(table->column(1).text_at(0) == "line1\nline2");  // 强持有跨行字段
    CHECK(table->column(2).text_at(1) == "2");

    const auto no_header = csv_to_table("1,2\n3,4", CsvAdapterOptions{',', '"', false});
    REQUIRE(no_header.has_value());
    CHECK(no_header->column(0).name() == "col0");
    CHECK(no_header->column(1).name() == "col1");
    CHECK(no_header->rows() == 2);
}

TEST_CASE("ingest: JSON 适配器缺字段补齐且列长恒等") {
    const std::string json =
        R"([{"a":1,"b":"x"},{"a":2,"c":true},{"b":null}])";
    const auto table = json_to_table(json);
    REQUIRE(table.has_value());
    CHECK(table->rows() == 3);
    CHECK(table->cols() == 3);
    CHECK(table->aligned());
    CHECK(table->column_index("c") == std::optional<std::size_t>{2});
    CHECK(table->column(0).text_at(0) == "1.000000");
    CHECK(table->column(2).is_null(0));  // 第一行缺 c
    CHECK(table->column(2).text_at(1) == "true");
    CHECK(table->column(1).is_null(2));  // 显式 null

    const auto scalars = json_to_table("[1,2,3]");
    REQUIRE(scalars.has_value());
    CHECK(scalars->cols() == 1);
    CHECK(scalars->rows() == 3);
    CHECK(scalars->column(0).name() == "value");
}

TEST_CASE("ingest: 类型推断抽样与状态机覆盖 bool/int/float/string") {
    CHECK(infer_one("true") == RawDtype::Bool);
    CHECK(infer_one("No") == RawDtype::Bool);
    CHECK(infer_one("42") == RawDtype::Int64);
    CHECK(infer_one("-17") == RawDtype::Int64);
    CHECK(infer_one("3.14") == RawDtype::Float64);
    CHECK(infer_one("2.5e3") == RawDtype::Float64);
    CHECK(infer_one("abc") == RawDtype::String);
    CHECK(infer_one("") == RawDtype::Null);
    CHECK(infer_one("NA") == RawDtype::Null);
    CHECK(infer_one("1e") == RawDtype::String);
    CHECK(infer_one("0x10") == RawDtype::String);

    RawColumn column;
    for (int i = 0; i < 2000; ++i) CHECK(column.push(std::to_string(i)) == ErrorCode::Ok);
    CHECK(column.push("not-a-number") == ErrorCode::Ok);  // 超出抽样 1000 行，不影响推断
    CHECK(infer_dtype(column) == RawDtype::Int64);
    InferOptions small;
    small.sample_rows = 3000;
    CHECK(infer_dtype(column, small) == RawDtype::String);
}

TEST_CASE("ingest: 时间统一 UTC（无时区/Z/偏移/epoch）") {
    const auto plain = parse_datetime_utc("2024-01-02 03:04:05");
    CHECK(plain.ok);
    CHECK(plain.millis_utc == parse_datetime_utc("2024-01-02T03:04:05Z").millis_utc);
    const auto shifted = parse_datetime_utc("2024-01-02T11:04:05+08:00");
    CHECK(shifted.ok);
    CHECK(shifted.millis_utc == plain.millis_utc);
    const auto epoch = parse_datetime_utc("1704164645");
    CHECK(epoch.ok);
    CHECK(epoch.millis_utc == 1704164645000LL);
    const auto leap = parse_datetime_utc("2024-02-29");
    CHECK(leap.ok);
    CHECK_FALSE(parse_datetime_utc("2023-02-29").ok);
    CHECK(looks_like_datetime("2024/01/02"));
    CHECK_FALSE(looks_like_datetime("hello"));
}

TEST_CASE("ingest: 缺失检测用大小写无关的内置标记与自定义标记") {
    CHECK(is_missing(""));
    CHECK(is_missing("  \t"));
    CHECK(is_missing("NA"));
    CHECK(is_missing("n/a"));
    CHECK(is_missing("NULL"));
    CHECK(is_missing("-"));
    CHECK_FALSE(is_missing("0"));
    CHECK_FALSE(is_missing("N/Ax"));
    MissingOptions options;
    options.extra_tokens.push_back("missing");
    CHECK(is_missing("MISSING", options));
    options.builtins_enabled = false;
    CHECK_FALSE(is_missing("NA", options));
}

TEST_CASE("ingest: schema 严格报错、宽松只记录不改表，coerce 显式置缺失") {
    RawTable table;
    REQUIRE(table.set_columns({"id", "name"}).has_value());
    REQUIRE(table.append_row(std::vector<std::string>{"abc", "x"}).has_value());
    REQUIRE(table.append_row(std::vector<std::string>{"2", "y"}).has_value());

    const SchemaSpec spec = SchemaBuilder{}
                                .add("id", RawDtype::Int64, true)
                                .add("name", RawDtype::String, false)
                                .build();
    const auto strict = validate_schema(table, spec);
    CHECK_FALSE(strict.has_value());
    CHECK(strict.error() == ErrorCode::InvalidArgument);

    SchemaSpec lenient_spec = spec;
    lenient_spec.policy = SchemaPolicy::Lenient;
    SchemaReport report;
    const auto ok = validate_schema(table, lenient_spec, &report);
    REQUIRE(ok.has_value());
    REQUIRE_FALSE(report.ok());
    CHECK(table.column(0).text_at(0) == "abc");  // validate 没改数据
    CHECK(coerce_violations(table, report) == ErrorCode::Ok);
    CHECK(table.column(0).is_null(0));
    CHECK(table.aligned());
    CHECK(check_alignment(table) == ErrorCode::Ok);
}

TEST_CASE("ingest: Pipeline Fluent 端到端与短路") {
    const std::string csv = "id,score,when\n1,2.5,2024-01-02T03:04:05Z\n2,NA,2024-01-03\n";
    const auto table = Pipeline::csv()
                           .with_infer(InferOptions{})
                           .run(csv);
    REQUIRE(table.has_value());
    CHECK(table->rows() == 2);
    CHECK(table->aligned());
    CHECK(table->column(0).dtype() == RawDtype::Int64);
    CHECK(table->column(1).dtype() == RawDtype::Float64);
    CHECK(table->column(2).dtype() == RawDtype::DateTime);
    CHECK(table->column(1).is_null(1));

    const auto strict_fail = Pipeline::csv()
                                 .strict(true)
                                 .with_schema(SchemaBuilder{}.add("id", RawDtype::Int64).build())
                                 .run("id\nabc\n");
    CHECK_FALSE(strict_fail.has_value());  // schema 严格模式短路，不产出半成品

    const auto shortcut = Pipeline::csv().with_schema(
        SchemaBuilder{}.add("id", RawDtype::Int64).build()).run("id,name\n1,x\n");
    // schema 默认 Strict：允许额外列，缺列才报错
    CHECK(shortcut.has_value());

    const auto missing_column = Pipeline::csv().with_schema(
        SchemaBuilder{}.add("nope", RawDtype::Int64).build()).run("id\n1\n");
    CHECK_FALSE(missing_column.has_value());

    const auto from_json = read_json(R"([{"x":1},{"x":2}])");
    REQUIRE(from_json.has_value());
    CHECK(from_json->rows() == 2);
}

TEST_CASE("ingest: 流式窗口迭代内存有界且列名复用") {
    std::string csv = "id,value\n";
    for (int i = 0; i < 25; ++i) csv += std::to_string(i) + ",v" + std::to_string(i) + "\n";
    io::MemoryStream stream(csv, 7);  // 故意小分块
    auto reader = read_csv_windows(stream, 10);
    std::size_t total = 0;
    while (true) {
        const auto window = reader.next();
        REQUIRE(window.has_value());
        if (window->empty()) break;
        CHECK(window->rows() <= 10);
        CHECK(window->aligned());
        CHECK(window->column(0).name() == "id");
        total += window->rows();
    }
    CHECK(total == 25);
}

TEST_CASE("ingest: 扩展点显式 Unsupported，打印工具输出 dtype 与样例") {
    CHECK(parquet_to_table("x").error() == ErrorCode::Unsupported);
    CHECK(sql_result_to_table("select 1").error() == ErrorCode::Unsupported);
    CHECK(excel_to_table("x.xlsx").error() == ErrorCode::Unsupported);

    const auto table = read_csv("a,b\n1,2\n", CsvAdapterOptions{});
    REQUIRE(table.has_value());
    const std::string text = format_raw_table(*table, 2);
    CHECK(text.find("RawTable rows=1 cols=2") != std::string::npos);
    CHECK(text.find("[0] a") != std::string::npos);
    CHECK(text.find("int64") != std::string::npos);
    std::ostringstream output;
    print_raw_table(*table, output);
    CHECK(output.str() == text);
}

TEST_CASE("ingest: 解析器归属已迁移，IO 只保留读写头") {
    // 编译期契约：总入口能独立导出全部 ingest API。
    static_assert(std::is_same_v<decltype(read_csv(std::string_view{})),
                                 Result<RawTable>>);
    CHECK(dtype_name(RawDtype::DateTime) == "datetime");
    CHECK(trim("  a \t") == "a");
}

TEST_CASE("ingest: 审查回归 —— 写操作全过校验，不变量无法从外部破坏") {
    RawTable table;
    REQUIRE(table.set_columns({"a", "b"}).has_value());
    REQUIRE(table.append_row(std::vector<std::string>{"1", "2"}).has_value());

    // ④ 已有数据时重设列必须报错，不能静默清空。
    const auto reset = table.set_columns({"x"});
    CHECK_FALSE(reset.has_value());
    CHECK(reset.error().code == AppendError::AlreadyHasRows);
    CHECK(table.rows() == 1);
    CHECK(table.cols() == 2);

    // ① 没有可变 columns() 重载可拿；edit_column 试图改长度会被回滚。
    const Status edited = table.edit_column(0, [](RawColumn& column) {
        (void)column.push("extra");
        return ErrorCode::Ok;
    });
    CHECK(edited == ErrorCode::InvalidArgument);
    CHECK(table.aligned());
    CHECK(table.rows() == 1);
    CHECK(table.column(0).size() == 1);
    CHECK(table.edit_column(0, [](RawColumn& column) {
        column.set_null(0);
        return ErrorCode::Ok;
    }) == ErrorCode::Ok);
    CHECK(table.column(0).is_null(0));

    // ② rows() 没有独立缓存：任何受控写入后仍等于列长。
    CHECK(table.rows() == table.column(0).size());
    CHECK(table.rows() == table.column(1).size());

    // ⑦ arena：零拷贝视图指向列内连续缓冲，且强持有。
    RawColumn arena("v");
    CHECK(arena.push("hello") == ErrorCode::Ok);
    CHECK(arena.push("world") == ErrorCode::Ok);
    const auto first = arena.string_view_at(0);
    REQUIRE(first.has_value());
    CHECK(*first == "hello");
    CHECK(arena.string_view_at(1)->data() == first->data() + first->size());
}

TEST_CASE("ingest: 审查回归 —— 源行号与大字符串强持有") {
    const std::string csv = "a,b\n1,\"x\ny\nz\"\n2,q\n";
    const auto table = csv_to_table(csv);
    REQUIRE(table.has_value());
    CHECK(table->rows() == 2);
    // 第二条记录跨 3 个物理行，表行号 2 对应的源行号必须 > 2。
    CHECK(table->source_line(1) > table->source_line(0));
    CHECK(table->column(1).text_at(0) == "x\ny\nz");
}

TEST_CASE("ingest: 审查回归 —— 列名索引 O(1)、reserve 与短视图零拷贝") {
    RawTable table;
    REQUIRE(table.set_columns({"alpha", "beta", "gamma"}).has_value());
    REQUIRE(table.reserve_rows(1000, 64 * 1000).has_value());
    for (int i = 0; i < 1000; ++i) {
        REQUIRE(table.append_row(std::vector<std::string>{"1", "2", "3"}).has_value());
    }
    CHECK(table.rows() == 1000);
    CHECK(table.aligned());
    CHECK(table.column_index("gamma") == std::optional<std::size_t>{2});
    CHECK(table.column("beta")->text_at(999) == "2");
}
