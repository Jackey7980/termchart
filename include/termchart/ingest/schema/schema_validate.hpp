// ingest/schema/schema_validate.hpp —— schema 校验（L3）
//
// 防雷（文档 4.5）：**validate 只做逻辑判断，绝不修改 RawTable**。宽松模式要置缺失
// 时显式调用 coerce_violations()，避免"校验函数顺手改数据"的隐式副作用。
#ifndef TERMCHART_INGEST_SCHEMA_SCHEMA_VALIDATE_HPP
#define TERMCHART_INGEST_SCHEMA_SCHEMA_VALIDATE_HPP

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/ingest/model/raw_table.hpp"
#include "termchart/ingest/schema/schema_spec.hpp"

namespace termchart::ingest {

// 严格模式：有违规返回 ErrorCode::InvalidArgument（报告写进 out_report 若非空）。
// 宽松模式：返回 Ok + 违规清单。
[[nodiscard]] TERMCHART_API Result<SchemaReport> validate_schema(
    const RawTable& table, const SchemaSpec& schema, SchemaReport* out_report = nullptr);

// 显式把违规单元格置为 nullopt（宽松模式的第二步）。调用前需先 validate。
[[nodiscard]] TERMCHART_API Status coerce_violations(
    RawTable& table, const SchemaReport& report);

// 列长不变量：每个 RawTable 的每列长度必须等于 rows()。
[[nodiscard]] TERMCHART_API Status check_alignment(const RawTable& table);

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_SCHEMA_SCHEMA_VALIDATE_HPP
