// ingest/adapters/parquet_adapter.hpp —— Parquet 扩展点（L3，纯头）
//
// 显式 Unsupported：不引第三方依赖，不静默降级。接入真实 Parquet reader 时只需替换
// 本函数实现，调用方与 RawTable 契约不变。
#ifndef TERMCHART_INGEST_ADAPTERS_PARQUET_ADAPTER_HPP
#define TERMCHART_INGEST_ADAPTERS_PARQUET_ADAPTER_HPP

#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/ingest/model/raw_table.hpp"

namespace termchart::ingest {

[[nodiscard]] inline Result<RawTable> parquet_to_table(std::string_view /*source*/) {
    return Unexpected<ErrorCode>(ErrorCode::Unsupported);
}

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_ADAPTERS_PARQUET_ADAPTER_HPP
