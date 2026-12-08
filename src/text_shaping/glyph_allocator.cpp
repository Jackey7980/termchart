// glyph_allocator.cpp —— FrameArena 实现（std::pmr 单调缓冲的持有者）
#include "termchart/text_shaping/glyph_allocator.hpp"

#include <memory>

namespace termchart::text_shaping {

struct FrameArena::Impl {
    explicit Impl(std::size_t bytes)
        : buffer(std::make_unique<std::byte[]>(bytes == 0 ? 1 : bytes)),
          resource(buffer.get(), bytes == 0 ? 1 : bytes) {}

    std::unique_ptr<std::byte[]> buffer;
    std::pmr::monotonic_buffer_resource resource;
};

FrameArena::FrameArena(std::size_t bytes) : impl_(new Impl(bytes)) {}

FrameArena::~FrameArena() { delete impl_; }

GlyphResource* FrameArena::resource() noexcept { return &impl_->resource; }

void FrameArena::reset() noexcept { impl_->resource.release(); }

}  // namespace termchart::text_shaping
