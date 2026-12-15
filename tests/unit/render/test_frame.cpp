// test_frame.cpp —— 渲染与帧（S10，规格 1.8.1–1.8.12 / 1.25.1–1.25.10）
#include <doctest.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/app/frame_scheduler.hpp"
#include "termchart/render/present.hpp"

using namespace termchart;
using namespace termchart::render;
using namespace termchart::app;

namespace {
struct FakeSurface {};
struct FakeRoot {};

}  // namespace

namespace termchart::render {
template <>
struct present_impl<FakeSurface, FakeRoot> {
    static bool run(FakeSurface&, const FakeRoot&, PresentStrategy) noexcept { return true; }
};
}  // namespace termchart::render

TEST_CASE("widget/frame: present 单入口，只有 detail::present_impl 一个特化点") {
    FakeSurface surface;
    FakeRoot root;
    CHECK(present(surface, root, PresentStrategy::Diff));
    CHECK(present(surface, root, PresentStrategy::Damage));
}

TEST_CASE("widget/frame: 真实 diff/damage 策略基于唯一差分算法") {
    CellBuffer previous(10, 3);
    CellBuffer current(10, 3);
    CHECK(diff_present(previous, current).empty());  // 完全相同 → 零输出

    current.at(4, 1) = Cell(U'X');
    const auto regions = diff_present(previous, current);
    REQUIRE(regions.size() == 1);
    CHECK(regions[0].row == 1);
    CHECK(regions[0].begin == 4);

    DamageTracker tracker;
    const auto runs = damage_present(previous, current, tracker);
    CHECK_FALSE(runs.empty());
    CHECK(tracker.dirty(4, 1));

    CellBuffer resized(9, 3);
    const auto full = damage_present(previous, resized, tracker);
    CHECK_FALSE(full.empty());  // 尺寸变化 → 全量标脏
}

TEST_CASE("widget/frame: 三路脏标记贵连带便宜") {
    DirtyFlags flags;
    flags = invalidate(flags, false, false, true);
    CHECK(flags.paint);
    CHECK_FALSE(flags.measure);
    flags = invalidate(flags, false, true, false);
    CHECK(flags.measure);
    CHECK(flags.paint);
    flags = invalidate(flags, true, false, false);
    CHECK(flags.structure);
    CHECK(flags.measure);
    CHECK(flags.paint);
}

TEST_CASE("widget/frame: damage 取旧框 ∪ 新框（残影不会被漏擦）") {
    const Rect old_box{0, 0, 10, 10};
    const Rect new_box{5, 5, 10, 10};
    const Rect merged = union_rect(old_box, new_box);
    CHECK(merged.x == 0);
    CHECK(merged.y == 0);
    CHECK(merged.right() == 15);
    CHECK(merged.bottom() == 15);

    const auto damage = collect_damage({old_box}, {new_box});
    REQUIRE(damage.size() == 1);
    CHECK(damage[0].right() == 15);
}

TEST_CASE("widget/frame: 四种强制全量") {
    CHECK_FALSE(forces_full_frame(false, false, false, false));
    CHECK(forces_full_frame(true, false, false, false));
    CHECK(forces_full_frame(false, true, false, false));
    CHECK(forces_full_frame(false, false, true, false));
    CHECK(forces_full_frame(false, false, false, true));
}

TEST_CASE("widget/frame: --verify-damage 每 60 帧全量比对") {
    DamageVerifier verifier;
    const std::vector<Rect> full{Rect{0, 0, 10, 10}};
    const std::vector<Rect> partial{Rect{0, 0, 5, 5}};
    for (int i = 0; i < 59; ++i) CHECK(verifier.verify(partial, full));
    CHECK_FALSE(verifier.verify(partial, full));  // 第 60 帧抓到漏报
    CHECK(verifier.misses() == 1);
}

