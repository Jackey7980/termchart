// ingest/pipeline/pipeline.hpp —— 摄取流水线（L3）
//
// 防雷（文档 4.6）：Fluent API + **每步短路**：任一步失败立刻 return error，
// 绝不带着半成品往下走。串联已迁入的 parsers → adapters → type_infer → schema。
#ifndef TERMCHART_INGEST_PIPELINE_PIPELINE_HPP
#define TERMCHART_INGEST_PIPELINE_PIPELINE_HPP

#include <cstdint>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/ingest/adapters/csv_adapter.hpp"
#include "termchart/ingest/adapters/json_adapter.hpp"
#include "termchart/ingest/model/raw_table.hpp"
#include "termchart/ingest/schema/schema_spec.hpp"
#include "termchart/ingest/type_infer/dtype_infer.hpp"

namespace termchart::ingest {

class Pipeline {
public:
    [[nodiscard]] static Pipeline csv(CsvAdapterOptions options = {});
    [[nodiscard]] static Pipeline json(JsonAdapterOptions options = {});

    // Fluent 配置：全部返回 *this，失败在 run() 里统一短路。
    Pipeline& with_schema(SchemaSpec schema);
    Pipeline& with_infer(InferOptions options);
    Pipeline& disable_infer() noexcept;
    Pipeline& strict(bool value = true) noexcept;

    [[nodiscard]] Result<RawTable> run(std::string_view source) const;

private:
    enum class Kind : std::uint8_t { Csv, Json };

    Kind kind_ = Kind::Csv;
    CsvAdapterOptions csv_options_;
    JsonAdapterOptions json_options_;
    SchemaSpec schema_;
    bool has_schema_ = false;
    InferOptions infer_;
    bool infer_enabled_ = true;
    bool strict_ = false;
};

[[nodiscard]] TERMCHART_API Result<RawTable> read_csv(
    std::string_view source, const CsvAdapterOptions& options = {});
[[nodiscard]] TERMCHART_API Result<RawTable> read_json(
    std::string_view source, const JsonAdapterOptions& options = {});

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_PIPELINE_PIPELINE_HPP
