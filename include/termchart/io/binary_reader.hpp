// io/binary_reader.hpp —— 定长读取与字节序（L2，header-only）
//
// 给 parquet、自定义二进制源、PNG/MP4 这类「按字段解释字节」的场景用。
//
// 字节序：**不要手搓位运算**，也不要用 std::byteswap——那是 C++23 设施，本库定死
// C++20（这条比文档原文更正：`std::byteswap` 属于 C++23，C++20 用不了）。
// 这里的做法是按顺序取字节再移位组装，语义只有一处、不可能写反：
//   Little: v |= byte[i] << (8*i)     Big: v = (v << 8) | byte[i]
// 浮点用「按位重解释」：先读整数，再 memcpy 到 float/double，不经过任何数值转换。
//
// 越界一律 ErrorCode::OutOfRange（调用方据此判断"文件被截断"），不做 clamp。
#ifndef TERMCHART_IO_BINARY_READER_HPP
#define TERMCHART_IO_BINARY_READER_HPP

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <type_traits>

#include "termchart/core/expected.hpp"

namespace termchart::io {

enum class Endian : unsigned char {
    Little = 0,
    Big = 1,
};

// 显式字节交换（给"已经读成整数、但语义与源不同"的场景用）。
constexpr std::uint16_t byte_swap(std::uint16_t v) noexcept {
    return static_cast<std::uint16_t>((v >> 8) | (v << 8));
}
constexpr std::uint32_t byte_swap(std::uint32_t v) noexcept {
    return ((v & 0x000000FFu) << 24) | ((v & 0x0000FF00u) << 8) | ((v & 0x00FF0000u) >> 8) |
           ((v & 0xFF000000u) >> 24);
}
constexpr std::uint64_t byte_swap(std::uint64_t v) noexcept {
    return (static_cast<std::uint64_t>(byte_swap(static_cast<std::uint32_t>(v & 0xFFFFFFFFu))) << 32) |
           byte_swap(static_cast<std::uint32_t>(v >> 32));
}

class BinaryReader {
public:
    explicit BinaryReader(std::span<const std::byte> bytes,
                          Endian order = Endian::Little) noexcept
        : bytes_(bytes), order_(order) {}

    [[nodiscard]] bool eof() const noexcept { return pos_ >= bytes_.size(); }
    [[nodiscard]] std::size_t remaining() const noexcept { return bytes_.size() - pos_; }
    [[nodiscard]] std::size_t position() const noexcept { return pos_; }
    [[nodiscard]] Endian order() const noexcept { return order_; }

    // 越界时钳到末尾并返回 false（skip 不报错，便于"跳过未知扩展字段"）。
    bool skip(std::size_t count) noexcept {
        if (count > remaining()) {
            pos_ = bytes_.size();
            return false;
        }
        pos_ += count;
        return true;
    }
    void seek(std::size_t pos) noexcept { pos_ = pos > bytes_.size() ? bytes_.size() : pos; }
    void rewind() noexcept { pos_ = 0; }

    // 指定长度字节块（零拷贝视图，指向构造时的 span）。
    [[nodiscard]] Result<std::span<const std::byte>> read_bytes(std::size_t count) noexcept {
        if (count > remaining()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        auto out = bytes_.subspan(pos_, count);
        pos_ += count;
        return Result<std::span<const std::byte>>(out);
    }

    [[nodiscard]] Result<std::uint8_t> read_u8() noexcept { return read_unsigned<std::uint8_t>(); }
    [[nodiscard]] Result<std::uint16_t> read_u16() noexcept { return read_unsigned<std::uint16_t>(); }
    [[nodiscard]] Result<std::uint32_t> read_u32() noexcept { return read_unsigned<std::uint32_t>(); }
    [[nodiscard]] Result<std::uint64_t> read_u64() noexcept { return read_unsigned<std::uint64_t>(); }

    [[nodiscard]] Result<std::int8_t> read_i8() noexcept { return read_signed<std::int8_t>(); }
    [[nodiscard]] Result<std::int16_t> read_i16() noexcept { return read_signed<std::int16_t>(); }
    [[nodiscard]] Result<std::int32_t> read_i32() noexcept { return read_signed<std::int32_t>(); }
    [[nodiscard]] Result<std::int64_t> read_i64() noexcept { return read_signed<std::int64_t>(); }

    [[nodiscard]] Result<float> read_f32() noexcept { return read_float<float, std::uint32_t>(); }
    [[nodiscard]] Result<double> read_f64() noexcept { return read_float<double, std::uint64_t>(); }

private:
    template <class U>
    U assemble(const std::byte* p) const noexcept {
        static_assert(std::is_unsigned_v<U>, "assemble 只接受无符号类型");
        U value = U{0};
        if (order_ == Endian::Little) {
            for (std::size_t i = 0; i < sizeof(U); ++i) {
                value |= static_cast<U>(static_cast<unsigned>(p[i])) << (8u * i);
            }
        } else {
            for (std::size_t i = 0; i < sizeof(U); ++i) {
                value = static_cast<U>((value << 8) | static_cast<unsigned>(p[i]));
            }
        }
        return value;
    }

    template <class U>
    Result<U> read_unsigned() noexcept {
        if (sizeof(U) > remaining()) return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
        const U value = assemble<U>(bytes_.data() + pos_);
        pos_ += sizeof(U);
        return Result<U>(value);
    }

    template <class S>
    Result<S> read_signed() noexcept {
        using U = std::make_unsigned_t<S>;
        auto raw = read_unsigned<U>();
        if (!raw.has_value()) return Unexpected<ErrorCode>(raw.error());
        S value = 0;
        std::memcpy(&value, &raw.value(), sizeof(S));
        return Result<S>(value);
    }

    template <class F, class U>
    Result<F> read_float() noexcept {
        auto raw = read_unsigned<U>();
        if (!raw.has_value()) return Unexpected<ErrorCode>(raw.error());
        F value = 0;
        std::memcpy(&value, &raw.value(), sizeof(F));
        return Result<F>(value);
    }

    std::span<const std::byte> bytes_;
    Endian order_;
    std::size_t pos_ = 0;
};

}  // namespace termchart::io

#endif  // TERMCHART_IO_BINARY_READER_HPP
