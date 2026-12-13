// test_metrics.cpp —— 度量表与跨族换算（S1.5）
//
// 守的核心契约：**度量缺失时不许编数字**。`cell_px_x == 0` 的环境（纯 TUI、
// 无 GUI 度量的嵌入宿主）拿到的必须是 CapabilityMissing，而不是"假设 8×16"。
#include <doctest.h>

#include <cstdint>

#include "termchart/core/error.hpp"
#include "termchart/core/unit.hpp"
#include "termchart/layout/metrics.hpp"

using namespace termchart;
using namespace termchart::core;
using namespace termchart::core::literals;

namespace {

layout::Metrics make_metrics(float cell_px_x, float cell_px_y, float font_px) {
    layout::Metrics m;
    m.cell_px_x = cell_px_x;
    m.cell_px_y = cell_px_y;
    m.font_px = font_px;
    return m;
}

}  // namespace

TEST_CASE("layout/metrics: 度量缺失报 CapabilityMissing 而不是猜 8×16") {
    const layout::Metrics empty;
    CHECK_FALSE(empty.has_cell_px_x());
    CHECK_FALSE(empty.has_font_px());

    const auto px_cells = layout::to_cells(48_px, empty);
    REQUIRE_FALSE(px_cells.has_value());
    CHECK(px_cells.error() == ErrorCode::CapabilityMissing);

    // 有格宽但没有字号：em 仍然无法换算（em 的进制是字号）。
    const layout::Metrics no_font = make_metrics(8.f, 16.f, 0.f);
    const auto em_cells = layout::to_cells(1_em, no_font);
    REQUIRE_FALSE(em_cells.has_value());
    CHECK(em_cells.error() == ErrorCode::CapabilityMissing);
    // px → 格不依赖字号，仍然可用。
    CHECK(layout::to_cells(48_px, no_font).has_value());

    // 反向（格 → px）同样要求格宽存在。
    CHECK(layout::to_px(CellLength::cell(3), empty).error() == ErrorCode::CapabilityMissing);
}

TEST_CASE("layout/metrics: px → 格按整格判定 exact") {
    const layout::Metrics m = make_metrics(8.f, 16.f, 16.f);

    const auto whole = layout::to_cells(48_px, m);
    REQUIRE(whole.has_value());
    CHECK(whole->cells == CellLength::cell(6));
    CHECK(whole->exact);

    // 3px = 0.375 格：能精确表达（1/64 定点），但**不**是整格。
    const auto fractional = layout::to_cells(3_px, m);
    REQUIRE(fractional.has_value());
    CHECK(fractional->cells.fixed() == 24);
    CHECK_FALSE(fractional->exact);

    // 半格不是整格：exact 只看整格，避免"半格也算对齐"的假精度。
    const layout::Metrics m16 = make_metrics(16.f, 16.f, 16.f);
    const auto half = layout::to_cells(8_px, m16);
    REQUIRE(half.has_value());
    CHECK(half->cells == CellLength::half(1));
    CHECK_FALSE(half->exact);

    // 负偏移（滚动/负 margin）也要正确：-8px = -1 格。
    const auto negative = layout::to_cells(PxLength::units(-8), m);
    REQUIRE(negative.has_value());
    CHECK(negative->cells == CellLength::cell(-1));
    CHECK(negative->exact);
}

TEST_CASE("layout/metrics: em / pt / mm 走运行期进制") {
    const layout::Metrics m = make_metrics(8.f, 16.f, 16.f);  // 16px 字号 = 2 格宽

    const auto em = layout::to_cells(1_em, m);
    REQUIRE(em.has_value());
    CHECK(em->cells == CellLength::cell(2));
    CHECK(em->exact);

    const auto em_half = layout::to_cells(EmLength::from_fixed(96), m);  // 1.5em
    REQUIRE(em_half.has_value());
    CHECK(em_half->cells == CellLength::cell(3));

    // 72pt @ 96dpi = 96px = 12 格。
    const auto pt_px = layout::to_px(PtLength::units(72), m);
    REQUIRE(pt_px.has_value());
    CHECK(pt_px->fixed() == 96 * 64);
    const auto pt = layout::to_cells(PtLength::units(72), m);
    REQUIRE(pt.has_value());
    CHECK(pt->cells == CellLength::cell(12));

    // 25.4mm @ 96dpi = 96px。25.4 不是 1/64 的整数倍（1625.6 → 1625），
    // 换算结果只能落在 1px 内——这也是"定点"诚实的地方：不假装精确。
    const auto mm_px = layout::to_px(MmLength::from_fixed(1625), m);
    REQUIRE(mm_px.has_value());
    const std::int32_t mm_delta = mm_px->fixed() - 96 * 64;
    CHECK((mm_delta < 64 && mm_delta > -64));

    // DPI 是运行期数据：120dpi 下同样的 72pt 变成 120px。
    layout::Metrics hi = m;
    hi.dpi = 120.f;
    const auto hi_pt = layout::to_px(PtLength::units(72), hi);
    REQUIRE(hi_pt.has_value());
    CHECK(hi_pt->fixed() == 120 * 64);
}

TEST_CASE("layout/metrics: 格 → px 可往返") {
    const layout::Metrics m = make_metrics(9.f, 18.f, 15.f);
    const auto px = layout::to_px(CellLength::half(1), m);
    REQUIRE(px.has_value());
    CHECK(px->fixed() == 9 * 32);

    const auto back = layout::to_cells(*px, m);
    REQUIRE(back.has_value());
    CHECK(back->cells == CellLength::half(1));
}

TEST_CASE("layout/metrics: 换算溢出报 OutOfRange 而不是静默饱和") {
    layout::Metrics tiny = make_metrics(0.001f, 0.001f, 1.f);
    const auto huge = layout::to_cells(PxLength::from_fixed(INT32_MAX), tiny);
    REQUIRE_FALSE(huge.has_value());
    CHECK(huge.error() == ErrorCode::OutOfRange);
}
