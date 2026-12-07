#include "termchart/ingest/schema/schema_validate.hpp"

#include <cstddef>
#include <string>

#include "termchart/ingest/type_infer/dtype_infer.hpp"
#include "termchart/ingest/type_infer/missing_detect.hpp"
#include "termchart/ingest/utils/string_trim.hpp"

namespace termchart::ingest {
namespace {

void add_violation(SchemaReport& report, const RawTable& table, std::size_t row,
                   std::size_t column, std::string message) {
    report.violations.push_back({row, column, table.source_line(row), std::move(message)});
}

}  // namespace

Status check_alignment(const RawTable& table) {
    return table.aligned() ? ErrorCode::Ok : ErrorCode::InvalidArgument;
}

Result<SchemaReport> validate_schema(const RawTable& table, const SchemaSpec& schema,
                                     SchemaReport* out_report) {
    SchemaReport report;
    report.checked_rows = table.rows();

    for (std::size_t spec_index = 0; spec_index < schema.columns.size(); ++spec_index) {
        const ColumnSpec& spec = schema.columns[spec_index];
        const RawColumn* column = table.column(spec.name);
        if (column == nullptr) {
            if (!schema.allow_missing_columns) {
                add_violation(report, table, 0, spec_index, "missing column: " + spec.name);
            }
            continue;
        }
        if (column->size() != table.rows()) {
            add_violation(report, table, 0, spec_index, "column length mismatch: " + spec.name);
            continue;
        }
        for (std::size_t row = 0; row < table.rows(); ++row) {
            if (column->is_null(row)) {
                if (!spec.nullable) add_violation(report, table, row, spec_index, "unexpected null");
                continue;
            }
            const std::string text = column->text_at(row);
            if (is_missing(text)) {
                if (!spec.nullable) {
                    add_violation(report, table, row, spec_index,
                                  "missing value in non-nullable column");
                }
                continue;
            }
            if (infer_one(trim(text)) != spec.dtype) {
                add_violation(report, table, row, spec_index, "dtype mismatch");
            }
        }
    }
    if (out_report != nullptr) *out_report = report;
    if (schema.policy == SchemaPolicy::Strict && !report.ok()) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }
    return report;
}

Status coerce_violations(RawTable& table, const SchemaReport& report) {
    for (const SchemaViolation& violation : report.violations) {
        if (violation.column >= table.cols() || violation.row >= table.rows()) {
            return ErrorCode::OutOfRange;
        }
        const std::size_t row = violation.row;
        const Status st = table.edit_column(violation.column, [row](RawColumn& column) {
            column.set_null(row);
            return ErrorCode::Ok;
        });
        if (st != ErrorCode::Ok) return st;
    }
    return ErrorCode::Ok;
}

}  // namespace termchart::ingest
