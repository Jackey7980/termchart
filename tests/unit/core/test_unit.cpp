// test_unit.cpp —— 长度单位（S1.1 ~ S1.4）
//
// 这组断言守三件事：
//   1. 三精度档的判定的是"能否整除"，换档全部是整数乘除，**零误差**；
//   2. 跨单位族算术**不存在**——不是靠约定，而是编译期根本没有运算符；
//   3. 字面量是唯一写法，`1.5_cell` 精确落到 1/64，`1/7` 这种直接编译失败。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <span>
#include <type_traits>

#include "termchart/core/sub_rect.hpp"
#include "termchart/core/unit.hpp"

using namespace termchart::core;
using namespace termchart::core::literals;

namespace {

// 1/64 定点定义必须与 SubRect 的亚格**同值**：两套定义分叉会让布局与命中错位。
static_assert(kFixedPerUnit == static_cast<std::int32_t>(termchart::kSubPerCell));
static_assert(kFixedPerQuarter == static_cast<std::int32_t>(termchart::kSubPerQuarter));
static_assert(kFixedPerHalf == static_cast<std::int32_t>(termchart::kSubPerHalf));

namespace {

// 跨族算术是否存在的编译期探针。不用 requires-expression：GCC 在非模板上下文里
// 对无效运算符会直接报硬错误而不是求值为 false，用 void_t 才稳定。
template <typename A, typename B, typename = void>
struct has_add : std::false_type {};
template <typename A, typename B>
struct has_add<A, B, std::void_t<decltype(std::declval<A>() + std::declval<B>())>>
    : std::true_type {};

template <typename A, typename B, typename = void>
struct has_sub : std::false_type {};
template <typename A, typename B>
struct has_sub<A, B, std::void_t<decltype(std::declval<A>() - std::declval<B>())>>
    : std::true_type {};

template <typename A, typename B, typename = void>
struct has_eq : std::false_type {};
template <typename A, typename B>
struct has_eq<A, B, std::void_t<decltype(std::declval<A>() == std::declval<B>())>>
    : std::true_type {};

}  // namespace

// ---- 三精度档 ----
static_assert(CellLength::cell(1).fixed() == 64);
static_assert(CellLength::half(1).fixed() == 32);
static_assert(CellLength::quarter(1).fixed() == 16);
static_assert(CellLength::quarter(9).fixed() == 144);

static_assert(CellLength::cell(2).is_cell_exact());
static_assert(CellLength::cell(2).is_half_exact());
static_assert(CellLength::cell(2).is_quarter_exact());
static_assert(CellLength::half(3).is_half_exact());
static_assert(!CellLength::half(3).is_cell_exact());
static_assert(CellLength::quarter(3).is_quarter_exact());
static_assert(!CellLength::quarter(3).is_half_exact());
// 1/8 格：比最细档还细，三档判据全为 false（不会被"抬"成 1/4 骗过调用方）。
static_assert(!CellLength::from_fixed(8).is_quarter_exact());

static_assert(CellLength::cell(2).precision() == LengthPrecision::Cell);
static_assert(CellLength::half(3).precision() == LengthPrecision::Half);
static_assert(CellLength::quarter(3).precision() == LengthPrecision::Quarter);

// ---- 取整只有显式一处：floor_units 向负无穷 ----
static_assert(CellLength::cell(3).floor_units() == 3);
static_assert(CellLength::half(5).floor_units() == 2);
static_assert(CellLength::from_fixed(-1).floor_units() == -1);   // 不是 0
static_assert(CellLength::from_fixed(-64).floor_units() == -1);
static_assert(CellLength::from_fixed(-65).floor_units() == -2);
static_assert(CellLength::from_fixed(-1).negative());
static_assert(CellLength{}.empty());

// ---- 同族算术 ----
static_assert(CellLength::cell(2) + CellLength::half(1) == CellLength::from_fixed(160));
static_assert(CellLength::cell(2) - CellLength::half(1) == CellLength::from_fixed(96));
static_assert(-CellLength::cell(1) == CellLength::from_fixed(-64));
static_assert(CellLength::cell(2) > CellLength::half(3));

// ---- 跨族算术必须"代码不存在"（S1.3 的编译期强制点）----
static_assert(has_add<CellLength, CellLength>::value);   // 同族必须可用
static_assert(!has_add<CellLength, PxLength>::value);    // 跨族必须不存在
static_assert(!has_sub<CellLength, EmLength>::value);
static_assert(!has_eq<CellLength, PxLength>::value);
static_assert(!std::is_convertible_v<PxLength, CellLength>);
static_assert(!std::is_constructible_v<CellLength, PxLength>);

// ---- 显式换档 len_cast（S1.4）----
static_assert(len_cast<LengthPrecision::Cell>(CellLength::cell(3)).exact);
static_assert(len_cast<LengthPrecision::Cell>(CellLength::cell(3)).value == CellLength::cell(3));
static_assert(!len_cast<LengthPrecision::Cell>(CellLength::half(1)).exact);
static_assert(len_cast<LengthPrecision::Cell>(CellLength::half(1)).value == CellLength{});
static_assert(len_cast<LengthPrecision::Half>(CellLength::quarter(5)).value ==
              CellLength::from_fixed(64));
static_assert(is_exact<LengthPrecision::Half>(CellLength::quarter(4)));
static_assert(!is_exact<LengthPrecision::Half>(CellLength::quarter(1)));

}  // namespace

