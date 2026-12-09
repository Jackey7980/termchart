#pragma once
// data/core/dtype.hpp —— 元素类型别名、标量码、通分与饱和转换。
//
// 规范来源：data_layer_conventions v5.0
//   §3  标量别名与十种白名单
//   §18 二元通分规则表（整数位宽公式 / 浮点分档 / >64 位拒绝）
//   §19 浮点互转三态与 NaN/inf 传播
//   §20 saturate_cast（能钳就钳，不能钳就报错）
//   §21 标量白名单
//
// 与 L04 结构文档的差异（文档要求「运行时 dtype 枚举 + 65 格提升表」，与
// conventions §8「禁止复刻完整 NumPy dtype 系统」冲突）：此处以 conventions 为准，
// 通分在编译期由 trait 完成；运行期只保留一个不参与运算的 ScalarCode 用于
// 渲染层类型擦除（§27.2）。

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include "termchart/core/error.hpp"
#include "termchart/core/expected.hpp"
#include "termchart/math/vec/unit.hpp"

namespace termchart::data {

// ---------------------------------------------------------------------------
// §3 标量别名：f = 浮点（不指具体 float）、i = 有符号、u = 无符号
// ---------------------------------------------------------------------------
using f32 = float;
using f64 = double;
using i8 = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

// ---------------------------------------------------------------------------
// §21.1 白名单十种：u8/u16/u32/u64/i8/i16/i32/i64/f32/f64
// ---------------------------------------------------------------------------
template <class T>
struct is_scalar
    : std::bool_constant<std::is_same_v<T, u8> || std::is_same_v<T, u16> || std::is_same_v<T, u32> ||
                         std::is_same_v<T, u64> || std::is_same_v<T, i8> || std::is_same_v<T, i16> ||
                         std::is_same_v<T, i32> || std::is_same_v<T, i64> || std::is_same_v<T, f32> ||
                         std::is_same_v<T, f64>> {};

template <class T>
inline constexpr bool is_scalar_v = is_scalar<T>::value;

// ---------------------------------------------------------------------------
// §27.2 运行期标量码：仅供渲染/跨动态库擦除层使用，**不参与运算通分**。
// ---------------------------------------------------------------------------
enum class ScalarCode : std::uint8_t { U8 = 0, U16, U32, U64, I8, I16, I32, I64, F32, F64 };

template <class T>
[[nodiscard]] constexpr ScalarCode scalar_code_of() noexcept {
    static_assert(is_scalar_v<T>, "scalar_code_of 只接受十种白名单标量；其他类型请先转换");
    if constexpr (std::is_same_v<T, u8>) {
        return ScalarCode::U8;
    } else if constexpr (std::is_same_v<T, u16>) {
        return ScalarCode::U16;
    } else if constexpr (std::is_same_v<T, u32>) {
        return ScalarCode::U32;
    } else if constexpr (std::is_same_v<T, u64>) {
        return ScalarCode::U64;
    } else if constexpr (std::is_same_v<T, i8>) {
        return ScalarCode::I8;
    } else if constexpr (std::is_same_v<T, i16>) {
        return ScalarCode::I16;
    } else if constexpr (std::is_same_v<T, i32>) {
        return ScalarCode::I32;
    } else if constexpr (std::is_same_v<T, i64>) {
        return ScalarCode::I64;
    } else if constexpr (std::is_same_v<T, f32>) {
        return ScalarCode::F32;
    } else {
        return ScalarCode::F64;
    }
}

template <ScalarCode C>
struct scalar_of;
template <>
struct scalar_of<ScalarCode::U8> {
    using type = u8;
};
template <>
struct scalar_of<ScalarCode::U16> {
    using type = u16;
};
template <>
struct scalar_of<ScalarCode::U32> {
    using type = u32;
};
template <>
struct scalar_of<ScalarCode::U64> {
    using type = u64;
};
template <>
struct scalar_of<ScalarCode::I8> {
    using type = i8;
};
template <>
struct scalar_of<ScalarCode::I16> {
    using type = i16;
};
template <>
struct scalar_of<ScalarCode::I32> {
    using type = i32;
};
template <>
struct scalar_of<ScalarCode::I64> {
    using type = i64;
};
template <>
struct scalar_of<ScalarCode::F32> {
    using type = f32;
};
template <>
struct scalar_of<ScalarCode::F64> {
    using type = f64;
};

template <ScalarCode C>
using scalar_of_t = typename scalar_of<C>::type;

inline constexpr std::size_t kScalarCodeCount = 10;

[[nodiscard]] constexpr std::size_t scalar_size_of(ScalarCode c) noexcept {
    switch (c) {
        case ScalarCode::U8:
        case ScalarCode::I8:
            return 1;
        case ScalarCode::U16:
        case ScalarCode::I16:
            return 2;
        case ScalarCode::U32:
        case ScalarCode::I32:
        case ScalarCode::F32:
            return 4;
        case ScalarCode::U64:
        case ScalarCode::I64:
        case ScalarCode::F64:
            return 8;
    }
    return 0;
}

[[nodiscard]] constexpr const char* scalar_code_name(ScalarCode c) noexcept {
    switch (c) {
        case ScalarCode::U8:
            return "u8";
        case ScalarCode::U16:
            return "u16";
        case ScalarCode::U32:
            return "u32";
        case ScalarCode::U64:
            return "u64";
        case ScalarCode::I8:
            return "i8";
        case ScalarCode::I16:
            return "i16";
        case ScalarCode::I32:
            return "i32";
        case ScalarCode::I64:
            return "i64";
        case ScalarCode::F32:
            return "f32";
        case ScalarCode::F64:
            return "f64";
    }
    return "?";
}

// ---------------------------------------------------------------------------
// 元素结构自省（§2/§7）：Unit<N,S> 与标量两种形态；不递归、不摊平。
// ---------------------------------------------------------------------------
template <class T>
struct is_unit_like : std::false_type {};
template <std::size_t N, class S>
struct is_unit_like<termchart::math::vec::Unit<N, S>> : std::true_type {};

template <class T>
inline constexpr bool is_unit_like_v = is_unit_like<T>::value;

template <class T>
inline constexpr std::size_t unit_n_of_v = 1;

template <std::size_t N, class S>
inline constexpr std::size_t unit_n_of_v<termchart::math::vec::Unit<N, S>> = N;

template <class T>
struct element_scalar {
    using type = T;
};
template <std::size_t N, class S>
struct element_scalar<termchart::math::vec::Unit<N, S>> {
    using type = S;
};
template <class T>
using element_scalar_t = typename element_scalar<T>::type;

// ---------------------------------------------------------------------------
// §18 二元通分：整数按「最大位宽 + 符号混合」取最小标准类型，浮点按分档。
// ---------------------------------------------------------------------------
namespace detail {

template <class T>
inline constexpr int bits_of_v = static_cast<int>(sizeof(T) * 8);

template <class T>
inline constexpr bool is_float_scalar_v = std::is_floating_point_v<T>;

// 整数通分：need = max(wa, wb) + (符号混合 ? 1 : 0)
template <class A, class B>
[[nodiscard]] constexpr auto promote_int() noexcept {
    constexpr int wa = bits_of_v<A>;
    constexpr int wb = bits_of_v<B>;
    constexpr bool mixed = std::is_signed_v<A> != std::is_signed_v<B>;
    constexpr int need = (wa > wb ? wa : wb) + (mixed ? 1 : 0);
    constexpr bool want_signed = std::is_signed_v<A> || std::is_signed_v<B>;
    if constexpr (need <= 8) {
        return want_signed ? i8{} : u8{};
    } else if constexpr (need <= 16) {
        return want_signed ? i16{} : u16{};
    } else if constexpr (need <= 32) {
        return want_signed ? i32{} : u32{};
    } else {
        return want_signed ? i64{} : u64{};
    }
}

}  // namespace detail

// 标量对通分（§18.2 整数 / §18.3 浮点分档）
template <class A, class B>
struct common_scalar {
    static_assert(is_scalar_v<A> && is_scalar_v<B>,
                  "通分只接受十种白名单标量；请确认元素类型的 Scalar 分量");

