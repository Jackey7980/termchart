// math/vec/unit.hpp —— 唯一向量模板 Unit<Dim, Scalar>（策略 A，L1）
//
// 设计取舍（相对策略 A 文档的两处刻意偏差）：
//   1. 文档用"匿名 union + 命名成员"实现 v.x/v.y；匿名 struct 是 GNU 扩展，
//      本工程 -Wpedantic + CI -Werror 会直接报错。改为 Dim=2/3 偏特化**直接放命名成员**，
//      operator[] 用 constexpr switch 映射，同样零额外内存、标准合规。
//   2. 不对齐强加 alignas：Unit<3,float> 强对齐到 16 会多占 4 字节且制造平台差异，
//      自然对齐才是稳定的 ABI 基线（见结构文档对照表）。
//
// 主力四组（2/3 维 × float/double）在 .cpp 显式实例化 + 头文件 extern template；
// 其它组合照常隐式实例化，无运行时分支。
#ifndef TERMCHART_MATH_VEC_UNIT_HPP
#define TERMCHART_MATH_VEC_UNIT_HPP

#include <cmath>
#include <concepts>
#include <cstddef>
#include <type_traits>

namespace termchart::math::vec {

namespace detail {

// CRTP 公共运算：所有维度/标量共用一份实现，偏特化只负责存储与下标。
template <class Derived, std::size_t Dim, class Scalar>
struct UnitOps {
    [[nodiscard]] constexpr Derived operator+(const Derived& rhs) const noexcept {
        Derived out{};
        for (std::size_t i = 0; i < Dim; ++i) out[i] = self()[i] + rhs[i];
        return out;
    }
    [[nodiscard]] constexpr Derived operator-(const Derived& rhs) const noexcept {
        Derived out{};
        for (std::size_t i = 0; i < Dim; ++i) out[i] = self()[i] - rhs[i];
        return out;
    }
    [[nodiscard]] constexpr Derived operator-() const noexcept {
        Derived out{};
        for (std::size_t i = 0; i < Dim; ++i) out[i] = -self()[i];
        return out;
    }
    [[nodiscard]] constexpr Derived operator*(Scalar s) const noexcept {
        Derived out{};
        for (std::size_t i = 0; i < Dim; ++i) out[i] = self()[i] * s;
        return out;
    }
    [[nodiscard]] constexpr Derived operator/(Scalar s) const noexcept {
        Derived out{};
        for (std::size_t i = 0; i < Dim; ++i) out[i] = self()[i] / s;
        return out;
    }
    constexpr Derived& operator+=(const Derived& rhs) noexcept {
        Derived& me = self_mut();
        for (std::size_t i = 0; i < Dim; ++i) me[i] += rhs[i];
        return me;
    }
    constexpr Derived& operator-=(const Derived& rhs) noexcept {
        Derived& me = self_mut();
        for (std::size_t i = 0; i < Dim; ++i) me[i] -= rhs[i];
        return me;
    }
    constexpr Derived& operator*=(Scalar s) noexcept {
        Derived& me = self_mut();
        for (std::size_t i = 0; i < Dim; ++i) me[i] *= s;
        return me;
    }

    [[nodiscard]] constexpr Scalar dot(const Derived& rhs) const noexcept {
        Scalar acc{};
        for (std::size_t i = 0; i < Dim; ++i) acc += self()[i] * rhs[i];
        return acc;
    }
    [[nodiscard]] inline Scalar length() const noexcept {
        return static_cast<Scalar>(std::sqrt(static_cast<double>(dot(self()))));
    }
    [[nodiscard]] inline Derived normalized() const noexcept {
        const Scalar len = length();
        return len > Scalar{} ? self() / len : Derived{};
    }

private:
    [[nodiscard]] constexpr const Derived& self() const noexcept {
        return static_cast<const Derived&>(*this);
    }
    [[nodiscard]] constexpr Derived& self_mut() noexcept {
        return static_cast<Derived&>(*this);
    }
};

}  // namespace detail

// 主模板：任意维度，只有 data[Dim] + 下标访问。
template <std::size_t Dim, class Scalar = double>
struct Unit : detail::UnitOps<Unit<Dim, Scalar>, Dim, Scalar> {
    Scalar data[Dim]{};

    constexpr Unit() noexcept = default;