TEST_CASE("core/unit: 三差异档判定与 precision 报告一致") {
    const std::array<CellLength, 6> samples{
        CellLength{},
        CellLength::quarter(1),
        CellLength::half(1),
        CellLength::cell(1),
        CellLength::quarter(3),
        CellLength::half(7),
    };
    for (const CellLength& v : samples) {
        const LengthPrecision p = v.precision();
        switch (p) {
            case LengthPrecision::Cell:
                CHECK(v.is_cell_exact());
                break;
            case LengthPrecision::Half:
                CHECK(v.is_half_exact());
                CHECK_FALSE(v.is_cell_exact());
                break;
            case LengthPrecision::Quarter:
                CHECK(v.is_quarter_exact());
                CHECK_FALSE(v.is_half_exact());
                break;
        }
    }
}

TEST_CASE("core/unit: 整数累加不漂移（double 会漂的经典反例）") {
    // 4 个 1/4 格累加：double 下 0.25 是精确的，但 1/3、1/5 格不是；
    // 定点下任何"格内比例"都不会在累加中长尾巴。
    CellLength quarters;
    for (int i = 0; i < 4; ++i) {
        quarters += CellLength::quarter(1);
    }
    CHECK(quarters == CellLength::cell(1));
    CHECK(quarters.is_cell_exact());

    // 1/64 是最小粒度：累加 64 次正好 1 格，误差恒为 0。
    CellLength fine;
    for (int i = 0; i < 64; ++i) {
        fine += CellLength::from_fixed(1);
    }
    CHECK(fine == CellLength::cell(1));
}

TEST_CASE("core/unit: 字面量后缀是唯一写法") {
    static_assert(1_cell == CellLength::cell(1));
    static_assert(2_cell == CellLength::cell(2));
    static_assert(8_px == PxLength::units(8));
    static_assert(1_em == EmLength::units(1));
    // 浮点字面量：能落到 1/64 上的都接受，且是编译期精确值。
    static_assert(1.5_cell == CellLength::from_fixed(96));
    static_assert(0.25_cell == CellLength::quarter(1));
    static_assert(2.5_px == PxLength::from_fixed(160));

    // 注意必须加括号：`1_cell.floor_units()` 会被解析成字面量后缀 `_cell.floor_units`。
    CHECK((1_cell).floor_units() == 1);
    CHECK((12_px).fixed() == 12 * 64);
}

TEST_CASE("core/unit: fits 守的是聚合算术不溢出") {
    CHECK(fits<LengthPrecision::Cell>(CellLength::cell(1000)));
    CHECK(fits<LengthPrecision::Quarter>(CellLength::quarter(1000)));
    // 半量程内的值可以安全相加；跨过半量程就不是"安全可聚合"了。
    CHECK(fits<LengthPrecision::Cell>(CellLength::from_fixed(INT32_MAX / 2 - 64)));
    CHECK_FALSE(fits<LengthPrecision::Cell>(CellLength::from_fixed(INT32_MAX)));
    CHECK_FALSE(fits<LengthPrecision::Cell>(CellLength::from_fixed(INT32_MIN)));

    const std::array<CellLength, 3> group{CellLength::cell(1), CellLength::half(1),
                                          CellLength::quarter(1)};
    CHECK(fits_all<LengthPrecision::Quarter>(std::span<const CellLength>(group)));
    CHECK(fits_all<LengthPrecision::Cell>(std::span<const CellLength>(group)));

    // 混进一个极大值后整组就不再可聚合。
    const std::array<CellLength, 2> mixed{CellLength::cell(1),
                                          CellLength::from_fixed(INT32_MAX)};
    CHECK_FALSE(fits_all<LengthPrecision::Cell>(std::span<const CellLength>(mixed)));
}

TEST_CASE("core/unit: 负数换档向下取整而不是向零截断") {
    const auto cast = len_cast<LengthPrecision::Cell>(CellLength::from_fixed(-32));
    CHECK_FALSE(cast.exact);
    // 向零截断会得到 0（-32/64 = 0），向下取整必须得到 -1 格（-64）。
    CHECK(cast.value == CellLength::from_fixed(-64));
    CHECK(cast.value.floor_units() == -1);
}
