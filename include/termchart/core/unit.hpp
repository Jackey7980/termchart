// @concept C-09 —— 本文件落地：长度单位（1/64 定点 + 三精度档 + 单位族标签）
// unit.hpp —— 长度单位（1/64 定点 + 三精度档 + 单位族标签）
//
// 设计依据 `widget_app层_工业级扩充(3)(1).md` 1.5 节：
//
// 1. **一格是抽象正方形，边长 1**。几何层没有宽高比、没有像素、没有 8×16
//    —— 这些只在 adapter 落笔那一瞬出现。所以 `termchart` 画出来的圆是椭圆，
//    这是"格空间里的圆"，不是 bug（必须写在 API 注释里，否则第一个用户就来报）。
//
// 2. **存储用整数定点，进制 2**：1 格 = 64 单位，与 `core::SubRect` 的 1/64 亚格
//    完全对齐（复用同一套换算，不新造一套亚格定义）。三精度档由"能否整除"
//    判定：1/4 格 = 16 单位（盲文一点）、1/2 格 = 32 单位（`▀`/`▄`）、1 格 = 64。
//    换算全部是编译期整数比，因此**零误差**——`5 × (1/5)` 这类累加在 double 里
//    会漂，在这里不会。
//
// 3. **三个单位族，两种进制性质**：格族的进制是常数（编译期），像素族与排版族
//    的进制是运行期数据（字体度量 + 字号 + DPI）。所以本头**零常数**——不存 8、16、
//    也不存"某台机器的 cell_px"，跨族换算一律过 `layout::Metrics`。
//
// 4. **跨单位算术不可见**：`Length<Cell> + Length<Px>` 没有共同运算符，直接编译失败。
//    想相加必须显式写一次换算（`layout/metrics.hpp` 的跨族函数），这是"换单位必须
//    显式"的编译期强制，而不是代码风格约定。
//
// 5. **中间过程一律禁取整**：`Length` 从不自己 snap；`snap` 只在 adapter 末端发生，
//    单值默认 Nearest，一组值用最大余数法分配（保证总和不变）。
#ifndef TERMCHART_CORE_UNIT_HPP
#define TERMCHART_CORE_UNIT_HPP

#include <compare>
#include <cstddef>
#include <cstdint>
#include <span>

namespace termchart::core {

// 单位族标签。**只有同族才能算术**——这是 S1.3 的编译期强制点。
enum class UnitTag : std::uint8_t {
    Cell = 0,  // 格族：常数进制（×2）
    Px = 1,    // 像素族：运行期进制（字体度量）
    Em = 2,    // 排版族：运行期进制（字号）
    Pt = 3,    // 排版族：1/72 英寸，运行期（DPI）
    Mm = 4,    // 排版族：毫米，运行期（DPI）
};

// 精度档。进制 2：小档 1/4 格、中档 1/2 格、大档 1 格。
// 它表示"这个长度**声明**到多细"，不是存储精度（存储恒为 1/64）。
enum class LengthPrecision : std::uint8_t {
    Quarter = 0,  // 1/4 格，盲文一点
    Half = 1,     // 1/2 格，半块字符
    Cell = 2,     // 1 格，一个字符位置
};

// 1 单位 = 1/64 格。与 `core::SubRect` 的 `kSubPerCell` 同值，二者必须一致
// （`static_assert` 在测试里守住，避免两套亚格定义悄悄分叉）。
inline constexpr std::int32_t kFixedPerUnit = 64;
inline constexpr std::int32_t kFixedPerQuarter = kFixedPerUnit / 4;  // 16
inline constexpr std::int32_t kFixedPerHalf = kFixedPerUnit / 2;     // 32
inline constexpr std::int32_t kFixedPerCell = kFixedPerUnit;         // 64

// 向下取整除法（负数也要向下，不能用 C++ 的向零截断）。
constexpr std::int32_t unit_floor_div(std::int32_t a, std::int32_t b) noexcept {
    const std::int32_t q = a / b;
    return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q;
}

// 一个长度：格族是"几格"，其它族是"几个该单位"（如 48_px = 48 个像素）。
// 内部统一 1/64 定点，因此 `1.5_cell`、`0.5_px` 都能精确表达。
template <UnitTag Tag>
class Length {
public:
    static constexpr UnitTag tag = Tag;
    static constexpr bool is_cell = (Tag == UnitTag::Cell);

    constexpr Length() noexcept = default;

