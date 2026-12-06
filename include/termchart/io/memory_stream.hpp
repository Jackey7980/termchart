// io/memory_stream.hpp —— 内存字节流（L2）
//
// 用途：内置数据、测试数据、已解码的 HTTP body。不涉及 I/O，read_chunk 只是把
// 视图切成若干块交给调用方，因此「跨块」行为可以用极小 chunk 精确测出来。
//
// 两种所有权：
//   * MemoryStream(std::string_view) —— 不拥有，调用方保证 bytes 活到流析构；
//   * MemoryStream(std::string)      —— 拥有（move 进来），视图指向自身缓冲，
//     因此本类 move 之后会重建视图，不会悬垂。
#ifndef TERMCHART_IO_MEMORY_STREAM_HPP
#define TERMCHART_IO_MEMORY_STREAM_HPP

#include <cstddef>
#include <string>
#include <string_view>

#include "termchart/export.hpp"
#include "termchart/io/stream_base.hpp"

namespace termchart::io {

class TERMCHART_API MemoryStream {
public:
    // 不拥有。chunk 决定每次 read_chunk 交出的最大字节数。
    explicit MemoryStream(std::string_view bytes,
                          std::size_t chunk = kDefaultChunkSize) noexcept;

    // 拥有（move）。视图指向内部缓冲，类被移动后自动重建。
    explicit MemoryStream(std::string bytes, std::size_t chunk = kDefaultChunkSize);

    MemoryStream(MemoryStream&& other) noexcept;
    MemoryStream& operator=(MemoryStream&& other) noexcept;
    MemoryStream(const MemoryStream&) = delete;
    MemoryStream& operator=(const MemoryStream&) = delete;
    ~MemoryStream() = default;

    [[nodiscard]] bool read_chunk(Chunk& out) noexcept;
    [[nodiscard]] bool eof() const noexcept { return pos_ >= view_.size(); }
    [[nodiscard]] StreamKind kind() const noexcept { return StreamKind::Memory; }

    // 剩余未读字节数。
    [[nodiscard]] std::size_t remaining() const noexcept { return view_.size() - pos_; }
    // 原始源（含已读部分）；调用方只读。
    [[nodiscard]] std::string_view view() const noexcept { return view_; }

    // 回到开头（测试与多趟扫描用）。
    void rewind() noexcept { pos_ = 0; }

private:
    void rebind() noexcept;  // 拥有模式下把 view_ 指回 owned_

    std::string owned_;         // 拥有模式的数据
    std::string_view view_;     // 指向 owned_ 或外部 bytes
    std::size_t pos_ = 0;
    std::size_t chunk_ = kDefaultChunkSize;
    bool owns_ = false;
};

}  // namespace termchart::io

#endif  // TERMCHART_IO_MEMORY_STREAM_HPP
