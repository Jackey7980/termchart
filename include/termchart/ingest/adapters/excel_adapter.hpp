// ingest/adapters/excel_adapter.hpp —— Excel 表格扩展点（L3，纯头）
//
// 显式 Unsupported：xls/xlsx 解码是可选外部依赖；CSV/JSON 已覆盖纯文本表格。
#ifndef TERMCHART_INGEST_ADAPTERS_EXCEL_ADAPTER_HPP
#define TERMCHART_INGEST_ADAPTERS_EXCEL_ADAPTER_HPP

#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/ingest/model/raw_table.hpp"

namespace termchart::ingest {

[[nodiscard]] inline Result<RawTable> excel_to_table(std::string_view /*source*/) {
    return Unexpected<ErrorCode>(ErrorCode::Unsupported);
}

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_ADAPTERS_EXCEL_ADAPTER_HPP
