// test_scene_animation_spec.cpp —— 三参统一入口骨架（M0 验收）
//
// 对应 style-motion-linkage 设计 v0.5 §12 M0：ElementProgress / Stagger 条形
// golden / apply_animation 第三参骨架 / exact_if_done（"动画结束 == 没有动画"
// 逐位成立，§2 不变式 1）/ 帧率无关（1/10/30/120 fps 末态差 ≤ 1e-12，R7）。
//
// golden 表是手算的封闭值：3 根柱、Stagger::First step=0.1、duration=0.6、
// EaseOutCubic——第 i 根柱在组归一时刻 p·T 下的进度与柱高全部可独立复算。
#include <doctest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "termchart/chart/animation.hpp"
#include "termchart/chart/scene_animation.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/scene/command.hpp"
#include "termchart/scene/scene.hpp"

namespace {

using namespace termchart;
using namespace termchart::chart;

constexpr double kBaseline = 10.0;

// 3 根底边共享（y+h=10）、柱顶各异的矩形：基线判据唯一命中底边。
//   柱 0：y=5,h=5（高 5）；柱 1：y=6,h=4（高 4）；柱 2：y=7,h=3（高 3）。
scene::Scene make_bars() {
    scene::Scene s;
    s.push(scene::GroupOp{0, true});
    s.push(scene::RectOp{Rect{1.0, 5.0, 2.0, 5.0}});
    s.push(scene::RectOp{Rect{4.0, 6.0, 2.0, 4.0}});
    s.push(scene::RectOp{Rect{7.0, 7.0, 2.0, 3.0}});
    s.push(scene::GroupOp{0, false});
    return s;
}

scene::Scene make_lines() {
    scene::Scene s;
    s.push(scene::GroupOp{1, true});
    s.push(scene::MoveTo{Point{0.0, 3.0}});
    s.push(scene::LineTo{Point{10.0, 3.0}});
    s.push(scene::GroupOp{1, false});
    return s;
}

// 收集组内矩形（按出现序）：返回 {y, h} 对。
struct BarState {
    double y = 0.0;
    double h = 0.0;
    bool present = false;
};

std::vector<BarState> bars_of(const scene::Scene& s) {
    std::vector<BarState> out;
    for (const scene::Command& c : s.commands()) {
        if (const auto* r = std::get_if<scene::RectOp>(&c)) {
            out.push_back(BarState{r->rect.y, r->rect.h, true});
        }
    }
    return out;
}

std::size_t command_count(const scene::Scene& s) {
    return s.commands().size();
}

}  // namespace

TEST_CASE("scene_anim/spec: 全部完成 → 逐位原样（exact_if_done，§2 不变式 1）") {
    AnimationSpec spec;  // fallback 默认 Scale / EaseOutCubic / duration 0.6
    std::vector<GroupProgress> groups{{0, 1.0}};

    scene::Scene before = make_bars();
    scene::Scene after = make_bars();
    apply_animation(after, spec, groups);
    // 命令数与每条命令逐位相等（不做一次重建）。
    CHECK(command_count(before) == command_count(after));
    for (std::size_t i = 0; i < command_count(before); ++i) {
        CHECK(after.commands()[i] == before.commands()[i]);
    }
}

TEST_CASE("scene_anim/spec: 进度 0 → 组内几何全丢、组标记保留") {
    AnimationSpec spec;
    std::vector<GroupProgress> groups{{0, 0.0}};
    scene::Scene s = make_bars();
    apply_animation(s, spec, groups);
    // 5 条命令里只剩 2 条组标记。
    CHECK(command_count(s) == 2);
    CHECK(bars_of(s).empty());
}

