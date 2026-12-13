// dataframe_ingest.hpp —— ingest（L02）与 data（L04）之间的唯一桥
//
// 链路：字节流 → ingest 的 lexer/adapter/type_infer → RawTable（字符串列 + 粗粒度
// dtype）→ **本文件** → DataFrame（Cell 列 + 数值/单位/脏值标记）。
//
// 为什么桥在 data 侧：ingest 不许反向依赖 data（L02 < L04，禁止边），所以转换函数
// 只能长在这里。CSV 与 JSON 两条摄入路径都应该落到这里，否则"类型推断规则"会各写
// 一套（dataframe.cpp 的 make_cell 已经和 JSON 轨用了同一份 flag 映射，本文件把它
// 变成公开可复用的那一个入口）。
//
// 与 dataframe.hpp 的 parse_dataframe 的分工：
//   * parse_dataframe：**无依赖的宽容读取器**，自带 CSV 切分，任何脏输入都出表；
//   * read_csv（本文件）：走 ingest 的正式 lexer（引号/跨块/大字段上限），失败时报错。
// 两者产出的 Cell 语义一致（都经 cell_from_text）。
#ifndef TERMCHART_DATA_FRAME_DATAFRAME_INGEST_HPP
#define TERMCHART_DATA_FRAME_DATAFRAME_INGEST_HPP

#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/data/frame/dataframe.hpp"
#include "termchart/export.hpp"
#include "termchart/ingest/adapters/csv_adapter.hpp"
#include "termchart/ingest/model/raw_table.hpp"

namespace termchart::data {

// 单个原始字段 → Cell：去前后空白后做数值/单位推断，认不出记 Text+Unparsed，
// 空串记 Empty+Missing。绝不抛、绝不丢原文。
[[nodiscard]] TERMCHART_API Cell cell_from_text(std::string_view text);

// RawTable → DataFrame 的**唯一**转换点：列名原样成为 headers（重名由 RawTable
// 保证过唯一性），每个 token 经 cell_from_text。行数取 columns[0].size()。
[[nodiscard]] TERMCHART_API DataFrame dataframe_from_raw_table(const ingest::RawTable& table);

// CSV 文本 → DataFrame：ingest::csv_to_table（严格 lexer）→ dataframe_from_raw_table。
// 格式错误返回 ParseError；空输入返回空表（0 行 0 列）。
[[nodiscard]] TERMCHART_API Result<DataFrame> read_csv(
    std::string_view source, const ingest::CsvAdapterOptions& options = {});

}  // namespace termchart::data

#endif  // TERMCHART_DATA_FRAME_DATAFRAME_INGEST_HPP
