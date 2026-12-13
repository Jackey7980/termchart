// test_layout_core.cpp —— 布局内核（S4，规格 1.17.1–1.17.10 / 1.18.2）
//
// 守的是"为什么能单遍收敛"：intrinsic 与约束无关 → 可缓存；measure 不读子件 →
// O(1)；余数全程 1/64 定点、只在 arrange 末尾 snap 一次 → 嵌套不丢格。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "termchart/layout/chart/axis.hpp"
#include "termchart/layout/chart/box.hpp"
#include "termchart/layout/core/box_model.hpp"
#include "termchart/layout/core/constraints.hpp"
#include "termchart/layout/core/core_axis.hpp"
#include "termchart/layout/core/intrinsic.hpp"
#include "termchart/layout/core/overflow.hpp"
#include "termchart/layout/core/solver.hpp"

using namespace termchart;
using namespace termchart::layout::core;

namespace {

Extent fx(std::int32_t v) noexcept { return Extent::from_fixed(v); }

}  // namespace

TEST_CASE("layout/core: 约束归一化——min>max 抬到 min 并记 note，不报错") {
    Constraints c{fx(100), fx(10), fx(0), fx(64)};
    const std::uint32_t notes = c.normalize();
    CHECK((notes & kNoteMinGreaterThanMax) != 0);
    CHECK(c.max_w == fx(100));
    CHECK(c.clamp_w(fx(200)) == fx(100));
    CHECK(c.clamp_w(fx(5)) == fx(100));  // min_w
}

TEST_CASE("layout/core: 盒模型是唯一扣 padding/border/margin 的地方") {
    BoxModel m;
    m.padding = Edges{fx(4), fx(8), fx(4), fx(8)};
    m.border = Edges{fx(1), fx(1), fx(1), fx(1)};
    m.margin = Edges{fx(2), fx(2), fx(2), fx(2)};

    CHECK(m.outer_w(fx(100)) == fx(100 + 16 + 2 + 4));
    CHECK(m.content_w(m.outer_w(fx(100))) == fx(100));
    const SubRect content = content_box(SubRect{10, 20, 200, 100}, m);
    CHECK(content.x == 10 + 8 + 1 + 2);
    CHECK(content.y == 20 + 4 + 1 + 2);
    CHECK(content.w == 200 - 16 - 2 - 4);
    CHECK(content.h == 100 - 8 - 2 - 4);
}

TEST_CASE("layout/core: RTL 在 core_axis 收口，组件不再各自判方向") {
    const SubRect box{0, 0, 100, 10};
    CHECK(inline_start(box, WritingMode::Ltr) == 0);
    CHECK(inline_start(box, WritingMode::Rtl) == 100);
    CHECK(inline_end(box, WritingMode::Ltr) == 100);
    CHECK(inline_end(box, WritingMode::Rtl) == 0);
    CHECK(inline_offset(2, 16, WritingMode::Ltr) == 32);
    CHECK(inline_offset(2, 16, WritingMode::Rtl) == -32);
    CHECK(axis_extent(box, Axis::Inline) == fx(100));
    CHECK(axis_extent(box, Axis::Block) == fx(10));
}

TEST_CASE("layout/core: intrinsic 与约束无关，子结构变化推进 content_version") {
    const Intrinsic a{fx(4), fx(8), fx(2), fx(6), 3};
    const Intrinsic b{fx(6), fx(12), fx(4), fx(6), 5};
    const std::array<Intrinsic, 2> kids{a, b};
    const Intrinsic sum = sum_intrinsics(kids.data(), kids.size());
    CHECK(sum.min_content_w == fx(10));
    CHECK(sum.max_content_w == fx(20));
    CHECK(sum.min_content_h == fx(4));
    CHECK(sum.max_content_h == fx(6));
    CHECK(sum.content_version == 8);
}

TEST_CASE("layout/core: 文本换行只有 宽→高 正向边（估算允许偏 1 行）") {
    CHECK(estimate_lines(fx(0), fx(10)) == 0);
    CHECK(estimate_lines(fx(10), fx(10)) == 1);
    CHECK(estimate_lines(fx(11), fx(10)) == 2);
    CHECK(estimate_lines(fx(21), fx(10)) == 3);
    CHECK(estimate_lines(fx(10), fx(0)) == 0);  // 除零保护
}

TEST_CASE("layout/core: 余数分配精确——3 个 1/3 不丢格、嵌套不取整") {
    const std::array<std::uint32_t, 3> eq{1, 1, 1};
    std::array<std::int32_t, 3> out{};
    distribute_fixed(3, std::span<const std::uint32_t>(eq), std::span<std::int32_t>(out));
    CHECK(out[0] + out[1] + out[2] == 3);  // 不是 0+0+0 也不是 1+1+1
    CHECK(out[0] == 1);

    // 1 格分 3 份：一份拿 1/64，其余 0；余数没有凭空消失。
    std::array<std::int32_t, 3> tiny{};
    distribute_fixed(1, std::span<const std::uint32_t>(eq), std::span<std::int32_t>(tiny));
    CHECK(tiny[0] + tiny[1] + tiny[2] == 1);

    // 权重 2:1 分 7 格。
    const std::array<std::uint32_t, 2> weighted{2, 1};
    std::array<std::int32_t, 2> wout{};
    distribute_fixed(7, std::span<const std::uint32_t>(weighted), std::span<std::int32_t>(wout));
    CHECK(wout[0] + wout[1] == 7);
    CHECK(wout[0] == 5);

    // 全零权重退化为等分，仍守恒。
    const std::array<std::uint32_t, 3> zero{0, 0, 0};
    std::array<std::int32_t, 3> zout{};
    distribute_fixed(2, std::span<const std::uint32_t>(zero), std::span<std::int32_t>(zout));
    CHECK(zout[0] + zout[1] + zout[2] == 2);
}

