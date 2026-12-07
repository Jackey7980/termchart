// ingest/type_infer/datetime_parser.hpp —— 时间文本 → UTC 毫秒（L3）
//
// 防雷（文档 4.4 / 5.3）：不绑第三方日期库；**无时区一律按 UTC**（不猜本地时区），
// 带偏移则换算成 UTC。这样跨时区画图不会出现"早 8 小时 / 晚 8 小时"错位。
//
// 支持：YYYY-MM-DD / YYYY/MM/DD（可跟 T 或空格 + HH:MM[:SS[.mmm]]），
//       Z / +HH:MM / -HH:MM 偏移，10 位 epoch 秒 / 13 位 epoch 毫秒。
// 不支持：月份名称、闰秒、本地时区名（Explicit Unsupported，不猜）。
#ifndef TERMCHART_INGEST_TYPE_INFER_DATETIME_PARSER_HPP
#define TERMCHART_INGEST_TYPE_INFER_DATETIME_PARSER_HPP

#include <cstdint>
#include <string_view>

#include "termchart/export.hpp"

namespace termchart::ingest {

struct ParsedDateTime {
    bool ok = false;
    std::int64_t millis_utc = 0;
};

[[nodiscard]] TERMCHART_API ParsedDateTime parse_datetime_utc(std::string_view text) noexcept;

// 状态机快速判定"这列看起来像时间列"——比"尝试完整解析"便宜，用于抽样推断。
[[nodiscard]] TERMCHART_API bool looks_like_datetime(std::string_view text) noexcept;

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_TYPE_INFER_DATETIME_PARSER_HPP
