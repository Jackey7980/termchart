// io/line_reader.hpp —— 分块按行读取（L2）
//
// 用途**收窄**（看 io/csv_lexer.hpp 的说明）：只服务无引号语义的纯行文本（日志、
// 纯文本行扫描、`.tsv` 这类没有"单元格内换行"的格式）。**严禁把它当成
// csv_lexer / json_lexer 的前置喂料器**——先按行切会把引号内的换行切成两段残缺数据。
//
// 行尾口径：`\n`、`\r\n` 与**单独的 `\r`**（旧 Mac）都切行，行内容不含行尾符。
// 单独的 `\r` 是真实数据里的常客：不认它，整段文件会被读成一行，或者行尾残留 `\r`
// 让后续的 stod/atof 直接失败（文档 7.3 的防雷点）。
//
// 不 OOM：任意长的单行走"compact + 缓冲翻倍"续读，最坏只增长到该行自身长度
// （行必须放得下，没有第二条路）。
//
// 生命周期：`next()` 交出的 string_view 指向内部缓冲（或 from_string 持有的串），
// 有效期到下一次 next()/close() 为止；要跨行保留请自行拷贝。
//
// 另：`io/csv_lexer.hpp` 的 `CsvLexer` 才是认引号的、可跨 Chunk 续接的路径。
#ifndef TERMCHART_IO_LINE_READER_HPP
#define TERMCHART_IO_LINE_READER_HPP

#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"

namespace termchart::io {

class TERMCHART_API LineReader {
public:
    LineReader() noexcept = default;
    ~LineReader() noexcept;
    LineReader(LineReader&& other) noexcept;
    LineReader& operator=(LineReader&& other) noexcept;
    LineReader(const LineReader&) = delete;
    LineReader& operator=(const LineReader&) = delete;

    [[nodiscard]] bool valid() const noexcept { return file_ != nullptr || owns_string_; }

    // 打开文件（二进制读）。失败返回错误码（IoError 等）。
    [[nodiscard]] static Result<LineReader> open(const std::string& path) noexcept;

    // 内存源（测试 / 小文件 / 已下载的文本）。零 I/O，永不为空失败。
    [[nodiscard]] static LineReader from_string(std::string text) noexcept;

    // 取下一行（不含行尾）。返回 false = 流结束；有效期见文件头注释。
    [[nodiscard]] bool next(std::string_view& line) noexcept;

    void close() noexcept;

private:
    // 从内存源切一行。
    bool next_from_owned(std::string_view& line) noexcept;
    // 续读一块到 buf_；返回读到的字节数（0 = EOF）。
    std::size_t fill() noexcept;

    std::FILE* file_ = nullptr;
    std::string owned_;              // from_string 源
    bool owns_string_ = false;       // from_string 构造过（空串也是合法源）
    std::vector<char> buf_;          // 分块缓冲
    std::size_t buf_len_ = 0;        // 有效字节
    std::size_t buf_pos_ = 0;        // 消费游标
    std::size_t owned_pos_ = 0;      // 内存源游标
    bool skip_lf_ = false;           // 上一行以 '\r' 结束，紧随的 '\n' 属于同一个行尾
};

}  // namespace termchart::io

#endif  // TERMCHART_IO_LINE_READER_HPP
