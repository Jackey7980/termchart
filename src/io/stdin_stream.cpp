#include "termchart/io/stdin_stream.hpp"

#include <utility>

namespace termchart::io {

StdinStream::StdinStream() noexcept : StdinStream(stdin) {}

StdinStream::StdinStream(std::FILE* file, std::size_t chunk) noexcept
    : file_(file),
      buf_(chunk == 0 ? std::size_t{1} : chunk),
      chunk_(chunk == 0 ? std::size_t{1} : chunk) {}

StdinStream::StdinStream(StdinStream&& other) noexcept
    : file_(other.file_),
      buf_(std::move(other.buf_)),
      chunk_(other.chunk_),
      eof_(other.eof_) {
    other.file_ = nullptr;
    other.eof_ = true;
}

StdinStream& StdinStream::operator=(StdinStream&& other) noexcept {
    if (this != &other) {
        file_ = other.file_;
        buf_ = std::move(other.buf_);
        chunk_ = other.chunk_;
        eof_ = other.eof_;
        other.file_ = nullptr;
        other.eof_ = true;
    }
    return *this;
}

bool StdinStream::read_chunk(Chunk& out) noexcept {
    if (file_ == nullptr || eof_) return false;
    if (buf_.empty()) buf_.resize(chunk_);
    // fread 短读是合法的（管道可能只到货一部分），不当 EOF；只有读到 0 字节才收尾。
    const std::size_t got = std::fread(buf_.data(), 1, buf_.size(), file_);
    if (got == 0) {
        eof_ = true;
        return false;
    }
    out = Chunk(buf_.data(), got);
    return true;
}

}  // namespace termchart::io
