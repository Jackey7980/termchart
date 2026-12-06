#include "termchart/io/buffer_pool.hpp"

#include <algorithm>
#include <utility>

namespace termchart::io {
namespace {

constexpr std::size_t kMinBlock = 64u * 1024u;  // 与 kDefaultChunkSize 对齐

}  // namespace

BufferPool& BufferPool::thread_instance() noexcept {
    // function-local thread_local：首次使用时构造，线程退出时析构，无静态初始化顺序问题。
    static thread_local BufferPool pool;
    return pool;
}

BufferPool::Lease BufferPool::borrow(std::size_t min_bytes) {
    // 取第一个够大的空闲块（空闲块很少，线性扫描比索引结构更省）。
    for (auto it = free_.begin(); it != free_.end(); ++it) {
        if ((*it)->size() >= min_bytes) {
            auto block = std::move(*it);
            free_.erase(it);
            return Lease(this, std::move(block));
        }
    }
    const std::size_t capacity = std::max(kMinBlock, min_bytes);
    return Lease(this, std::make_unique<std::vector<char>>(capacity));
}

void BufferPool::give_back(std::unique_ptr<std::vector<char>> block) noexcept {
    if (block == nullptr) return;
    if (free_.size() >= max_idle_) {
        // 超出上限：直接释放（unique_ptr 析构），宁可下次再分配也不让池无限膨胀。
        block.reset();
        return;
    }
    free_.push_back(std::move(block));
}

BufferPool::Lease::~Lease() { release(); }

BufferPool::Lease::Lease(Lease&& other) noexcept
    : pool_(other.pool_), block_(std::move(other.block_)) {
    other.pool_ = nullptr;
}

BufferPool::Lease& BufferPool::Lease::operator=(Lease&& other) noexcept {
    if (this != &other) {
        release();
        pool_ = other.pool_;
        block_ = std::move(other.block_);
        other.pool_ = nullptr;
    }
    return *this;
}

std::span<char> BufferPool::Lease::bytes() const noexcept {
    if (block_ == nullptr) return {};
    return std::span<char>(block_->data(), block_->size());
}

void BufferPool::Lease::release() noexcept {
    if (block_ == nullptr) return;
    // 池可能已被销毁（线程退出顺序），此时只释放块本身。
    if (pool_ != nullptr) {
        pool_->give_back(std::move(block_));
    }
    block_.reset();
    pool_ = nullptr;
}

}  // namespace termchart::io
