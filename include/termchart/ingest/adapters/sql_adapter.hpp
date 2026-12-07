// ingest/adapters/sql_adapter.hpp —— SQL 结果集扩展点（L3，纯头）
//
// 显式 Unsupported：SQL 客户端是可选外部依赖，接入时只需替换本函数实现。
#ifndef TERMCHART_INGEST_ADAPTERS_SQL_ADAPTER_HPP
#define TERMCHART_INGEST_ADAPTERS_SQL_ADAPTER_HPP

#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/ingest/model/raw_table.hpp"

namespace termchart::ingest {

[[nodiscard]] inline Result<RawTable> sql_result_to_table(std::string_view /*query_or_uri*/) {
    return Unexpected<ErrorCode>(ErrorCode::Unsupported);
}

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_ADAPTERS_SQL_ADAPTER_HPP
