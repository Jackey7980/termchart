#include "termchart/ingest/adapters/csv_adapter.hpp"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace termchart::ingest {

CsvRowCollector::CsvRowCollector(CsvAdapterOptions options)
    : options_(options),
      lexer_(CsvLexerOptions{options.delimiter, options.quote, true,
                             options.max_field_bytes}) {}

Status CsvRowCollector::flush_row() {
    if (!saw_first_field_) return ErrorCode::Ok;
    if (reading_header_) {
        if (!table_.set_columns(header_)) return ErrorCode::InvalidArgument;
        if (source_bytes_ > 0) {
            (void)table_.reserve_rows(source_bytes_ / 32, source_bytes_);
        }
        reading_header_ = false;
        row_.clear();
        return ErrorCode::Ok;
    }
    if (table_.cols() == 0) {
        std::vector<std::string> names;
        names.reserve(row_.size());
        for (std::size_t i = 0; i < row_.size(); ++i) {
            names.push_back("col" + std::to_string(i));
        }
        if (!table_.set_columns(std::move(names))) return ErrorCode::InvalidArgument;
        if (source_bytes_ > 0) {
            (void)table_.reserve_rows(source_bytes_ / 32, source_bytes_);
        }
    }
    if (!table_.append_row(row_)) return ErrorCode::InvalidArgument;
    table_.set_source_line(table_.rows() - 1, pending_source_line_);
    row_.clear();
    return ErrorCode::Ok;
}

Status CsvRowCollector::on_field(const CsvField& field) {
    if (!saw_first_field_ || field.row != current_row_) {
        if (saw_first_field_) {
            const Status st = flush_row();
            if (st != ErrorCode::Ok) return st;
        }
        current_row_ = field.row;
        pending_source_line_ = field.source_line;
        saw_first_field_ = true;
        reading_header_ = options_.has_header && header_.empty() && table_.cols() == 0;
    }
    // 强持有：field.text 指向 Chunk/pending_，下一次 feed 就失效。
    if (reading_header_) header_.emplace_back(field.text);
    else row_.emplace_back(field.text);
    return ErrorCode::Ok;
}

Status CsvRowCollector::finish() {
    const Status st = flush_row();
    if (st != ErrorCode::Ok) return st;
    saw_first_field_ = false;
    if (table_.cols() == 0 && !header_.empty() && !table_.set_columns(header_)) {
        return ErrorCode::InvalidArgument;
    }
    return ErrorCode::Ok;
}

RawTable CsvRowCollector::take() {
    RawTable out = std::move(table_);
    reset_window();
    return out;
}

void CsvRowCollector::reset_window() {
    // 流式窗口可能在"某行首字段已收、但尚未 flush"时到边界：
    // 保留半行到下个窗口，否则下一窗口只剩第 2..N 个字段 → 列数错位。
    const bool carry_partial = saw_first_field_ && !row_.empty() && !header_.empty();
    table_ = RawTable{};
    if (!header_.empty()) (void)table_.set_columns(header_);
    if (!carry_partial) {
        row_.clear();
        current_row_ = 0;
        saw_first_field_ = false;
    }
    reading_header_ = false;
}

Result<RawTable> csv_to_table(std::string_view source, const CsvAdapterOptions& options) {
    CsvRowCollector collector(options);
    collector.set_source_bytes(source.size());
    CsvLexer lexer(CsvLexerOptions{options.delimiter, options.quote, true,
                                   options.max_field_bytes});
    Status field_status = ErrorCode::Ok;
    const Status st = lexer.feed(source, [&](const CsvField& field) {
        if (field_status == ErrorCode::Ok) field_status = collector.on_field(field);
    });
    if (st != ErrorCode::Ok) return Unexpected<ErrorCode>(st);
    // 末尾无换行时最后一个字段还在 lexer 的 pending_ 里。
    const Status lexer_done = lexer.finish([&](const CsvField& field) {
        if (field_status == ErrorCode::Ok) field_status = collector.on_field(field);
    });
    if (lexer_done != ErrorCode::Ok) return Unexpected<ErrorCode>(lexer_done);
    if (field_status != ErrorCode::Ok) return Unexpected<ErrorCode>(field_status);
    const Status finished = collector.finish();
    if (finished != ErrorCode::Ok) return Unexpected<ErrorCode>(finished);
    return collector.take();
}

}  // namespace termchart::ingest
