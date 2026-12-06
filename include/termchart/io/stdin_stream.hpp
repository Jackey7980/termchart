// io/stdin_stream.hpp —— 标准输入字节流（L2）
//
// 场景：`cat data.csv | ./chart`、CI 里的 heredoc、宿主把数据从管道灌进来。
//
// 三个约定：
//   * 不假设 stdin 可 seek，也不缓存整段：只按 chunk 反复 fread；
//   * 不做「读一行」语义（那是 io/line_reader.hpp 的 LineReader 的活），本类只给字节块；
//   * 构造时可以注入 FILE*，测试无需真重定向 stdin。
#ifndef TERMCHART_IO_STDIN_STREAM_HPP
#define TERMCHART_IO_STDIN_STREAM_HPP

#include <cstddef>
#include <cstdio>
#include <vector>

#include "termchart/export.hpp"
#include "termchart/io/stream_base.hpp"

namespace termchart::io {

class TERMCHART_API StdinStream {
public:
    // 默认包装 stdin。
    StdinStream() noexcept;
    // 注入任意可读 FILE*（测试用临时文件/管道）；不拥有，不 fclose。
    explicit StdinStream(std::FILE* file, std::size_t chunk = kDefaultChunkSize) noexcept;

    StdinStream(StdinStream&& other) noexcept;
    StdinStream& operator=(StdinStream&& other) noexcept;
    StdinStream(const StdinStream&) = delete;
    StdinStream& operator=(const StdinStream&) = delete;

    [[nodiscard]] bool read_chunk(Chunk& out) noexcept;
    [[nodiscard]] bool eof() const noexcept { return eof_; }
    [[nodiscard]] StreamKind kind() const noexcept { return StreamKind::Stdin; }

private:
    std::FILE* file_ = nullptr;
    std::vector<char> buf_;
    std::size_t chunk_ = kDefaultChunkSize;
    bool eof_ = false;
};

}  // namespace termchart::io

#endif  // TERMCHART_IO_STDIN_STREAM_HPP