    // ---- 工厂：格族三档 ------------------------------------------------
    // 参数是"该档的个数"，编译期整数比换算，零误差。
    static constexpr Length quarter(std::int32_t n) noexcept {
        return Length{n * kFixedPerQuarter};
    }
    static constexpr Length half(std::int32_t n) noexcept {
        return Length{n * kFixedPerHalf};
    }
    static constexpr Length cell(std::int32_t n) noexcept {
        return Length{n * kFixedPerCell};
    }
    // 非格族：整数个单位 / 定点小数个单位。
    static constexpr Length units(std::int32_t n) noexcept { return Length{n * kFixedPerUnit}; }
    static constexpr Length from_fixed(std::int32_t fixed) noexcept { return Length{fixed}; }

    // ---- 读数 ----------------------------------------------------------
    [[nodiscard]] constexpr std::int32_t fixed() const noexcept { return value_; }
    // 整格数（向负无穷取整）：布局与落笔用。中间过程不许取整，只有这里显式暴露。
    [[nodiscard]] constexpr std::int32_t floor_units() const noexcept {
        return unit_floor_div(value_, kFixedPerUnit);
    }
    [[nodiscard]] constexpr bool empty() const noexcept { return value_ == 0; }
    [[nodiscard]] constexpr bool negative() const noexcept { return value_ < 0; }

    // ---- 精度判定（三档）-----------------------------------------------
    // `is_*_exact` 回答"这个长度是否正好落在那档上"，是 `len_cast` 的无损判据。
    [[nodiscard]] constexpr bool is_cell_exact() const noexcept {
        return value_ % kFixedPerCell == 0;
    }
    [[nodiscard]] constexpr bool is_half_exact() const noexcept {
        return value_ % kFixedPerHalf == 0;
    }
    [[nodiscard]] constexpr bool is_quarter_exact() const noexcept {
        return value_ % kFixedPerQuarter == 0;
    }
    // 声明的精度档：越细的档越"诚实"。
    [[nodiscard]] constexpr LengthPrecision precision() const noexcept {
        if (is_cell_exact()) {
            return LengthPrecision::Cell;
        }
        if (is_half_exact()) {
            return LengthPrecision::Half;
        }
        if (is_quarter_exact()) {
            return LengthPrecision::Quarter;
        }
        return LengthPrecision::Quarter;  // 比 1/4 更细：仍按最细档报告
    }

    // ---- 同族算术（跨族无运算符 → 编译失败）----------------------------
    friend constexpr Length operator+(Length a, Length b) noexcept {
        return Length{a.value_ + b.value_};
    }
    friend constexpr Length operator-(Length a, Length b) noexcept {
        return Length{a.value_ - b.value_};
    }
    friend constexpr Length operator-(Length a) noexcept { return Length{-a.value_}; }
    constexpr Length& operator+=(Length o) noexcept {
        value_ += o.value_;
        return *this;
    }
    constexpr Length& operator-=(Length o) noexcept {
        value_ -= o.value_;
        return *this;
    }
    // 与纯数量的乘除（缩放）：不改变单位族。
    constexpr Length& operator*=(std::int32_t k) noexcept {
        value_ *= k;
        return *this;
    }

