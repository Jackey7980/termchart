#include "termchart/data/core/storage.hpp"

#include <cstring>
#include <new>

namespace termchart::data {

Buffer::Buffer(std::size_t bytes) : bytes_(bytes) {
    if (bytes_ != 0) {
        p_ = ::operator new(bytes_, std::align_val_t{kBufferAlign});
    }
}

Buffer::~Buffer() {
    if (p_ != nullptr) {
        ::operator delete(p_, std::align_val_t{kBufferAlign});
    }
}

std::shared_ptr<Buffer> Buffer::allocate(std::size_t bytes) { return std::make_shared<Buffer>(bytes); }

std::shared_ptr<Buffer> Buffer::clone() const {
    auto copy = allocate(bytes_);
    if (bytes_ != 0 && p_ != nullptr) {
        std::memcpy(copy->p_, p_, bytes_);
    }
    return copy;
}

}  // namespace termchart::data
