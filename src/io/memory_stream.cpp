#include "termchart/io/memory_stream.hpp"

#include <algorithm>
#include <utility>

namespace termchart::io {

MemoryStream::MemoryStream(std::string_view bytes, std::size_t chunk) noexcept
    : view_(bytes), chunk_(chunk == 0 ? 1 : chunk) {}

MemoryStream::MemoryStream(std::string bytes, std::size_t chunk)
    : owned_(std::move(bytes)), chunk_(chunk == 0 ? 1 : chunk), owns_(true) {
    rebind();
}

MemoryStream::MemoryStream(MemoryStream&& other) noexcept
    : owned_(std::move(other.owned_)),
      view_(other.view_),
      pos_(other.pos_),
      chunk_(other.chunk_),
      owns_(other.owns_) {
    // 拥有模式下 view_ 原本指向 other.owned_ 的缓冲；move 之后缓冲已归本对象，
    // 必须重新绑定，否则 Chunk 指向别人的内存。
    if (owns_) rebind();
    other.view_ = std::string_view{};
    other.pos_ = 0;
    other.owns_ = false;
}

MemoryStream& MemoryStream::operator=(MemoryStream&& other) noexcept {
    if (this != &other) {
        owned_ = std::move(other.owned_);
        view_ = other.view_;
        pos_ = other.pos_;
        chunk_ = other.chunk_;
        owns_ = other.owns_;
        if (owns_) rebind();
        other.view_ = std::string_view{};
        other.pos_ = 0;
        other.owns_ = false;
    }
    return *this;
}

bool MemoryStream::read_chunk(Chunk& out) noexcept {
    if (pos_ >= view_.size()) return false;
    const std::size_t n = std::min(chunk_, view_.size() - pos_);
    out = view_.substr(pos_, n);
    pos_ += n;
    return true;
}

void MemoryStream::rebind() noexcept {
    if (owns_) view_ = owned_;
}

}  // namespace termchart::io
