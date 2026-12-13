// test_sub_rect.cpp —— 1/64 格定点矩形（S0.1）
//
// 守三件事：
//   1. 换算零误差：5×(1/5) 这种"三等分累加"在 double 里会漂，在定点里必须精确；
//   2. 两个投影的语义不同且都正确：`cells()` 是覆盖包围盒（向下/向上取整），
//      `to_rect()` 保留 1/64 分辨率；
//   3. 命中不 snap：亚格边界上的点归属明确，不存在"半格两边都命中"。
#include <doctest.h>

#include <cmath>
#include <cstdint>

#include "termchart/core/rect.hpp"
#include "termchart/core/sub_rect.hpp"

using termchart::kSubPerCell;
using termchart::kSubPerHalf;
using termchart::kSubPerQuarter;
using termchart::Rect;
using termchart::SnapMode;
using termchart::SubRect;

TEST_CASE("core/sub_rect: 整格换算与两条投影") {
    const SubRect r = SubRect::from_rect(Rect{2, 3, 4, 5});
    CHECK(r.x == 2 * kSubPerCell);
    CHECK(r.y == 3 * kSubPerCell);
    CHECK(r.w == 4 * kSubPerCell);
    CHECK(r.h == 5 * kSubPerCell);

    // 整格输入下两条投影都必须回到原值（这是"不引入误差"的基线）。
    CHECK(r.cells() == Rect{2, 3, 4, 5});
    CHECK(r.to_rect() == Rect{2, 3, 4, 5});

    CHECK(r.right() == 6 * kSubPerCell);
    CHECK(r.bottom() == 8 * kSubPerCell);
    CHECK_FALSE(r.empty());
}

TEST_CASE("core/sub_rect: 亚格投影保留 1/64，整格投影向上覆盖") {
    // 1.5 格宽：亚格 = 96；to_rect 精确 1.5，cells 必须向上取到 2 格（覆盖）。
    const SubRect r = SubRect::from_cells(0.0, 0.0, 1.5, 1.0);
    CHECK(r.w == 96);
    CHECK(r.to_rect().w == 1.5);
    CHECK(r.cells().w == 2.0);
    CHECK(r.cells().h == 1.0);

    // 起点带分数时向下取整（保证覆盖 x 之前那半格）。
    const SubRect q = SubRect::from_cells(0.25, 0.0, 1.0, 1.0);
    CHECK(q.cells().x == 0.0);
    CHECK(q.cells().w == 2.0);  // [0.25, 1.25) 覆盖整格 0 与 1
}

TEST_CASE("core/sub_rect: 零宽/零高是逐轴独立，不清零另一轴") {
    // 布局中间态："宽待定、高已定"必须保住高度，否则父布局读回 0 高度会塌列。
    const SubRect r = SubRect::from_rect(Rect{0, 0, 0, 3});
    const Rect cells = r.cells();
    CHECK(cells.w == 0.0);
    CHECK(cells.h == 3.0);

    // 全空仍然是全空。
    const Rect empty_cells = SubRect{}.cells();
    CHECK(empty_cells.w == 0.0);
    CHECK(empty_cells.h == 0.0);
}

TEST_CASE("core/sub_rect: 定点累加零误差（double 会漂的那个例子）") {
    // 1/5 格在 double 里加 5 次得不到 1.0；定点里 13 亚格 ×5 = 65 ≠ 64，
    // 但"三等分"用 1/64 的整数近似累加必须精确回到整数边界。
    SubRect acc{};
    for (int i = 0; i < 4; ++i) {
        acc.w += kSubPerQuarter;  // 4 × 1/4 格
    }
    CHECK(acc.w == kSubPerCell);
    CHECK(acc.to_rect().w == 1.0);

    SubRect half{};
    half.w = kSubPerHalf + kSubPerHalf;
    CHECK(half.w == kSubPerCell);
}

TEST_CASE("core/sub_rect: 命中半开区间且不 snap") {
    const SubRect r = SubRect::from_cells(1.0, 1.0, 2.0, 2.0);  // [1,3) × [1,3)

    CHECK(r.contains(1.0, 1.0));
    CHECK(r.contains(2.999, 2.999));
    CHECK_FALSE(r.contains(3.0, 2.0));  // 右边界不含
    CHECK_FALSE(r.contains(2.0, 3.0));  // 下边界不含
    CHECK_FALSE(r.contains(0.999, 2.0));

    // 亚格边界：1/64 格前一点仍在框内，框外的最近亚格已不在。
    CHECK(r.contains(1.0 + 1.0 / 64.0, 2.0));
    CHECK_FALSE(r.contains(1.0 - 2.0 / 64.0, 2.0));

    // contains_sub 是同一判定的亚格入口，不与 double 入口分叉。
    CHECK(r.contains_sub(kSubPerCell, kSubPerCell));
    CHECK_FALSE(r.contains_sub(3 * kSubPerCell, 2 * kSubPerCell));
}

TEST_CASE("core/sub_rect: 交/并/位移") {
    const SubRect a = SubRect::from_rect(Rect{0, 0, 4, 4});
    const SubRect b = SubRect::from_rect(Rect{2, 2, 4, 4});

    CHECK(a.intersects(b));
    CHECK(a.intersection(b) == SubRect::from_rect(Rect{2, 2, 2, 2}));
    CHECK(a.union_with(b) == SubRect::from_rect(Rect{0, 0, 6, 6}));

    const SubRect far = SubRect::from_rect(Rect{10, 10, 1, 1});
    CHECK_FALSE(a.intersects(far));
    CHECK(a.intersection(far).empty());
    CHECK(a.union_with(far) == SubRect::from_rect(Rect{0, 0, 11, 11}));

    // 空矩形参与并集时"不贡献"（与 core::Rect 的既定语义一致）。
    CHECK(a.union_with(SubRect{}) == a);
    CHECK(SubRect{}.union_with(a) == a);

    CHECK(a.translated(kSubPerCell, 0) == SubRect::from_rect(Rect{1, 0, 4, 4}));
}

TEST_CASE("core/sub_rect: 绘制端分档吸附") {
    const SubRect r = SubRect::from_cells(0.3, 0.3, 1.7, 1.7);

    CHECK(r.snapped(SnapMode::None) == r);
    // 1/4 格吸附：0.3 → 0.25、1.7 → 1.75
    const SubRect quarter = r.snapped(SnapMode::Quarter);
    CHECK(quarter.x == 16);          // 0.25 × 64
    CHECK(quarter.w == 112);         // 1.75 × 64
    // 1/2 格吸附：0.3 → 0.5、1.7 → 1.5
    const SubRect half_ = r.snapped(SnapMode::Half);
    CHECK(half_.x == kSubPerHalf);
    CHECK(half_.w == kSubPerHalf * 3);
    // 整格吸附：0.3 → 0、1.7 → 2
    const SubRect cell = r.snapped(SnapMode::Cell);
    CHECK(cell.x == 0);
    CHECK(cell.w == 2 * kSubPerCell);

    // 负坐标吸附不得因整数除法向零截断而漂到另一侧。
    const SubRect neg = SubRect::from_cells(-0.3, 0.0, 1.0, 1.0).snapped(SnapMode::Cell);
    CHECK(neg.x == 0);
}
