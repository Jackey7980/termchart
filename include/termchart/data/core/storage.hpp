#pragma once
// data/core/storage.hpp —— 元素缓冲的持有者。
//
// 规范来源：data_layer_conventions v5.0 §14（缓冲三种归属 borrow/share/own）、
// §20.5（共享单元生命周期由 shared_ptr 管理）、§36（零依赖底线）。
//
// Buffer 只描述「一块按 32 字节对齐的字节内存」，不认识元素类型；
// 元素类型在 DataArray<T> 上，所以同一 Buffer 可被不同 T 的数组共享
// （§22.2：int32 视图与 float 视图共用内存）。

#include <cstddef>
#include <memory>

#include "termchart/export.hpp"

namespace termchart::data {

/// SIMD 读取友好：行首按 32 字节对齐（AVX2 一条指令内读完）。
inline constexpr std::size_t kBufferAlign = 32;

class TERMCHART_API Buffer {
public:
    Buffer() = delete;

    /// 分配 bytes 字节（32 字节对齐）。bytes==0 时合法且不分配。
    explicit Buffer(std::size_t bytes);

    ~Buffer();

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    /// 唯一推荐入口：共享所有权、可克隆、可跨 DataArray 共享。
    [[nodiscard]] static std::shared_ptr<Buffer> allocate(std::size_t bytes);

    [[nodiscard]] void* data() noexcept { return p_; }
    [[nodiscard]] const void* data() const noexcept { return p_; }
    [[nodiscard]] std::size_t bytes() const noexcept { return bytes_; }
    [[nodiscard]] bool valid() const noexcept { return p_ != nullptr; }

    /// 深拷贝（COW 的写时复制用）。
    [[nodiscard]] std::shared_ptr<Buffer> clone() const;

private:
    void* p_ = nullptr;
    std::size_t bytes_ = 0;
};

}  // namespace termchart::data
