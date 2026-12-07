// ingest/parsers/csv_lexer.hpp —— 增量 CSV 词法器（L3）
// 从 L01_io 迁入：IO 层只负责字节读写，词法/解析语义归 ingest。
//
// 与 io/csv.hpp 的分工：
//   * csv.hpp       整段已在内存里 → 数值表（列主序 vector<vector<double>>）；
//   * csv_lexer.hpp 按 Chunk 增量喂字节 → 字段流（行/列/原文），不认识数字、不认识表头。
// 两条路径共用 RFC 4180 的语义，但**不共用实现**：一个要零拷贝切数字，一个要跨块
// 保状态，硬合并会让两边都变慢。
//
// 为什么必须增量：CSV 允许引号内换行（"张三\n男"）。先按 \n 切行会把一个单元格切成
// 两条残缺数据，后续列偏移全错。所以换行归属词法状态机，**line_reader 不得作为本类
// 的前置喂料器**（见 io/line_reader.hpp 的用途说明）。
//
// 跨块保留（三样东西，缺一不可）：
//   1. 引号开合状态；
//   2. 未完成 token 的暂存（pending_）；
//   3. 上一块末尾的 '\r'（等下一块首字节判断是 \r\n 还是单独的 \r）。
//
// 零拷贝口径：无引号字段且完整落在当前 Chunk 内 → 回调收到指向 Chunk 的 view；
// 引号字段（因为 "" 转义使切片不连续）与跨块字段 → 指向内部缓冲。两者都只在
// **回调期间有效**，要留存必须自己拷贝。
//
// 错误：未闭合引号、单字段超过 max_field_bytes → ErrorCode::ParseError / OutOfRange。
#ifndef TERMCHART_INGEST_CSV_LEXER_HPP
#define TERMCHART_INGEST_CSV_LEXER_HPP

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/io/stream_base.hpp"

namespace termchart::ingest {

struct CsvLexerOptions {
    char delimiter = ',';               // 单字符分隔符；不支持多字符
    char quote = '"';                   // RFC 4180 的双引号
    bool skip_empty_lines = true;       // 纯空行忽略（与常见数据分析工具一致）
    std::size_t max_field_bytes = 16u * 1024u * 1024u;  // 单字段上限，防恶意数据
};

// 一个字段。row/column 均从 1 起，column 是「本记录内第几个字段」。
struct CsvField {
    std::string_view text;
    std::size_t row = 1;          // 逻辑记录号（引号内换行不增加）
    std::size_t column = 1;       // 本记录内第几个字段
    std::size_t source_line = 1;  // 源物理行号（引号内换行也计入），诊断用
    bool quoted = false;
};

class TERMCHART_API CsvLexer {
public:
    using FieldCallback = std::function<void(const CsvField&)>;

    explicit CsvLexer(CsvLexerOptions options = {});

    // 喂一块字节。每完成一个字段回调一次（含行尾那个字段）。
    // 返回错误时词法器状态不可信，调用方应丢弃。
    [[nodiscard]] Status feed(std::string_view chunk, const FieldCallback& on_field);

    // 收尾：未闭合引号报错；否则把最后一段无换行结尾的字段/记录交出去。
    // 可以在没有 feed 的情况下直接调用（空输入 → 不产生字段）。
    [[nodiscard]] Status finish(const FieldCallback& on_field);

    // 已完成的记录数（含 finish 交出的最后一条）。
    [[nodiscard]] std::size_t rows() const noexcept { return rows_; }
    // 当前所在行号（1 起）。
    [[nodiscard]] std::size_t line() const noexcept { return row_; }

private:
    enum class State : unsigned char {
        Begin,         // 记录/字段起点
        Unquoted,      // 引号外字段
        Quoted,        // 引号内
        QuoteInQuoted, // 引号内刚读到 "（可能是转义或结束）
        AfterQuoted,   // 闭合引号后到分隔符之间的宽容吸收
    };

    Status emit_field(std::string_view tail, bool quoted, const FieldCallback& on_field);
    Status end_row(const FieldCallback& on_field);
    Status push_pending(char c) noexcept;

    CsvLexerOptions options_;
    State state_ = State::Begin;
    std::string pending_;          // 跨块/引号字段的暂存（clear 不释放容量）
    bool pending_active_ = false;  // pending_ 是否代表一个已开始的字段
    bool skip_lf_ = false;         // 上一字节是 \r，紧随的 \n 属于同一个行尾
    bool physical_skip_lf_ = false;  // 物理行计数用：\r\n 只算一行
    std::size_t physical_line_ = 1;  // 源行号（引号内换行也计入）
    std::size_t row_ = 1;
    std::size_t column_ = 1;
    std::size_t rows_ = 0;
    std::size_t row_fields_ = 0;   // 本记录已交出字段数（判断空行）
};

// 链路胶水：把字节流一路喂进词法器（文档里的「stream → csv_lexer」接线）。
// 词法器由调用方按需构造（options 在构造时给），这里只负责"读块 → feed → finish"。
// 分块读由流自己负责，不进 buffer_pool。
template <io::ByteStream S>
Status lex_csv_stream(S& stream, CsvLexer& lexer, const CsvLexer::FieldCallback& on_field) {
    io::Chunk chunk;
    while (stream.read_chunk(chunk)) {
        if (const Status st = lexer.feed(chunk, on_field); st != ErrorCode::Ok) return st;
    }
    return lexer.finish(on_field);
}

}  // namespace termchart::ingest

#endif  // TERMCHART_INGEST_CSV_LEXER_HPP
