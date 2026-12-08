// glyph_allocator.hpp —— 字形输出的分配器适配
//
// 文档原本建议自造 `GlyphAllocator` 虚基类 + `void* ctx`。这里改用标准库的
// `std::pmr::memory_resource`：它已经是"带 state 的分配器抽象"，Arena 只需继承
// 它，测试可以用 `std::pmr::unsynchronized_pool_resource`，不需要再发明一层。
//
// FrameArena 是唯一自造的便利类：整形/排版按帧跑，每帧几百个字形，用栈上单调
// 缓冲避免每帧 malloc。它不实现 memory_resource，而是**持有**一个
// monotonic_buffer_resource 并把指针发出去——这样调用方拿到的仍是标准接口。
#ifndef TERMCHART_TEXT_SHAPING_GLYPH_ALLOCATOR_HPP
#define TERMCHART_TEXT_SHAPING_GLYPH_ALLOCATOR_HPP

#include <cstddef>
#include <memory_resource>

#include "termchart/export.hpp"

namespace termchart::text_shaping {

using GlyphResource = std::pmr::memory_resource;

[[nodiscard]] inline GlyphResource* default_glyph_resource() noexcept {
    return std::pmr::get_default_resource();
}

// 每帧复用的单调缓冲。reset() 不归还内存，只回退指针——正是排版热路径想要的。
class TERMCHART_API FrameArena {
public:
    explicit FrameArena(std::size_t bytes = 8192);
    ~FrameArena();

    FrameArena(const FrameArena&) = delete;
    FrameArena& operator=(const FrameArena&) = delete;

    [[nodiscard]] GlyphResource* resource() noexcept;
    void reset() noexcept;

private:
    struct Impl;
    Impl* impl_;
};

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_GLYPH_ALLOCATOR_HPP