    static constexpr bool af = detail::is_float_scalar_v<A>;
    static constexpr bool bf = detail::is_float_scalar_v<B>;

    static constexpr bool a_wide_int = (std::is_same_v<A, i64> || std::is_same_v<A, u64>);
    static constexpr bool b_wide_int = (std::is_same_v<B, i64> || std::is_same_v<B, u64>);

    // §18.3 档二：i64/u64 与浮点混合直接拒绝（会静默丢精度）
    static_assert(!(af && b_wide_int) && !(bf && a_wide_int),
                  "i64/u64 与浮点混合不允许自动通分：53 位尾数放不下；"
                  "请显式 to<f64>() 或改用更窄整数");

    using type = std::conditional_t<(af || bf),
                                    std::conditional_t<std::is_same_v<A, f64> || std::is_same_v<B, f64>, f64, f32>,
                                    decltype(detail::promote_int<A, B>())>;
};

template <class A, class B>
using common_scalar_t = typename common_scalar<A, B>::type;

// 元素级通分（§24.8 分量级广播：一边是 Unit<1> 就广播，否则 N 必须相等）
template <class A, class B>
struct common_element {
    static constexpr std::size_t na = unit_n_of_v<A>;
    static constexpr std::size_t nb = unit_n_of_v<B>;
    static_assert(na == nb || na == 1 || nb == 1,
                  "元素分量数不同且没有一方为 1：分量级广播只有 Unit<1> 可扩展，"
                  "需要外积请显式使用 outer(a,b)");
    static constexpr std::size_t n = (na > nb ? na : nb);
    static constexpr bool any_unit = is_unit_like_v<A> || is_unit_like_v<B>;
    using scalar = common_scalar_t<element_scalar_t<A>, element_scalar_t<B>>;
    using type = std::conditional_t<any_unit, termchart::math::vec::Unit<n, scalar>, scalar>;
};

template <class A, class B>
using common_element_t = typename common_element<A, B>::type;

// ---------------------------------------------------------------------------
// §18.1 策略标签：全库唯一定义处
// ---------------------------------------------------------------------------
struct Wrap {};     // 同类型窄整数回绕（语法糖默认）
struct Promote {};  // 提升到更宽类型再算
struct Checked {};  // 遇 NaN/inf/溢出立即失败

// ---------------------------------------------------------------------------
// §19.2 转换三态
// ---------------------------------------------------------------------------
enum class Convert : std::uint8_t { Exact = 0, Lossy, Overflow };

// §19.2 无损判定：Exact 无损 / Lossy 丢精度不溢出 / Overflow 超范围
template <class To, class From>
[[nodiscard]] constexpr Convert is_lossless(From v) noexcept {
    static_assert(is_scalar_v<To> && is_scalar_v<From>, "is_lossless 只接受白名单标量");
    using C = std::common_type_t<To, From>;
    constexpr bool to_f = std::is_floating_point_v<To>;
    constexpr bool from_f = std::is_floating_point_v<From>;

    if constexpr (to_f && from_f) {
        if constexpr (sizeof(To) >= sizeof(From)) {
            return Convert::Exact;
        } else {
            // f64 → f32：可能溢出，也可能丢精度
            const f64 d = static_cast<f64>(v);
            if (!std::isfinite(d)) {
                return Convert::Exact;  // inf/NaN 在 f32 仍是 inf/NaN
            }
            if (std::fabs(d) > static_cast<f64>(std::numeric_limits<f32>::max())) {
                return Convert::Overflow;
            }
            return (static_cast<f64>(static_cast<f32>(d)) == d) ? Convert::Exact : Convert::Lossy;
        }
    } else if constexpr (!to_f && !from_f) {
        if constexpr (std::is_same_v<To, From>) {
            return Convert::Exact;
        } else {
            if constexpr (std::is_signed_v<From> && !std::is_signed_v<To>) {
                if (v < 0) {
                    return Convert::Overflow;
                }
            }
            const C cv = static_cast<C>(v);
            if (cv > static_cast<C>(std::numeric_limits<To>::max())) {
                return Convert::Overflow;
            }
            if constexpr (std::is_signed_v<To>) {
                if (cv < static_cast<C>(std::numeric_limits<To>::min())) {
                    return Convert::Overflow;
                }
            }
            return Convert::Exact;
        }
    } else if constexpr (from_f && !to_f) {
        if (!std::isfinite(static_cast<f64>(v))) {
            return Convert::Overflow;
        }
        const f64 d = static_cast<f64>(v);
        if (d > static_cast<f64>(std::numeric_limits<To>::max()) ||
            d < static_cast<f64>(std::numeric_limits<To>::min())) {
            return Convert::Overflow;
        }
        const f64 t = static_cast<f64>(static_cast<To>(d));
        return (t == d) ? Convert::Exact : Convert::Lossy;
    } else {  // 整数 → 浮点
        const f64 d = static_cast<f64>(v);
        const C back = static_cast<C>(d);
        return (back == v) ? Convert::Exact : Convert::Lossy;
    }
}

// ---------------------------------------------------------------------------
// §20 saturate_cast：能钳就钳（inf 有方向）、NaN 任何模式都失败。
// ---------------------------------------------------------------------------
namespace detail {

template <class To, class From>
[[nodiscard]] constexpr Result<To> saturate_one(From v) noexcept {
    if constexpr (std::is_floating_point_v<From>) {
        if (std::isnan(v)) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
        if (!std::isfinite(v)) {
            const bool neg = (v < 0);
            if constexpr (std::is_integral_v<To>) {
                return neg ? std::numeric_limits<To>::min() : std::numeric_limits<To>::max();
            } else {
                return neg ? -std::numeric_limits<To>::infinity() : std::numeric_limits<To>::infinity();
            }
        }
    }

    if constexpr (std::is_integral_v<To> && std::is_floating_point_v<From>) {
        const f64 d = static_cast<f64>(v);
        // 用 2^N 边界判断，避免 max() 转 double 后舍入导致漏判
        // std::ldexp 在 libc++ 不是 constexpr：用 constexpr 循环乘 2 代替
        constexpr f64 hi = [] {
            f64 r = 1.0;
            for (int i = 0; i < static_cast<int>(sizeof(To) * 8)
                             - (std::is_signed_v<To> ? 1 : 0); ++i) r *= 2.0;
            return r;
        }();
        constexpr f64 lo = std::is_signed_v<To> ? -hi : 0.0;
        if (d >= hi) {
            return std::numeric_limits<To>::max();
        }
        if (d <= lo) {
            return std::numeric_limits<To>::min();
        }
        return static_cast<To>(d);
    } else if constexpr (std::is_integral_v<To> && std::is_integral_v<From>) {
        if constexpr (std::is_signed_v<From> && !std::is_signed_v<To>) {
            if (v < 0) {
                return To{0};
            }
        }
        using Wide = std::conditional_t<(sizeof(To) >= sizeof(From)), To, From>;
        const Wide w = static_cast<Wide>(v);
        if (w > static_cast<Wide>(std::numeric_limits<To>::max())) {
            return std::numeric_limits<To>::max();
        }
        if constexpr (std::is_signed_v<To>) {
            if (w < static_cast<Wide>(std::numeric_limits<To>::min())) {
                return std::numeric_limits<To>::min();
            }
        }
        return static_cast<To>(w);
    } else {
        // 浮点目标或浮点→浮点：直接转换（NaN 已在上面拦掉）
        return static_cast<To>(v);
    }
}

}  // namespace detail

// 标量版
template <class To, class From>
[[nodiscard]] constexpr Result<To> saturate_cast(From v) noexcept {
    static_assert(is_scalar_v<To> && is_scalar_v<From>, "saturate_cast 只接受白名单标量");
    return detail::saturate_one<To>(v);
}

// Unit 版：逐分量钳位，任一分量 NaN 即整体失败
template <class To, class From>
[[nodiscard]] constexpr Result<To> saturate_cast(const From& v) noexcept
    requires(is_unit_like_v<To> || is_unit_like_v<From>) {
    static_assert(unit_n_of_v<To> == unit_n_of_v<From>,
                  "分量数不同不能饱和转换；需要广播请先 broadcast 或显式构造");
    To out{};
    for (std::size_t k = 0; k < unit_n_of_v<To>; ++k) {
        const auto r = detail::saturate_one<element_scalar_t<To>>(v[k]);
        if (!r) {
            return Unexpected{r.error()};
        }
        out[k] = r.value();
    }
    return out;
}

// §20 Checked 版：inf 也失败（NaN 本就失败）
namespace detail {
template <class To, class From>
[[nodiscard]] constexpr Result<To> saturate_checked_one(From v) noexcept {
    if constexpr (std::is_floating_point_v<From>) {
        if (!std::isfinite(static_cast<f64>(v))) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
    }
    return saturate_one<To>(v);
}
}  // namespace detail

template <class To, class From>
[[nodiscard]] constexpr Result<To> saturate_cast(From v, Checked) noexcept {
    static_assert(is_scalar_v<To> && is_scalar_v<From>, "saturate_cast 只接受白名单标量");
    return detail::saturate_checked_one<To>(v);
}

template <class To, class From>
[[nodiscard]] constexpr Result<To> saturate_cast(const From& v, Checked) noexcept
    requires(is_unit_like_v<To> || is_unit_like_v<From>) {
    To out{};
    for (std::size_t k = 0; k < unit_n_of_v<To>; ++k) {
        const auto r = detail::saturate_checked_one<element_scalar_t<To>>(v[k]);
        if (!r) {
            return Unexpected{r.error()};
        }
        out[k] = r.value();
    }
    return out;
}

// ---------------------------------------------------------------------------
// §19.1 to<To>：库统一窄化入口（逐分量处理 Unit）
// ---------------------------------------------------------------------------
template <class To, class From>
[[nodiscard]] constexpr To to(From v) noexcept {
    if constexpr (is_unit_like_v<To> || is_unit_like_v<From>) {
        static_assert(unit_n_of_v<To> == unit_n_of_v<From>,
                      "分量数不同不能 to<>；需要广播请先 broadcast 或显式构造");
        To out{};
        for (std::size_t k = 0; k < unit_n_of_v<To>; ++k) {
            out[k] = static_cast<element_scalar_t<To>>(v[k]);
        }
        return out;
    } else {
        static_assert(is_scalar_v<To> && is_scalar_v<From>, "to<> 只接受白名单标量或 Unit");
        return static_cast<To>(v);
    }
}

// ---------------------------------------------------------------------------
// §19.5 谓词与三分类（只判断不拦截）
// ---------------------------------------------------------------------------
enum class Classify : std::uint8_t { Finite = 0, Inf, NaN };

template <class T>
[[nodiscard]] constexpr Classify classify_scalar(T v) noexcept {
    if constexpr (std::is_floating_point_v<T>) {
        if (std::isnan(v)) {
            return Classify::NaN;
        }
        if (!std::isfinite(v)) {
            return Classify::Inf;
        }
        return Classify::Finite;
    } else {
        return Classify::Finite;
    }
}

template <class T>
[[nodiscard]] constexpr bool is_finite(T v) noexcept {
    return classify_scalar(v) == Classify::Finite;
}

template <class T>
[[nodiscard]] constexpr bool is_nan(T v) noexcept {
    return classify_scalar(v) == Classify::NaN;
}

template <class T>
[[nodiscard]] constexpr bool is_inf(T v) noexcept {
    return classify_scalar(v) == Classify::Inf;
}

}  // namespace termchart::data
