#include "termchart/ingest/parsers/csv_lexer.hpp"

#include <string>
#include <string_view>

namespace termchart::ingest {

CsvLexer::CsvLexer(CsvLexerOptions options) : options_(options) {}

Status CsvLexer::push_pending(char c) noexcept {
    if (pending_.size() >= options_.max_field_bytes) {
        return ErrorCode::OutOfRange;
    }
    pending_.push_back(c);
    return ErrorCode::Ok;
}

Status CsvLexer::emit_field(std::string_view tail, bool quoted,
                           const FieldCallback& on_field) {
    CsvField field;
    field.row = row_;
    field.column = column_;
    field.source_line = physical_line_;
    field.quoted = quoted;

    if (pending_active_) {
        // 跨块字段 / 引号字段：尾段拼进暂存，回调看到的是完整字段内容。
        if (pending_.size() + tail.size() > options_.max_field_bytes) {
            return ErrorCode::OutOfRange;
        }
        pending_.append(tail.data(), tail.size());
        field.text = std::string_view(pending_);
    } else {
        field.text = tail;  // 完整落在本块内的无引号字段：零拷贝指向 Chunk
    }

    ++column_;
    ++row_fields_;
    // 回调必须在清空暂存之前：跨块/引号字段的 text 指向 pending_，先 clear 会让
    // 回调看到一个长度还在、内容已失效的视图。
    if (on_field) on_field(field);

    pending_active_ = false;
    pending_.clear();  // 只清长度，容量留着给下一个字段复用
    return ErrorCode::Ok;
}

Status CsvLexer::end_row(const FieldCallback&) {
    // 纯空行（一个字段都没交出）：默认忽略，且不占用行号。
    if (row_fields_ == 0 && options_.skip_empty_lines) {
        column_ = 1;
        state_ = State::Begin;
        return ErrorCode::Ok;
    }
    ++rows_;
    ++row_;
    column_ = 1;
    row_fields_ = 0;
    state_ = State::Begin;
    return ErrorCode::Ok;
}

Status CsvLexer::feed(std::string_view chunk, const FieldCallback& on_field) {
    const char delimiter = options_.delimiter;
    const char quote = options_.quote;

    std::size_t i = 0;
    std::size_t field_start = 0;  // 本块内无引号字段的起点（跨块由 pending_ 续接）

    while (i < chunk.size()) {
        const char c = chunk[i];

        // 源物理行号：引号内的换行也计入（逻辑记录号 row_ 不增）。
        // 这样诊断能报"源文件第几行"，而不是"第几条记录"。
        if (c == '\r') {
            ++physical_line_;
            physical_skip_lf_ = true;
        } else if (c == '\n') {
            if (!physical_skip_lf_) ++physical_line_;
            physical_skip_lf_ = false;
        } else {
            physical_skip_lf_ = false;
        }

        // 上一块以 '\r' 结束：紧随的 '\n' 属于同一个行尾，必须吞掉。
        // skip_lf_ 只在 end_row 之后置位，此时一定处于 Begin/Unquoted，不会误伤引号内容。
        if (skip_lf_) {
            skip_lf_ = false;
            if (c == '\n') {
                ++i;
                field_start = i;
                continue;
            }
        }

        switch (state_) {
            case State::Quoted:
                if (c == quote) {
                    state_ = State::QuoteInQuoted;
                } else if (const Status st = push_pending(c); st != ErrorCode::Ok) {
                    return st;
                }
                ++i;
                break;

            case State::QuoteInQuoted:
                if (c == quote) {
                    // "" → 一个字面量引号
                    if (const Status st = push_pending(quote); st != ErrorCode::Ok) return st;
                    state_ = State::Quoted;
                    ++i;
                } else {
                    // 闭合引号已出现，交由 AfterQuoted 吸收到分隔符/行尾。
                    state_ = State::AfterQuoted;
                }
                break;

            case State::AfterQuoted:
                if (c == delimiter) {
                    if (const Status st = emit_field({}, true, on_field); st != ErrorCode::Ok) {
                        return st;
                    }
                    state_ = State::Begin;
                    ++i;
                    field_start = i;
                } else if (c == '\n' || c == '\r') {
                    if (const Status st = emit_field({}, true, on_field); st != ErrorCode::Ok) {
                        return st;
                    }
                    if (const Status st = end_row(on_field); st != ErrorCode::Ok) return st;
                    skip_lf_ = (c == '\r');
                    ++i;
                    field_start = i;
                } else {
                    ++i;  // RFC 4180 不允许闭合引号后多出字符；宽容跳过，不猜语义
                }
                break;

            case State::Begin:
            case State::Unquoted:
                if (c == delimiter) {
                    const Status st = emit_field(chunk.substr(field_start, i - field_start),
                                                 false, on_field);
                    if (st != ErrorCode::Ok) return st;
                    state_ = State::Begin;
                    ++i;
                    field_start = i;
                } else if (c == '\n' || c == '\r') {
                    // row_fields_ > 0 表示已交过本行之前的字段（行尾紧跟分隔符，如 "1,"）：
                    // 按 RFC 4180 这里仍有一个空字段，必须交出去，否则列数与表头不符。
                    const bool has_field =
                        (state_ == State::Unquoted) || pending_active_ || row_fields_ > 0;
                    if (has_field) {
                        const Status st = emit_field(chunk.substr(field_start, i - field_start),
                                                     false, on_field);
                        if (st != ErrorCode::Ok) return st;
                    } else if (!options_.skip_empty_lines) {
                        // 空行也要占一个字段位，否则"记录数 = 行数"对不上。
                        if (const Status st = emit_field({}, false, on_field); st != ErrorCode::Ok) {
                            return st;
                        }
                    }
                    if (const Status st = end_row(on_field); st != ErrorCode::Ok) return st;
                    skip_lf_ = (c == '\r');
                    ++i;
                    field_start = i;
                } else if (c == quote && state_ == State::Begin) {
                    state_ = State::Quoted;
                    pending_active_ = true;
                    pending_.clear();
                    ++i;
                } else {
                    if (state_ == State::Begin) {
                        state_ = State::Unquoted;
                        field_start = i;
                    }
                    ++i;
                }
                break;
        }
    }

    // 块尾：无引号字段还没结束 → 已消费部分搬进暂存，下块续接。
    // （Quoted / QuoteInQuoted 的内容本身就是逐字节进 pending_ 的，无需额外搬；
    //   AfterQuoted 的字段内容也已在 pending_ 里，等分隔符/行尾/EOF 再交。）
    if (state_ == State::Unquoted && field_start < chunk.size()) {
        const std::size_t n = chunk.size() - field_start;
        if (pending_.size() + n > options_.max_field_bytes) return ErrorCode::OutOfRange;
        pending_.append(chunk.data() + field_start, n);
        pending_active_ = true;
    }
    return ErrorCode::Ok;
}

Status CsvLexer::finish(const FieldCallback& on_field) {
    if (state_ == State::Quoted) {
        return ErrorCode::ParseError;  // 引号未闭合
    }
    // QuoteInQuoted：输入在闭合引号之后立刻结束（"abc" 这种）→ 视为已闭合。
    const bool quoted = (state_ == State::AfterQuoted) || (state_ == State::QuoteInQuoted);
    // row_fields_ > 0 && state_ == Begin：输入以分隔符结尾（"a,b" 后的 "1,"）→ 末尾还有一个空字段。
    const bool trailing_empty = (state_ == State::Begin) && row_fields_ > 0;
    if (quoted || state_ == State::Unquoted || pending_active_ || trailing_empty) {
        if (const Status st = emit_field({}, quoted, on_field); st != ErrorCode::Ok) {
            return st;
        }
    }
    if (row_fields_ > 0) {
        ++rows_;
        ++row_;
    }
    column_ = 1;
    row_fields_ = 0;
    state_ = State::Begin;
    pending_active_ = false;
    pending_.clear();
    skip_lf_ = false;
    return ErrorCode::Ok;
}

}  // namespace termchart::ingest