TEST_CASE("widget/frame: 光标不进 patch；RTL 行整行重绘；snap 分级") {
    const CursorUpdate cursor{true, 3, 4};
    CHECK_FALSE(cursor_in_patch(cursor));
    CHECK(damage_for_line(2, 0, 3, 1, false, 80).w == 3);
    CHECK(damage_for_line(2, 0, 3, 1, true, 80).w == 80);
    CHECK(snap_for_draw(96) == 2);   // 绘制 snap 到格
    CHECK(snap_for_hit(96) == 96);   // 命中保留 1/64
    CHECK(snap_for_draw(95) == 1);
}

TEST_CASE("widget/frame: 五类唤醒源与三态") {
    static_assert(static_cast<int>(WakeSource::Forced) == 4);
    static_assert(static_cast<int>(FrameState::Animating) == 2);
    CHECK(true);
}

TEST_CASE("widget/frame: 事件合并按类型分") {
    const auto merged = merge_events({EventKind::Text, EventKind::Move, EventKind::Move,
                                      EventKind::Scroll, EventKind::Scroll, EventKind::Click});
    CHECK(merged.texts.size() == 1);
    CHECK(merged.last_move.has_value());
    CHECK(merged.scroll_delta == 9.0);  // 按序列位置 i+1 累加：4+5
    CHECK(merged.clicks == 1);
}

TEST_CASE("widget/frame: 单槽覆盖，永远只有一个待呈现帧") {
    PendingFrame slot{1, false};
    slot = overwrite(slot, 2, false);
    slot = overwrite(slot, 3, true);
    CHECK(slot.generation == 3);
    CHECK(slot.full);
}

TEST_CASE("widget/frame: period = max(frame_budget, cost_cpu)，IO 不计入") {
    CHECK(frame_period(16.0, 3.0, 100.0) == 16.0);
    CHECK(frame_period(16.0, 25.0, 1.0) == 25.0);
}

TEST_CASE("widget/frame: 退化四档与 3 升 / 30 降滞回") {
    DegradationLadder ladder;
    CHECK(ladder.level() == QualityLevel::Full);
    ladder.sample(true);
    ladder.sample(true);
    CHECK(ladder.level() == QualityLevel::Full);  // 2 帧还不够
    ladder.sample(true);
    CHECK(ladder.level() == QualityLevel::Reduced);
    ladder.sample(false);
    ladder.sample(false);
    CHECK(ladder.level() == QualityLevel::Reduced);  // 2 帧恢复还不够
    for (int i = 0; i < 27; ++i) ladder.sample(false);
    CHECK(ladder.level() == QualityLevel::Reduced);  // 累计 29 帧还不够
    ladder.sample(false);
    CHECK(ladder.level() == QualityLevel::Full);  // 第 30 帧才升
}

TEST_CASE("widget/frame: FrameTrace 环形缓冲与三样导出") {
    FrameTrace trace;
    for (int i = 0; i < 70; ++i) {
        trace.push(FrameSpan{"stage", 0.0, 1.0});
    }
    CHECK(trace.count() == 64);  // 环形不越界
    CHECK(trace.to_text().find("stage") != std::string::npos);
    CHECK(trace.to_json().rfind("[", 0) == 0);
    CHECK(trace.summary().find("frames=64") != std::string::npos);
}

TEST_CASE("widget/frame: 帧特例与 resize 50ms 去抖") {
    CHECK(draw_immediately(FrameState::Idle, FrameState::Interactive, false));
    CHECK(draw_immediately(FrameState::Animating, FrameState::Animating, true));
    CHECK_FALSE(draw_immediately(FrameState::Animating, FrameState::Interactive, false));
    CHECK(must_yield_to_events(2, 1));
    CHECK_FALSE(must_yield_to_events(1, 1));

    ResizeDebouncer debounce;
    CHECK_FALSE(debounce.should_debounce(1000, 0));
    CHECK(debounce.should_debounce(1020, 1000));  // 20ms 抖动被并
    CHECK_FALSE(debounce.should_debounce(1060, 1000));
}
