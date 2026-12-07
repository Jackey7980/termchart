// ingest/adapters/stream_adapter.hpp —— 流式结构化源的分块迭代（L3，纯头）
//
// 防雷（文档 4.3）：无限流**绝不整流入一个 RawTable**。CsvWindowReader::next()
// 每次最多产出 window_rows 行；调用方用完即弃，内存恒定。
#ifndef TERMCHART_INGEST_ADAPTERS_STREAM_ADAPTER_HPP
#define TERMCHART_INGEST_ADAPTERS_STREAM_ADAPTER_HPP

#include <cstddef>
#include <utility>

#include "termchart/core/expected.hpp"
#include "termchart/ingest/adapters/csv_adapter.hpp"
#include "termchart/ingest/model/raw_table.hpp"
#include "termchart/io/stream_base.hpp"

namespace termchart::ingest {

template <io::ByteStream S>
class CsvWindowReader {
public:
    CsvWindowReader(S& stream, std::size_t window_rows = 1000,
                    CsvAdapterOptions options = {})
        : stream_(stream), window_rows_(window_rows == 0 ? 1 : window_rows),
          collector_(options) {}

    [[nodiscard]] std::size_t window_rows() const noexcept { return window_rows_; }

    // 下一个窗口；空表表示流已耗尽。
    [[nodiscard]] Result<RawTable> next() {
        io::Chunk chunk;
        Status field_status = ErrorCode::Ok;
        bool exhausted = false;
        while (collector_.table().rows() < window_rows_) {
            if (!stream_.read_chunk(chunk)) { exhausted = true; break; }
            const Status st = collector_.lexer().feed(chunk, [&](const CsvField& field) {
                if (field_status == ErrorCode::Ok) field_status = collector_.on_field(field);
            });
            if (st != ErrorCode::Ok) return Unexpected<ErrorCode>(st);
            if (field_status != ErrorCode::Ok) return Unexpected<ErrorCode>(field_status);
        }
        if (exhausted && !finished_) {
            // 流真的耗尽了才收尾 lexer：把最后一个未换行的字段吐出来。
            // 窗口边界处绝不 finish，否则后续窗口再 feed 会被拒。
            const Status done = collector_.lexer().finish([&](const CsvField& field) {
                if (field_status == ErrorCode::Ok) field_status = collector_.on_field(field);
            });
            if (done != ErrorCode::Ok) return Unexpected<ErrorCode>(done);
            if (field_status != ErrorCode::Ok) return Unexpected<ErrorCode>(field_status);
            const Status collected = collector_.finish();  // flush 最后一个尚未收口的行
            if (collected != ErrorCode::Ok) return Unexpected<ErrorCode>(collected);
            finished_ = true;
        }
        RawTable out = collector_.take();
        if (!out.empty()) return out;
        return out;  // 空表 = EOF
    }

private:
    S& stream_;
    std::size_t window_rows_;
    CsvRowCollector collector_;
    bool finished_ = false;
};

template <io::ByteStream S>
[[nodiscard]] CsvWindowReader<S> read_csv_windows(
    S& stream, std::size_t window_rows = 1000,
    const CsvAdapterOptions& options = {}) {
    return CsvWindowReader<S>(stream, window_rows, options);
}

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_ADAPTERS_STREAM_ADAPTER_HPP