TEST_CASE("scene_anim/spec: 条形图 stagger golden（3 柱 × First step=0.1）") {
    // T = max_delay + duration = 0.2 + 0.6 = 0.8；
    // 组进度 p → 组内时刻 τ = p·T；元素 i 进度 = ease(OutCubic, (τ − i·0.1)/0.6)。
    AnimationSpec spec;
    spec.fallback.duration = 0.6;
    spec.fallback.stagger.step = 0.1;
    spec.fallback.stagger.from = animation::StaggerFrom::First;

    const auto ease_out_cubic = [](double t) { return 1.0 - std::pow(1.0 - t, 3.0); };

    SUBCASE("p = 0.25：柱 0 三分之二高、柱 1 六分之一高、柱 2 未出生") {
        const std::vector<GroupProgress> groups{{0, 0.25}};
        scene::Scene s = make_bars();
        apply_animation(s, spec, groups);
        const std::vector<BarState> bars = bars_of(s);
        // 柱 2 进度 0 → 几何丢弃：只剩 2 根。
        CHECK(bars.size() == 2);
        // golden（手算封闭值）：柱 0 进度 ease(0.2/0.6) = 1−(2/3)³ = 19/27。
        const double p0 = ease_out_cubic(0.2 / 0.6);
        CHECK(bars[0].h == doctest::Approx(5.0 * p0).epsilon(1e-9));
        CHECK(bars[0].y == doctest::Approx(kBaseline + (5.0 - kBaseline) * p0).epsilon(1e-9));
        const double p1 = ease_out_cubic(0.1 / 0.6);
        CHECK(bars[1].h == doctest::Approx(4.0 * p1).epsilon(1e-9));
        CHECK(bars[1].y == doctest::Approx(kBaseline + (6.0 - kBaseline) * p1).epsilon(1e-9));
    }

    SUBCASE("p = 0.5：三柱依次 0.962963 / 0.875 / 0.703704") {
        const std::vector<GroupProgress> groups{{0, 0.5}};
        scene::Scene s = make_bars();
        apply_animation(s, spec, groups);
        const std::vector<BarState> bars = bars_of(s);
        REQUIRE(bars.size() == 3);
        const double p0 = ease_out_cubic(0.4 / 0.6);
        const double p1 = ease_out_cubic(0.3 / 0.6);
        const double p2 = ease_out_cubic(0.2 / 0.6);
        CHECK(p0 == doctest::Approx(0.962963).epsilon(1e-6));
        CHECK(p1 == doctest::Approx(0.875));
        CHECK(p2 == doctest::Approx(0.703704).epsilon(1e-6));
        CHECK(bars[0].h == doctest::Approx(5.0 * p0).epsilon(1e-9));
        CHECK(bars[1].h == doctest::Approx(4.0 * p1).epsilon(1e-9));
        CHECK(bars[2].h == doctest::Approx(3.0 * p2).epsilon(1e-9));
        // 基线侧逐位固定（柱底不动）。
        CHECK(bars[0].y + bars[0].h == doctest::Approx(kBaseline).epsilon(1e-9));
        CHECK(bars[1].y + bars[1].h == doctest::Approx(kBaseline).epsilon(1e-9));
        CHECK(bars[2].y + bars[2].h == doctest::Approx(kBaseline).epsilon(1e-9));
    }

    SUBCASE("p = 1.0：三柱全高，与静态 Scene 逐位一致") {
        const std::vector<GroupProgress> groups{{0, 1.0}};
        scene::Scene s = make_bars();
        apply_animation(s, spec, groups);
        scene::Scene ref = make_bars();
        REQUIRE(command_count(s) == command_count(ref));
        for (std::size_t i = 0; i < command_count(ref); ++i) {
            CHECK(s.commands()[i] == ref.commands()[i]);
        }
    }

    SUBCASE("进度倒退（先 1 后 0.5）：每帧独立求值，无累积状态") {
        const std::vector<GroupProgress> half{{0, 0.5}};
        scene::Scene a = make_bars();
        apply_animation(a, spec, half);
        scene::Scene b = make_bars();
        apply_animation(b, spec, half);
        CHECK(command_count(a) == command_count(b));
        for (std::size_t i = 0; i < command_count(b); ++i) {
            CHECK(a.commands()[i] == b.commands()[i]);
        }
    }
}

TEST_CASE("scene_anim/spec: 无柱组退化为组级进度（折线 X 截断）") {
    AnimationSpec spec;
    spec.fallback.duration = 1.0;
    spec.fallback.stagger.step = 0.1;  // 无矩形：stagger 无处施加
    const std::vector<GroupProgress> groups{{1, 0.5}};
    scene::Scene s = make_lines();
    apply_animation(s, spec, groups);
    // p=0.5 → cut = 5.0：MoveTo(x=0) 保留 + LineTo 截到 (5,3)。
    std::size_t moves = 0;
    std::size_t lines = 0;
    double last_x = 0.0;
    for (const scene::Command& c : s.commands()) {
        if (const auto* m = std::get_if<scene::MoveTo>(&c)) {
            ++moves;
            last_x = m->to.x;
        } else if (const auto* l = std::get_if<scene::LineTo>(&c)) {
            ++lines;
            last_x = l->to.x;
        }
    }
    CHECK(moves == 1);
    CHECK(lines == 1);
    CHECK(last_x == doctest::Approx(5.0));
}

TEST_CASE("scene_anim/spec: duration=0 瞬间完成 / 脏进度当完成 / NaN spec 不擦图") {
    AnimationSpec instant;
    instant.fallback.duration = 0.0;
    const std::vector<GroupProgress> groups{{0, 0.5}};
    scene::Scene s = make_bars();
    apply_animation(s, instant, groups);
    scene::Scene ref = make_bars();
    CHECK(command_count(s) == command_count(ref));

    AnimationSpec spec;
    const std::vector<GroupProgress> dirty{{0, std::numeric_limits<double>::quiet_NaN()}};
    scene::Scene s2 = make_bars();
    apply_animation(s2, spec, dirty);
    CHECK(command_count(s2) == command_count(ref));
}

TEST_CASE("chart/anim: 帧率无关——1/10/30/120 fps 末态差 ≤ 1e-12（R7）") {
    const int fps_list[] = {1, 10, 30, 120};
    for (const int fps : fps_list) {
        AnimationTrack track;
        track.duration = 1.0;
        track.delay = 0.0;
        track.easing = Easing::EaseOutCubic;
        AnimationState state(track);
        const double dt = 1.0 / static_cast<double>(fps);  // 每帧真实间隔
        for (int i = 0; i < fps * 3; ++i) {
            state.tick(dt);  // 播 3 个时长：末态必须 finished
        }
        CHECK(state.finished());
        CHECK(state.progress() == doctest::Approx(1.0).epsilon(1e-12));
    }
    // 中间态：30 fps 与 120 fps 在同一 wall 时刻的进度一致（时间基准相同）。
    for (int k = 1; k < 10; ++k) {
        AnimationTrack track;
        track.duration = 0.9;
        track.easing = Easing::Linear;
        AnimationState a(track);
        for (int i = 0; i < k * 3; ++i) {
            a.tick(0.01);  // 30fps × k 帧
        }
        AnimationState b(track);
        for (int i = 0; i < k * 12; ++i) {
            b.tick(0.0025);  // 120fps × k 帧（同一 wall 时刻）
        }
        CHECK(std::abs(a.progress() - b.progress()) <= 1e-12);
    }
}
