// ingest/type_infer/dtype_infer.hpp —— 列类型推断（L3）
//
// 防雷（文档 4.4 / 5.2）：禁正则，**状态机逐字符扫描**；只抽样前 N 行（默认 1000），
// 一旦定型，整列按同一类型解析，解析失败按策略置缺失或报错。
#ifndef TERMCHART_INGEST_TYPE_INFER_DTYPE_INFER_HPP
#define TERMCHART_INGEST_TYPE_INFER_DTYPE_INFER_HPP

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/ingest/model/raw_column.hpp"
#include "termchart/ingest/type_infer/missing_detect.hpp"

namespace termchart::ingest {

struct InferOptions {
    std::size_t sample_rows = 1000;
    bool datetime_enabled = true;
    bool bool_enabled = true;
    MissingOptions missing;
};

// 抽样推断整列 dtype。全缺失 → Null；任一无法归入 → String。
[[nodiscard]] TERMCHART_API RawDtype infer_dtype(const RawColumn& column,
                                                 const InferOptions& options = {});

// 按 dtype 把字符串列物化成 typed 列。strict=true 时遇到无法解析的非空值返回
// ParseError；false 时置 nullopt 并计数（通过 out_failed 返回）。
[[nodiscard]] TERMCHART_API Status materialize_column(RawColumn& column, RawDtype dtype,
                                                      const InferOptions& options = {},
                                                      bool strict = false,
                                                      std::size_t* out_failed = nullptr);

// 单值状态机判定（供 schema 校验与测试复用）。
[[nodiscard]] TERMCHART_API RawDtype infer_one(std::string_view text,
                                               const InferOptions& options = {}) noexcept;

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_TYPE_INFER_DTYPE_INFER_HPP
