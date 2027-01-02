// schema_spec —— ingest/schema/schema_spec.hpp —— Schema 描述（L3，纯头）
// ingest/schema/schema_spec.hpp —— Schema 描述（L3，纯头）
#ifndef TERMCHART_INGEST_SCHEMA_SCHEMA_SPEC_HPP
#define TERMCHART_INGEST_SCHEMA_SCHEMA_SPEC_HPP

#include <cstddef>
#include <string>
#include <vector>

#include "termchart/ingest/model/raw_column.hpp"

namespace termchart::ingest {

enum class SchemaPolicy : std::uint8_t {
    Strict = 0,   // 校验失败 → 返回错误码
    Lenient = 1,  // 校验失败 → 记录违规，由调用方显式 coerce 置缺失
};

struct ColumnSpec {
    std::string name;
    RawDtype dtype = RawDtype::String;
    bool nullable = true;
};

struct SchemaSpec {
    std::vector<ColumnSpec> columns;
    SchemaPolicy policy = SchemaPolicy::Strict;
    bool allow_missing_columns = false;  // 表里缺少 spec 中的列是否容忍
};

struct SchemaViolation {
    std::size_t row = 0;
    std::size_t column = 0;
    std::size_t source_line = 0;  // 源物理行号（引号内换行时 != row）
    std::string message;
};

struct SchemaReport {
    std::vector<SchemaViolation> violations;
    std::size_t checked_rows = 0;
    [[nodiscard]] bool ok() const noexcept { return violations.empty(); }
};

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_SCHEMA_SCHEMA_SPEC_HPP
