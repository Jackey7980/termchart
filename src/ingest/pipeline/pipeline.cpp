#include "termchart/ingest/pipeline/pipeline.hpp"

#include <cstddef>
#include <string>
#include <utility>

#include "termchart/ingest/schema/schema_validate.hpp"

namespace termchart::ingest {

Pipeline Pipeline::csv(CsvAdapterOptions options) {
    Pipeline pipeline;
    pipeline.kind_ = Kind::Csv;
    pipeline.csv_options_ = options;
    return pipeline;
}

Pipeline Pipeline::json(JsonAdapterOptions options) {
    Pipeline pipeline;
    pipeline.kind_ = Kind::Json;
    pipeline.json_options_ = options;
    return pipeline;
}

Pipeline& Pipeline::with_schema(SchemaSpec schema) {
    schema_ = std::move(schema);
    has_schema_ = true;
    return *this;
}

Pipeline& Pipeline::with_infer(InferOptions options) {
    infer_ = options;
    infer_enabled_ = true;
    return *this;
}

Pipeline& Pipeline::disable_infer() noexcept {
    infer_enabled_ = false;
    return *this;
}

Pipeline& Pipeline::strict(bool value) noexcept {
    strict_ = value;
    if (has_schema_) {
        schema_.policy = value ? SchemaPolicy::Strict : SchemaPolicy::Lenient;
    }
    return *this;
}

Result<RawTable> Pipeline::run(std::string_view source) const {
    // 1) 解析：任何一步失败立即返回，不继续。
    Result<RawTable> parsed = Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    if (kind_ == Kind::Csv) {
        parsed = csv_to_table(source, csv_options_);
    } else {
        parsed = json_to_table(source, json_options_);
    }
    if (!parsed.has_value()) return Unexpected<ErrorCode>(parsed.error());
    RawTable table = std::move(parsed.value());

    const Status aligned = check_alignment(table);
    if (aligned != ErrorCode::Ok) return Unexpected<ErrorCode>(aligned);

    // 2) 类型推断 + 缺失标记 + 物化。
    if (infer_enabled_) {
        InferOptions options = infer_;
        options.missing = infer_.missing;
        for (std::size_t index = 0; index < table.cols(); ++index) {
            RawDtype dtype = RawDtype::String;
            const Status inferred = table.edit_column(index, [&](RawColumn& column) {
                // 缺失标记走统一入口：把默认标记置 null，避免把 "NA" 当字符串。
                for (std::size_t row = 0; row < column.size(); ++row) {
                    if (column.is_null(row)) continue;
                    if (is_missing(column.text_at(row), options.missing)) column.set_null(row);
                }
                dtype = infer_dtype(column, options);
                return ErrorCode::Ok;
            });
            if (inferred != ErrorCode::Ok) return Unexpected<ErrorCode>(inferred);
            const Status st = table.edit_column(index, [&](RawColumn& column) {
                return materialize_column(column, dtype, options, strict_);
            });
            if (st != ErrorCode::Ok) return Unexpected<ErrorCode>(st);
        }
    }

    // 3) schema 校验（只判断，不改表；宽松模式另由调用方 coerce）。
    if (has_schema_) {
        SchemaReport report;
        const Result<SchemaReport> checked = validate_schema(table, schema_, &report);
        if (!checked.has_value()) return Unexpected<ErrorCode>(checked.error());
    }
    return table;
}

Result<RawTable> read_csv(std::string_view source, const CsvAdapterOptions& options) {
    return Pipeline::csv(options).run(source);
}

Result<RawTable> read_json(std::string_view source, const JsonAdapterOptions& options) {
    return Pipeline::json(options).run(source);
}

}  // namespace termchart::ingest
