// @concept C-07 —— 本文件落地：无 RTTI 的编译期类型标识（S14.2，header-only）
// type_id.hpp —— 无 RTTI 的编译期类型标识（S14.2，header-only）
//   调用：TypedScalar::TypedScalar()/id()/value()/is()。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_UTIL_POLYMORPH_TYPE_ID_HPP
#define TERMCHART_UTIL_POLYMORPH_TYPE_ID_HPP

#include <cstdint>

namespace termchart::util::polymorph {

template <class T>
inline constexpr char type_token = 0;

// 函数地址作 id：不同模板实例地址不同，链接期常量，不需要 typeid / dynamic_cast。
template <class T>
[[nodiscard]] constexpr const void* type_id() noexcept {
    return &type_token<T>;
}

// 类型擦除的小容器：只存 POD 句柄/整数，不放不可搬类型（C ABI 纪律）。
// 命名 SmallAny 与 polymorph/small_any.hpp 的字节存储版同名异构（错误清单核查
// 时发现，single_include 拼接即 ODR 冲突），改 TypedScalar 以名如实。
class TypedScalar {
public:
    constexpr TypedScalar() noexcept = default;
    template <class T>
    constexpr explicit TypedScalar(T value) noexcept : id_(type_id<T>()), value_(static_cast<std::int64_t>(value)) {}

    [[nodiscard]] constexpr const void* id() const noexcept { return id_; }
    [[nodiscard]] constexpr std::int64_t value() const noexcept { return value_; }
    template <class T>
    [[nodiscard]] constexpr bool is() const noexcept { return id_ == type_id<T>(); }

private:
    const void* id_ = nullptr;
    std::int64_t value_ = 0;
};

}  // namespace termchart::util::polymorph

#endif  // TERMCHART_UTIL_POLYMORPH_TYPE_ID_HPP
