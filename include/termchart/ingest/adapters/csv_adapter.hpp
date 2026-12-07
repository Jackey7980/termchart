// ingest/adapters/csv_adapter.hpp —— CSV 摄取适配器（L3）
//
// 防雷（文档 4.3）：只把 token 收成**原始单元格字符串**，类型推断交给 type_infer。
// 复用已迁入的 ingest/parsers/csv_lexer.hpp（quote/换行/跨块状态都在那里）。
#ifndef TERMCHART_INGEST_ADAPTERS_CSV_ADAPTER_HPP
#define TERMCHART_INGEST_ADAPTERS_CSV_ADAPTER_HPP

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/ingest/adapters/adapter_base.hpp"
#include "termchart/ingest/model/raw_table.hpp"
#include "termchart/ingest/parsers/csv_lexer.hpp"

namespace termchart::ingest {

struct CsvAdapterOptions {
    char delimiter = ',';
    char quote = '"';
    bool has_header = true;
    std::size_t max_field_bytes = 16u * 1024u * 1024u;
};

// 增量行收集器：喂 CsvLexer::feed 的字段回调，按行 append 到 RawTable。
class CsvRowCollector {
public:
    explicit CsvRowCollector(CsvAdapterOptions options = {});

    [[nodiscard]] Status on_field(const CsvField& field);
    [[nodiscard]] Status finish();

    [[nodiscard]] CsvLexer& lexer() noexcept { return lexer_; }
    [[nodiscard]] RawTable& table() noexcept { return table_; }
    // 源字节数已知时预估行数，首次 set_columns 后一次性 reserve。
    void set_source_bytes(std::size_t bytes) noexcept { source_bytes_ = bytes; }
    [[nodiscard]] const RawTable& table() const noexcept { return table_; }
    // 取走当前表，列名保留供下一个窗口复用（流式适配器用）。
    [[nodiscard]] RawTable take();
    void reset_window();

private:
    [[nodiscard]] Status flush_row();

    CsvAdapterOptions options_;
    CsvLexer lexer_;
    RawTable table_;
    std::vector<std::string> header_;
    std::vector<std::string> row_;
    std::size_t current_row_ = 0;
    std::size_t pending_source_line_ = 1;
    std::size_t source_bytes_ = 0;
    bool saw_first_field_ = false;
    bool reading_header_ = false;
};

[[nodiscard]] TERMCHART_API Result<RawTable> csv_to_table(
    std::string_view source, const CsvAdapterOptions& options = {});

// 字节流 → RawTable（小/有界流；无限流请用 stream_adapter 的窗口迭代器）。
template <io::ByteStream S>
[[nodiscard]] Result<RawTable> csv_stream_to_table(S& stream,
                                                   const CsvAdapterOptions& options = {}) {
    CsvRowCollector collector(options);
    Status field_status = ErrorCode::Ok;
    const Status st = lex_csv_stream(
        stream, collector.lexer(), [&](const CsvField& field) {
            if (field_status == ErrorCode::Ok) field_status = collector.on_field(field);
        });
    if (st != ErrorCode::Ok) return Unexpected<ErrorCode>(st);
    if (field_status != ErrorCode::Ok) return Unexpected<ErrorCode>(field_status);
    const Status finished = collector.finish();
    if (finished != ErrorCode::Ok) return Unexpected<ErrorCode>(finished);
    return collector.take();
}

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_ADAPTERS_CSV_ADAPTER_HPP
