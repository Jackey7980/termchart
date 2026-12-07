// ingest/adapters/adapter_base.hpp —— 适配器通用约定（L3，纯头）
//
// 防雷（文档 4.3）：**没有 virtual class IAdapter**。适配器是函数模板或满足 concept
// 的具体类，虚表开销在这里没有收益，数据流是静态分发的。
#ifndef TERMCHART_INGEST_ADAPTERS_ADAPTER_BASE_HPP
#define TERMCHART_INGEST_ADAPTERS_ADAPTER_BASE_HPP

#include <concepts>
#include <span>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/ingest/model/raw_table.hpp"

namespace termchart::ingest {

// 适配器：吃一段源文本/字节流，产出 RawTable。
template <class A>
concept RawAdapter = requires(A adapter, std::string_view source) {
    { adapter.ingest(source) } -> std::convertible_to<termchart::Result<RawTable>>;
};

// 行接收器：适配器逐行回调，避免把整个源一次性堆在内存里。
template <class Sink, class Cell>
concept RowSink = requires(Sink& sink, std::span<const Cell> cells) {
    { sink.append(cells) } -> std::convertible_to<termchart::Status>;
};

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_ADAPTERS_ADAPTER_BASE_HPP