    friend constexpr bool operator==(Length, Length) noexcept = default;
    friend constexpr auto operator<=>(Length, Length) noexcept = default;

private:
    explicit constexpr Length(std::int32_t fixed) noexcept : value_(fixed) {}
    std::int32_t value_ = 0;
};

using CellLength = Length<UnitTag::Cell>;
using PxLength = Length<UnitTag::Px>;
using EmLength = Length<UnitTag::Em>;
using PtLength = Length<UnitTag::Pt>;
using MmLength = Length<UnitTag::Mm>;

// ---- 降档：显式 len_cast（S1.4）----------------------------------------
// 换档**必须**写一次，避免"以为是整数格、其实带半格"的静默截断。
// 结果同时给出 exact 标记：调用方要么断言 exact，要么显式接受取整。
template <UnitTag Tag>
struct LenCast {
    Length<Tag> value;  // 已按目标档对齐（不精确时向下取整）
    bool exact = false; // 原值是否无损落到目标档
};

// 目标档 → 需要的定点对齐粒度。
constexpr std::int32_t fixed_grain(LengthPrecision p) noexcept {
    switch (p) {
        case LengthPrecision::Quarter:
            return kFixedPerQuarter;
        case LengthPrecision::Half:
            return kFixedPerHalf;
        case LengthPrecision::Cell:
            return kFixedPerCell;
    }
    return kFixedPerCell;
}

// 显式换到目标精度档：向下取整到该档粒度，并报告是否无损。
template <LengthPrecision To, UnitTag Tag>
[[nodiscard]] constexpr LenCast<Tag> len_cast(Length<Tag> v) noexcept {
    const std::int32_t grain = fixed_grain(To);
    const std::int32_t fixed = v.fixed();
    const bool exact = (fixed % grain == 0);
    const std::int32_t aligned = exact ? fixed : unit_floor_div(fixed, grain) * grain;
    return LenCast<Tag>{Length<Tag>::from_fixed(aligned), exact};
}

// 无损判据：不真正转换，只回答"能不能"。
template <LengthPrecision To, UnitTag Tag>
[[nodiscard]] constexpr bool is_exact(Length<Tag> v) noexcept {
    return v.fixed() % fixed_grain(To) == 0;
}

// 溢出判据：换档后再做若干次算术是否会越过 int32。
//
// 换档本身只做除法，**永远**不溢出，所以判据不能落在"对齐后的商"上（那恒为真，
// 等于没检查）。这里守的是"聚合后的值"：布局累加、均分余数、两值相减都要在 int32
// 内，因此要求对齐后的值落在半量程内——两个同类值相加仍安全。
template <LengthPrecision To, UnitTag Tag>
[[nodiscard]] constexpr bool fits(Length<Tag> v) noexcept {
    const std::int32_t grain = fixed_grain(To);
    const std::int32_t aligned = unit_floor_div(v.fixed(), grain) * grain;
    return aligned <= INT32_MAX / 2 && aligned >= INT32_MIN / 2;
}

// 一组值是否全部可无缝换到目标档（`fits_all` 判的是"整组都不溢出"，
// 用最大余数法分配前先做这道体检）。
template <LengthPrecision To, UnitTag Tag>
[[nodiscard]] constexpr bool fits_all(std::span<const Length<Tag>> values) noexcept {
    for (const Length<Tag>& v : values) {
        if (!fits<To>(v)) {
            return false;
        }
    }
    return true;
}

// ---- 字面量后缀（S1.2）--------------------------------------------------
// `1_cell` / `1.5_cell` / `48_px` / `1_em`。裸数字在 widget 层被 `check_unit_literal`
// 门禁拦下，所以后缀不是可选风格，而是唯一写法。
namespace literals {

constexpr CellLength operator""_cell(unsigned long long v) noexcept {
    return CellLength::from_fixed(static_cast<std::int32_t>(v * kFixedPerCell));
}
// 浮点字面量：必须能精确落到 1/64 上，否则编译失败（而不是悄悄取整）。
consteval CellLength operator""_cell(long double v) {
    const long double scaled = v * static_cast<long double>(kFixedPerCell);
    if (scaled != static_cast<long double>(static_cast<std::int64_t>(scaled))) {
        throw "长度字面量超出 1/64 精度，无法精确表示（请改用更粗的值或显式 snap）";
    }
    return CellLength::from_fixed(static_cast<std::int32_t>(scaled));
}

constexpr PxLength operator""_px(unsigned long long v) noexcept {
    return PxLength::from_fixed(static_cast<std::int32_t>(v * kFixedPerUnit));
}
consteval PxLength operator""_px(long double v) {
    const long double scaled = v * static_cast<long double>(kFixedPerUnit);
    if (scaled != static_cast<long double>(static_cast<std::int64_t>(scaled))) {
        throw "像素字面量超出 1/64 精度，无法精确表示";
    }
    return PxLength::from_fixed(static_cast<std::int32_t>(scaled));
}

constexpr EmLength operator""_em(unsigned long long v) noexcept {
    return EmLength::from_fixed(static_cast<std::int32_t>(v * kFixedPerUnit));
}
consteval EmLength operator""_em(long double v) {
    const long double scaled = v * static_cast<long double>(kFixedPerUnit);
    if (scaled != static_cast<long double>(static_cast<std::int64_t>(scaled))) {
        throw "em 字面量超出 1/64 精度，无法精确表示";
    }
    return EmLength::from_fixed(static_cast<std::int32_t>(scaled));
}

}  // namespace literals
}  // namespace termchart::core

#endif  // TERMCHART_CORE_UNIT_HPP
