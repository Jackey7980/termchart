// @concept C-07 —— 本文件落地：小型任意值（固定容量内联存储的小型任意值）
// small_any.hpp —— 小型任意值
//   调用：SmallAny::SmallAny()/data()/size()/capacity()（用原始字节构造（调用方保证类型语义））；内联数据指针。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_UTIL_POLYMORPH_SMALL_ANY_HPP
#define TERMCHART_UTIL_POLYMORPH_SMALL_ANY_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::util::polymorph {

// 小型任意值：固定 32 字节内联存储，超限由调用方决定拒绝。
class SmallAny {
public:
    // 用原始字节构造（调用方保证类型语义）。
    explicit SmallAny(const void* data, std::size_t size) {
        if (data && size <= sizeof(storage_)) {
            for (std::size_t i = 0; i < size; ++i) storage_[i] = static_cast<const unsigned char*>(data)[i];
            size_ = size;
        }
    }
    // 内联数据指针。
    const void* data() const noexcept { return size_ ? storage_ : nullptr; }
    // 存储字节数。
    std::size_t size() const noexcept { return size_; }
    // 内联容量。
    static constexpr std::size_t capacity() noexcept { return sizeof(storage_); }
private:
    unsigned char storage_[32]{};
    std::size_t size_ = 0;
};

}  // namespace termchart::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_SMALL_ANY_HPP
