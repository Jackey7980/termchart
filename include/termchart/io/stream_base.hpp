// io/stream_base.hpp —— 字节流契约（L2，header-only）
//
// 本层只做「字节 → 文本/token」，流抽象只有一件事：交出一块字节，交不交得出来用
// bool 表达。**Chunk 是字节块边界，不是行边界**：一行、一个字段、一个 JSON 字符串
// 都可能横跨两次 read_chunk，词法状态机必须能跨块续接（见 io/csv_lexer.hpp）。
//
// 生命周期（最容易踩的坑）：
//   * Chunk 是 std::string_view，**不拥有内存**；它的有效期只到下一次 read_chunk /
//     析构为止。要跨块保留必须拷进自己的缓冲（词法器内部就是这么做的）。
//   * 严禁让 Chunk 指向已被释放/被覆盖的临时缓冲——mmap 源能活到 close()，分块读
//     源不能。
//
// 错误模型：全库唯一 Result<T, ErrorCode>（core/expected.hpp）。本文件不引入第二
// 种错误类型；打开失败一律 Result，读过程中「没有更多字节」不是错误，返回 false。
#ifndef TERMCHART_IO_STREAM_BASE_HPP
#define TERMCHART_IO_STREAM_BASE_HPP

#include <concepts>
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace termchart::io {

// 一次交出的字节块（视图，不拥有）。
using Chunk = std::string_view;

// 默认分块大小：64KB。选它是因为 L2 缓存友好，且 GB 级文件用不到 16M 次系统调用。
inline constexpr std::size_t kDefaultChunkSize = 64u * 1024u;

// 流来源。只为诊断/日志区分，不参与分发（分发靠静态类型 + concept）。
enum class StreamKind : unsigned char {
    Memory = 0,
    File = 1,
    FileMapped = 2,  // mmap 成功：Chunk 直接指向映射区，零拷贝
    Stdin = 3,
};

// 流契约（结构化概念，替代虚函数基类）——**只要求能交出字节块**：
//   bool read_chunk(Chunk& out)  成功取到非空块返回 true；EOF 返回 false（out 不动）
// 刻意不要求 eof()/kind()：它们只是"可选元数据"，不是"能不能喂给 L02"的判据。
// 自定义流（网络、压缩、内存环形缓冲……）只要能交块就能直接用，不必为了满足概念
// 去写一个假的 kind()。需要这两个信息时用下面的 stream_eof()/stream_kind() 探测：
// 有就取，没有就给安全默认值，由 read_chunk 的 false 作为唯一权威的结束信号。
template <class S>
concept ByteStream = requires(S& stream, Chunk& out) {
    { stream.read_chunk(out) } -> std::convertible_to<bool>;
};

// 可选属性探测。SFINAE 分支用 if constexpr，绝不会硬实例化不存在的成员。
template <class S>
[[nodiscard]] StreamKind stream_kind(const S& stream) {
    if constexpr (requires { { stream.kind() } -> std::convertible_to<StreamKind>; }) {
        return static_cast<StreamKind>(stream.kind());
    } else {
        (void)stream;
        return StreamKind::Memory;
    }
}

template <class S>
[[nodiscard]] bool stream_eof(const S& stream) {
    if constexpr (requires { { stream.eof() } -> std::convertible_to<bool>; }) {
        return static_cast<bool>(stream.eof());
    } else {
        (void)stream;
        return false;  // 未知：以 read_chunk 的返回值为准
    }
}

// 回调式流适配器：把任意"给我一块字节"的拉模式回调包成 ByteStream。
// 这样 L02 接 gzip / socket / 自定义容器时不用再改 ByteStream 概念或写完整流类。
template <class F>
    requires std::invocable<F&, Chunk&> &&
             std::convertible_to<std::invoke_result_t<F&, Chunk&>, bool>
class CallbackStream {
public:
    explicit CallbackStream(F fn, StreamKind kind = StreamKind::Memory)
        : fn_(std::move(fn)), kind_(kind) {}

    [[nodiscard]] bool read_chunk(Chunk& out) {
        if (eof_) return false;
        if (!static_cast<bool>(std::invoke(fn_, out))) {
            eof_ = true;
            return false;
        }
        return true;
    }
    [[nodiscard]] bool eof() const noexcept { return eof_; }
    [[nodiscard]] StreamKind kind() const noexcept { return kind_; }

private:
    F fn_;
    StreamKind kind_ = StreamKind::Memory;
    bool eof_ = false;
};

template <class F>
CallbackStream(F, StreamKind = StreamKind::Memory) -> CallbackStream<std::decay_t<F>>;

// 读完整个流到 out（用于小文件/测试；大文件请勿调用，直接流式消费）。
template <ByteStream S>
std::size_t read_all(S& stream, std::string& out) {
    Chunk chunk;
    std::size_t total = 0;
    while (stream.read_chunk(chunk)) {
        out.append(chunk.data(), chunk.size());
        total += chunk.size();
    }
    return total;
}

}  // namespace termchart::io

#endif  // TERMCHART_IO_STREAM_BASE_HPP
