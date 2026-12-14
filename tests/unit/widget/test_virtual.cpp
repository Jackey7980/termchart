// test_virtual.cpp —— 虚拟化（S8，规格 1.12.1–1.12.10）
#include <doctest.h>

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/widget/virtual/height_index.hpp"
#include "termchart/widget/virtual/virtual_list.hpp"

using namespace termchart;
using namespace termchart::widget::virtual_list;
using termchart::widget::Authority;

TEST_CASE("widget/virtual: 50 万行分块索引，查询与修正都是 O(块)") {
    HeightIndex index;
    index.reset(500000, 64);  // 500000 × 64 = 32,000,000 定点格
    CHECK(index.count() == 500000);
    CHECK(index.total_height() == 500000LL * 64);
    CHECK(index.offset_of(0) == 0);
    CHECK(index.offset_of(1) == 64);
    CHECK(index.row_at(64) == 1);
    CHECK(index.row_at(64 * 2000 + 3) == 2000);

    const std::int64_t before = index.total_height();
    index.set_height(3, 128);
    CHECK_FALSE(index.measured(2));
    CHECK(index.measured(3));
    CHECK(index.total_height() == before + 64);
    CHECK(index.offset_of(4) == 4 * 64 + 64);  // 后续块跟着修正
}

TEST_CASE("widget/virtual: 估算/修正/锚定——高度变了视口不跳") {
    HeightIndex index;
    index.reset(1000, 64);
    const std::size_t anchor = 100;
    const std::int64_t old_offset = index.offset_of(anchor);
    const std::int64_t scroll = 100 * 64 + 20;
    index.set_height(90, 96);  // 锚点之前一行变高

    const std::int64_t anchored = index.reanchor(anchor, old_offset, scroll);
    CHECK(anchored == scroll + (index.offset_of(anchor) - old_offset));
    CHECK(anchored > scroll);
}

TEST_CASE("widget/virtual: 可见窗口 + 三个防呆") {
    HeightIndex index;
    index.reset(100, 64);
    for (std::size_t i = 0; i < 20; ++i) index.set_height(i, 64);  // 其余未测

    const VirtualView view = visible_range(index, 0, 128, ListDirection::Forward);
    CHECK(view.begin == 0);
    CHECK(view.end == 2);
    CHECK(view.approximate);  // 防呆二：窗口含未测行 → 只能声明近似
    CHECK_FALSE(view.clamped);

    // 防呆一：越界滚动被夹住并标记，不返回虚构行。
    const VirtualView bad = visible_range(index, 100000, 128, ListDirection::Forward);
    CHECK(bad.clamped);
    CHECK(bad.begin < index.count());
}

TEST_CASE("widget/virtual: 反向列表 begin/end 仍有序") {
    HeightIndex index;
    index.reset(20, 64);
    const VirtualView reverse = visible_range(index, 0, 128, ListDirection::Reverse);
    CHECK(reverse.begin < reverse.end);
    CHECK(map_index(0, 20, ListDirection::Reverse) == 19);
    CHECK(map_index(19, 20, ListDirection::Reverse) == 0);
}

TEST_CASE("widget/virtual: 冻结列三段坐标与 clamp") {
    const ColumnSegments s = freeze_columns(80, 10, 8, 200, 30);
    CHECK(s.left_w == 10);
    CHECK(s.right_w == 8);
    CHECK(s.right_x == 72);
    CHECK(s.scroll_x == 30);
    CHECK(s.scroll_w == 62);
    // 请求超出可滚范围时夹到边界，不写越界坐标。
    const ColumnSegments clamped = freeze_columns(80, 10, 8, 200, 1000);
    CHECK(clamped.scroll_x <= 200 - 10 - 8 - clamped.scroll_w);
}

TEST_CASE("widget/virtual: 复用池清交互、留选中") {
    ReusePool pool;
    pool.configure(2);
    const auto slot = pool.acquire();
    REQUIRE(slot.has_value());
    ReuseState& state = pool.state(*slot);
    state.interaction = 7;
    state.selected = true;
    state.content_version = 9;

    pool.release(*slot);
    CHECK(state.interaction == 0);
    CHECK(state.selected);            // 勾选跟着数据走，不能因滚动丢
    CHECK(state.content_version == 9);
    pool.release(*slot);              // 重复 release 不崩
}

TEST_CASE("widget/virtual: 数据窗能力位与请求版本") {
    DataWindow window;
    CHECK_FALSE(window.request(0).has_value());  // 无能力位不许假装能提供数据
    window.configure(static_cast<std::uint8_t>(DataWindowCapability::RandomAccess), 1000, 50);
    const auto first = window.request(100);
    REQUIRE(first.has_value());
    CHECK(first->begin == 100);
    CHECK(first->end == 150);
    window.mark_served(*first);
    CHECK_FALSE(window.request(100).has_value());  // 已服务过同一窗口
    window.mark_served(*first);
    window.invalidate();
    const auto second = window.request(100);
    REQUIRE(second.has_value());
    CHECK(second->version == first->version + 1);
}

TEST_CASE("widget/virtual: 树的扁平化与折叠") {
    const std::array<TreeRow, 5> rows{
        TreeRow{NodeHandle{1, 1}, 0, true}, TreeRow{NodeHandle{2, 1}, 1, false},
        TreeRow{NodeHandle{3, 1}, 0, true}, TreeRow{NodeHandle{4, 1}, 1, false},
        TreeRow{NodeHandle{5, 1}, 0, false},
    };
    CHECK(flatten_visible(std::span<const TreeRow>(rows), {}).size() == 3);  // 两棵折叠
    const std::array<NodeHandle, 1> expanded{NodeHandle{1, 1}};
    CHECK(flatten_visible(std::span<const TreeRow>(rows), expanded).size() == 4);
}

TEST_CASE("widget/virtual: offset 走 StateSlot，velocity 是端态") {
    ScrollState scroll;
    scroll.offset.set_authority(Authority::External);
    scroll.offset.mount();
    scroll.offset.propose(120);
    CHECK(scroll.offset.get() == 120);
    CHECK(scroll.offset.committed() == 0);  // 未确认提议
    scroll.velocity = -3;                   // 端自己测，不进槽
    CHECK(scroll.offset.pending_commit());
}
