// io/buffer_pool.hpp —— 线程本地块缓冲池（L2）
//
// 解决什么：分块读（文件兜底路径、stdin）每块都新建一个 64KB 缓冲，分配器压力不小；
// 池化后稳态下零分配。
//
// 作用域（**刻意收窄**）：
//   * mmap 路径**不经本池**——映射区已经就绪，再借块就是多一次拷贝；
//   * 只服务流式读取（stdin / 分块文件 / 未来网络流）。
//
// 线程模型：每线程一份池（function-local thread_local），无锁。Lease 持有块的所有权，
// 析构时**还回借出它的那个池**（池指针随 Lease 走），因此跨线程传 Lease 不会写错池。
//
// 为什么用 unique_ptr<块> 而不是池内索引：池的存储容器扩容会移动元素，索引一旦失效
// 就是悬垂；直接让 Lease 持有所有权，归还时判断空闲槽上限即可，无索引无移动问题。
#ifndef TERMCHART_IO_BUFFER_POOL_HPP
#define TERMCHART_IO_BUFFER_POOL_HPP

#include <cstddef>
#include <deque>
#include <memory>
#include <span>
#include <vector>

#include "termchart/export.hpp"

namespace termchart::io {

class TERMCHART_API BufferPool {
public:
    // 借出的块（RAII 归还）。move-only。
    class Lease {
    public:
        Lease() noexcept = default;
        ~Lease();
        Lease(Lease&& other) noexcept;
        Lease& operator=(Lease&& other) noexcept;
        Lease(const Lease&) = delete;
        Lease& operator=(const Lease&) = delete;

        // 池给的容量（>= 借出时请求的字节数）。
        [[nodiscard]] std::span<char> bytes() const noexcept;
        [[nodiscard]] std::size_t capacity() const noexcept {
            return block_ ? block_->size() : 0;
        }
        [[nodiscard]] bool valid() const noexcept { return block_ != nullptr; }

        // 提前归还（等价于析构），便于循环内复用同一作用域。
        void release() noexcept;

    private:
        friend class BufferPool;
        Lease(BufferPool* pool, std::unique_ptr<std::vector<char>> block) noexcept
            : pool_(pool), block_(std::move(block)) {}

        BufferPool* pool_ = nullptr;
        std::unique_ptr<std::vector<char>> block_;
    };

    // 本线程的池（function-local thread_local，构造顺序安全）。
    [[nodiscard]] static BufferPool& thread_instance() noexcept;

    // 借一块容量 >= min_bytes 的缓冲；池空或不够大时新建。
    [[nodiscard]] Lease borrow(std::size_t min_bytes);

    [[nodiscard]] std::size_t idle_slots() const noexcept { return free_.size(); }

    // 空闲槽上限：超过就丢弃归还的块（释放内存），防止池无限膨胀。
    void set_max_idle(std::size_t max_idle) noexcept { max_idle_ = max_idle; }

private:
    friend class Lease;
    void give_back(std::unique_ptr<std::vector<char>> block) noexcept;

    std::deque<std::unique_ptr<std::vector<char>>> free_;
    std::size_t max_idle_ = 8;
};

}  // namespace termchart::io

#endif  // TERMCHART_IO_BUFFER_POOL_HPP
