// ingest/adapters/json_adapter.hpp —— JSON → RawTable（L3）
//
// 防雷（文档 4.3）：**缺字段必须补齐**。先收集所有对象的键（插入序）得到列集合，
// 再逐行 append：某行缺 key 就 push nullopt。每列长度恒等于 rows()，下游不会越界。
// 复用已迁入的 ingest/parsers/json.hpp，不重复实现 JSON 解析。
#ifndef TERMCHART_INGEST_ADAPTERS_JSON_ADAPTER_HPP
#define TERMCHART_INGEST_ADAPTERS_JSON_ADAPTER_HPP

#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/ingest/model/raw_table.hpp"
#include "termchart/ingest/parsers/json.hpp"

namespace termchart::ingest {

struct JsonAdapterOptions {
    bool scalar_array_single_column = true;  // [1,2,3] → 单列 "value"
    std::string_view scalar_column_name = "value";
};

[[nodiscard]] TERMCHART_API Result<RawTable> json_to_table(
    std::string_view source, const JsonAdapterOptions& options = {});

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_ADAPTERS_JSON_ADAPTER_HPP
