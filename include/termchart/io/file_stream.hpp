// io/file_stream.hpp —— 本地文件字节流（L2）
//
// 两条读取路径，**互斥**（这是本文件的核心决策）：
//   1. mmap 路径（默认优先）：整个文件映射进地址空间，read_chunk 直接把映射区的
//      一段视图交出去，whole() 给出全量 span。零拷贝、零额外缓冲、**不经 buffer_pool**。
//   2. 分块路径（兜底）：mmap 不可用（空文件、管道、/proc 类特殊文件、平台限制）时，
//      退回 64KB 缓冲反复 fread。Chunk 只在下次 read_chunk 前有效。
//
// 为什么不用 std::ifstream：GB 级 CSV 用 iostream 读要走 streambuf 的逐字符拷贝，
// 比 raw fread 慢一个量级；而且拿不到「整文件已就绪的连续地址」这件事，mmap 省掉的
// 正是那一次全量拷贝。
//
// 中文路径：Windows 侧用 CreateFileW（UTF-8 → UTF-16 在 cpp 内转换），POSIX 侧直接
// ::open。公开头里没有任何平台 #ifdef。
#ifndef TERMCHART_IO_FILE_STREAM_HPP
#define TERMCHART_IO_FILE_STREAM_HPP

#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/io/stream_base.hpp"

namespace termchart::io {

class TERMCHART_API FileStream {
public:
    // 打开文件。prefer_mmap=false 强制走分块路径（测试两条路径等价性用）。
    // 失败返回 ErrorCode::IoError。
    [[nodiscard]] static Result<FileStream> open(const std::string& path,
                                                 std::size_t chunk = kDefaultChunkSize,
                                                 bool prefer_mmap = true);

    FileStream() noexcept = default;
    ~FileStream() noexcept;
    FileStream(FileStream&& other) noexcept;
    FileStream& operator=(FileStream&& other) noexcept;
    FileStream(const FileStream&) = delete;
    FileStream& operator=(const FileStream&) = delete;

    [[nodiscard]] bool read_chunk(Chunk& out) noexcept;
    [[nodiscard]] bool eof() const noexcept;
    [[nodiscard]] StreamKind kind() const noexcept {
        return mapped_ ? StreamKind::FileMapped : StreamKind::File;
    }

    // mmap 模式下返回整个文件（一次给出，不消耗游标）；分块模式下为空 span。
    [[nodiscard]] std::span<const char> whole() const noexcept;

    [[nodiscard]] bool is_mapped() const noexcept { return mapped_; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    // 分块模式已消费字节数；mmap 模式等于游标位置。
    [[nodiscard]] std::size_t position() const noexcept { return pos_; }

    void close() noexcept;

private:
    void release() noexcept;  // 幂等释放（映射/文件句柄/缓冲）
    bool map_file(const std::string& path) noexcept;
    bool open_buffered(const std::string& path) noexcept;

    // 平台句柄（POSIX: 映射地址；Win32: file handle）。void* 让公开头保持零 #ifdef。
    void* map_view_ = nullptr;
    void* file_handle_ = nullptr;
    void* map_handle_ = nullptr;
    std::size_t size_ = 0;
    std::size_t pos_ = 0;          // 已交出字节数
    std::vector<char> buf_;        // 分块模式缓冲
    std::size_t buf_len_ = 0;
    std::size_t chunk_ = kDefaultChunkSize;
    bool mapped_ = false;
    bool open_ = false;
};

}  // namespace termchart::io

#endif  // TERMCHART_IO_FILE_STREAM_HPP
