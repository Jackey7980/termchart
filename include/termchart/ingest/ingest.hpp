// ingest/ingest.hpp —— L02_ingest 总对外入口（纯头伞形头）
//
// 使用者只需要 include 这一个头。链路：
//   L01_io 字节流 → ingest/parsers（已从 io 迁入）→ adapters → type_infer → RawTable
//   → L04_data::frame（下游桥接）→ math
//
// 【架构防雷】本层绝不 include L04_data / L03_math / L03_scale；RawTable 本身
// 只用标准库，可单独拎到别的 C++ 项目。错误码来自 core（ErrorCode），不是业务绑定。
#ifndef TERMCHART_INGEST_INGEST_HPP
#define TERMCHART_INGEST_INGEST_HPP

// model
#include "termchart/ingest/model/raw_column.hpp"
#include "termchart/ingest/model/raw_table.hpp"

// parsers（从 L01_io 迁入）
#include "termchart/ingest/parsers/csv.hpp"
#include "termchart/ingest/parsers/csv_lexer.hpp"
#include "termchart/ingest/parsers/json.hpp"
#include "termchart/ingest/parsers/json_lexer.hpp"

// adapters
#include "termchart/ingest/adapters/adapter_base.hpp"
#include "termchart/ingest/adapters/csv_adapter.hpp"
#include "termchart/ingest/adapters/excel_adapter.hpp"
#include "termchart/ingest/adapters/json_adapter.hpp"
#include "termchart/ingest/adapters/parquet_adapter.hpp"
#include "termchart/ingest/adapters/sql_adapter.hpp"
#include "termchart/ingest/adapters/stream_adapter.hpp"

// type_infer
#include "termchart/ingest/type_infer/datetime_parser.hpp"
#include "termchart/ingest/type_infer/dtype_infer.hpp"
#include "termchart/ingest/type_infer/missing_detect.hpp"

// schema
#include "termchart/ingest/schema/schema_builder.hpp"
#include "termchart/ingest/schema/schema_spec.hpp"
#include "termchart/ingest/schema/schema_validate.hpp"

// pipeline + utils
#include "termchart/ingest/pipeline/pipeline.hpp"
#include "termchart/ingest/utils/ingest_print.hpp"
#include "termchart/ingest/utils/str_helpers.hpp"
#include "termchart/ingest/utils/string_trim.hpp"

#endif  // TERMCHART_INGEST_INGEST_HPP