TEST_CASE("layout/core: 百分比基准是父 content box，断裂退化 auto + note") {
    std::uint32_t notes = 0;
    CHECK(resolve_percent(fx(32), fx(100), true, notes) == fx(50));  // 50% of content box
    CHECK(notes == 0);
    const Extent fallback = resolve_percent(fx(32), fx(0), false, notes);
    CHECK(fallback == Extent{});
    CHECK((notes & kNotePercentBasisBroken) != 0);
}

TEST_CASE("layout/core: 溢出三档 + contain 剪枝") {
    CHECK(clips(OverflowMode::Clip));
    CHECK(clips(OverflowMode::Scroll));
    CHECK_FALSE(clips(OverflowMode::Visible));
    CHECK(contain_prune(static_cast<std::uint8_t>(ContainBit::Size)) == ContainPrune::SkipMeasure);
    CHECK(contain_prune(static_cast<std::uint8_t>(ContainBit::Layout)) == ContainPrune::SkipArrange);
    CHECK(contain_prune(static_cast<std::uint8_t>(ContainBit::Size) |
                        static_cast<std::uint8_t>(ContainBit::Layout)) == ContainPrune::SkipBoth);
    CHECK(contain_prune(static_cast<std::uint8_t>(ContainBit::Paint)) == ContainPrune::None);

    const SubRect clipped = clip_to(SubRect{8, 0, 5, 5}, SubRect{0, 0, 10, 10});
    CHECK(clipped.x == 8);
    CHECK(clipped.w == 2);  // 裁到父右边
}

TEST_CASE("layout/core: measure 只查缓存 + 纯算术；content_version 才使 intrinsic 失效") {
    LayoutNode node;
    node.intrinsic.max_content_w = fx(100);
    node.intrinsic.max_content_h = fx(20);
    node.intrinsic.content_version = 1;

    LayoutCache cache;
    CHECK(cache.find_intrinsic(7, 1) == nullptr);
    cache.remember_intrinsic(7, node.intrinsic);
    REQUIRE(cache.find_intrinsic(7, 1) != nullptr);
    CHECK(cache.find_intrinsic(7, 2) == nullptr);  // 版本变了必须重算
    CHECK(cache.find_intrinsic(8, 1) == nullptr);

    Constraints c;
    std::uint32_t notes = 0;
    const Size a = cache.measure(7, node, c, 1, notes);
    CHECK(a.w == fx(100));
    CHECK(cache.measure_entries() == 1);

    // 颜色/主题/hover 不进键：同一个 intrinsic 与约束仍命中同一条。
    node.overflow = OverflowMode::Visible;
    const Size b = cache.measure(7, node, c, 2, notes);
    CHECK(b == a);
    CHECK(cache.measure_entries() == 1);

    // content_version 变化 → 新的 measure 键。
    node.intrinsic.content_version = 2;
    (void)cache.measure(7, node, c, 3, notes);
    CHECK(cache.measure_entries() == 2);
}

TEST_CASE("layout/core: 四趟求解与失败模式") {
    LayoutNode node;
    node.intrinsic.max_content_w = fx(100);
    node.intrinsic.max_content_h = fx(30);
    node.box.padding = Edges{fx(1), fx(1), fx(1), fx(1)};

    std::array<Intrinsic, 3> kids{};
    kids[0].max_content_w = fx(20);
    kids[1].max_content_w = fx(30);
    kids[2].max_content_w = fx(50);
    kids[0].max_content_h = fx(10);

    Constraints constraints;
    LayoutCache cache;
    const LayoutFrameResult out = layout_frame(node, std::span<const Intrinsic>(kids),
                                               constraints, cache, 1, 1, 0);
    CHECK(out.error == ErrorCode::Ok);
    CHECK(out.size.w == fx(100 + 2));  // max_content + padding
    REQUIRE(out.children.size() == 3);
    const std::int32_t sum = out.children[0].box.w + out.children[1].box.w +
                             out.children[2].box.w;
    CHECK(sum == 100);                 // content box，余数守恒
    // cells() 是覆盖包围盒：左边界向下、右边界向上，整格宽可能比定点宽多 1。
    const double exact = static_cast<double>(out.children[0].box.w) / 64.0;
    CHECK(out.children[0].cells.w >= exact);
    CHECK(out.children[0].cells.w < exact + 1.0);

    // 子件 intrinsic 超过父 max：按 max 排并记 note，不撑破父。
    Constraints tight;
    tight.max_w = fx(40);
    std::uint32_t notes = 0;
    (void)measure_layout(node, tight, notes);
    CHECK((notes & kNoteIntrinsicExceedsMax) != 0);

    // bidirectional 本版不支持：显式 NotImplemented，不静默降级。
    node.bidirectional = true;
    const LayoutFrameResult bad = layout_frame(node, std::span<const Intrinsic>(kids),
                                               constraints, cache, 2, 1, 0);
    CHECK(bad.error == ErrorCode::NotImplemented);
}

TEST_CASE("layout/core: 图表策略别名头零破坏（14 头可编译）") {
    // 编译成功本身即断言：既有 chart 侧调用方 include 路径与 API 一字不改。
    CHECK(termchart::core::kFixedPerUnit == 64);
}