    template <class... Args>
        requires(sizeof...(Args) == Dim && (std::convertible_to<Args, Scalar> && ...))
    constexpr Unit(Args... args) noexcept : data{static_cast<Scalar>(args)...} {}

    [[nodiscard]] constexpr Scalar& operator[](std::size_t i) noexcept { return data[i]; }
    [[nodiscard]] constexpr const Scalar& operator[](std::size_t i) const noexcept { return data[i]; }
    [[nodiscard]] static constexpr std::size_t size() noexcept { return Dim; }
};

// Dim=2：x/y 直接是成员，不多占 z/w。
template <class Scalar>
struct Unit<2, Scalar> : detail::UnitOps<Unit<2, Scalar>, 2, Scalar> {
    Scalar x{};
    Scalar y{};

    constexpr Unit() noexcept = default;
    constexpr Unit(Scalar x_, Scalar y_) noexcept : x(x_), y(y_) {}

    [[nodiscard]] constexpr Scalar& operator[](std::size_t i) noexcept {
        return i == 0 ? x : y;
    }
    [[nodiscard]] constexpr const Scalar& operator[](std::size_t i) const noexcept {
        return i == 0 ? x : y;
    }
    [[nodiscard]] static constexpr std::size_t size() noexcept { return 2; }
};

// Dim=3：x/y/z。
template <class Scalar>
struct Unit<3, Scalar> : detail::UnitOps<Unit<3, Scalar>, 3, Scalar> {
    Scalar x{};
    Scalar y{};
    Scalar z{};

    constexpr Unit() noexcept = default;
    constexpr Unit(Scalar x_, Scalar y_, Scalar z_) noexcept : x(x_), y(y_), z(z_) {}

    [[nodiscard]] constexpr Scalar& operator[](std::size_t i) noexcept {
        return i == 0 ? x : (i == 1 ? y : z);
    }
    [[nodiscard]] constexpr const Scalar& operator[](std::size_t i) const noexcept {
        return i == 0 ? x : (i == 1 ? y : z);
    }
    [[nodiscard]] static constexpr std::size_t size() noexcept { return 3; }
};

// 相等比较写成自由函数：C++20 的 member operator== 会生成反向候选，
// GCC 在 -Wall 下会对同名类型比较报 "ambiguous, even though reversed"；自由函数没有该问题。
template <std::size_t Dim, class Scalar>
[[nodiscard]] constexpr bool operator==(const Unit<Dim, Scalar>& a,
                                        const Unit<Dim, Scalar>& b) noexcept {
    for (std::size_t i = 0; i < Dim; ++i) {
        if (!(a[i] == b[i])) return false;
    }
    return true;
}

// 图形领域惯用名：Vec 就是 Unit，不是新类型。
template <std::size_t Dim, class Scalar = double>
using Vec = Unit<Dim, Scalar>;

// 欧氏距离：单模板适配全部维度/标量；std::sqrt 非 constexpr，故为 inline。
template <std::size_t Dim, class Scalar>
[[nodiscard]] inline Scalar distance(const Unit<Dim, Scalar>& a,
                                     const Unit<Dim, Scalar>& b) noexcept {
    Scalar sum{};
    for (std::size_t i = 0; i < Dim; ++i) {
        const Scalar delta = a[i] - b[i];
        sum += delta * delta;
    }
    return static_cast<Scalar>(std::sqrt(static_cast<double>(sum)));
}

// 仅 Dim=3 提供叉积。
template <class Scalar>
[[nodiscard]] constexpr Unit<3, Scalar> cross(const Unit<3, Scalar>& a,
                                              const Unit<3, Scalar>& b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

// 主力四组：外部 TU 不再各自生成，链接库里的预实例化版本。
extern template struct Unit<2, float>;
extern template struct Unit<2, double>;
extern template struct Unit<3, float>;
extern template struct Unit<3, double>;

extern template float distance<2, float>(const Unit<2, float>&, const Unit<2, float>&);
extern template double distance<2, double>(const Unit<2, double>&, const Unit<2, double>&);
extern template float distance<3, float>(const Unit<3, float>&, const Unit<3, float>&);
extern template double distance<3, double>(const Unit<3, double>&, const Unit<3, double>&);

}  // namespace termchart::math::vec

#endif  // TERMCHART_MATH_VEC_UNIT_HPP
