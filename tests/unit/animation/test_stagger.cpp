// test_stagger.cpp —— Stagger 6 策略延迟序列（M0 验收：6 策略延迟序列）
//
// 口径（§8.1）：First/Last/Center/Edges 是解析公式，逐点精确断言；
// Random 是 seed 驱动的确定性**真置换**（每个位置恰出现一次，同 seed 逐位
// 可复现，R5）；FromPoint 是归一化投影到焦点位置的欧氏距离。
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <set>
#include <vector>

#include "termchart/animation/stagger.hpp"

namespace {

using namespace termchart;
using namespace termchart::animation;

}  // namespace

TEST_CASE("animation/stagger: First / Last / Center / Edges 解析公式") {
    const std::size_t n = 6;
    Stagger s;
    s.step = 0.05;

    s.from = StaggerFrom::First;
    for (std::size_t i = 0; i < n; ++i) {
        CHECK(stagger_delay(s, i, n) == doctest::Approx(0.05 * static_cast<double>(i)));
    }
    s.from = StaggerFrom::Last;
    for (std::size_t i = 0; i < n; ++i) {
        CHECK(stagger_delay(s, i, n) == doctest::Approx(0.05 * static_cast<double>(n - 1 - i)));
    }
    s.from = StaggerFrom::Center;
    for (std::size_t i = 0; i < n; ++i) {
        CHECK(stagger_delay(s, i, n) ==
              doctest::Approx(0.05 * std::abs(static_cast<double>(i) - 2.5)));
    }
    // Center：0 与 5 各 0.125、1 与 4 各 0.075、2 与 3 各 0.025（对称）。
    CHECK(stagger_delay(s, 0, n) == doctest::Approx(stagger_delay(s, 5, n)));
    CHECK(stagger_delay(s, 1, n) == doctest::Approx(stagger_delay(s, 4, n)));
    CHECK(stagger_delay(s, 2, n) == doctest::Approx(stagger_delay(s, 3, n)));
    s.from = StaggerFrom::Edges;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t d = i < n - 1 - i ? i : n - 1 - i;
        CHECK(stagger_delay(s, i, n) == doctest::Approx(0.05 * static_cast<double>(d)));
    }
    // Edges：两端为 0，中间最大（与 Center 反向）。
    CHECK(stagger_delay(s, 0, n) == 0.0);
    CHECK(stagger_delay(s, 5, n) == 0.0);
    CHECK(stagger_delay(s, 3, n) == doctest::Approx(0.1));
}

TEST_CASE("animation/stagger: Random 固定 seed 逐位复现且为真置换") {
    const std::size_t n = 8;
    Stagger s;
    s.step = 0.25;
    s.from = StaggerFrom::Random;
    s.seed = 42;

    std::vector<double> first(n);
    for (std::size_t i = 0; i < n; ++i) {
        first[i] = stagger_delay(s, i, n);
    }
    // 同 seed 复现：逐位一致。
    for (std::size_t i = 0; i < n; ++i) {
        CHECK(stagger_delay(s, i, n) == first[i]);
    }
    // 真置换：延迟值恰为 {0, step, 2step, ..., (n-1)step} 各一次。
    std::multiset<int> slots;
    for (std::size_t i = 0; i < n; ++i) {
        CHECK(first[i] >= 0.0);
        CHECK(first[i] <= 0.25 * static_cast<double>(n - 1));
        slots.insert(static_cast<int>(first[i] / 0.25 + 0.5));
    }
    CHECK(slots.size() == n);
    for (int k = 0; k < static_cast<int>(n); ++k) {
        CHECK(slots.count(k) == 1);
    }
    // 不是恒等序（8 元素恒等概率 1/8!≈2.5e-5；本 seed 实测非恒等）。
    bool identity = true;
    for (std::size_t i = 0; i < n; ++i) {
        if (first[i] != 0.25 * static_cast<double>(i)) {
            identity = false;
        }
    }
    CHECK_FALSE(identity);
}

TEST_CASE("animation/stagger: FromPoint 距离辐射与退化边界") {
    Stagger s;
    s.step = 1.0;
    s.from = StaggerFrom::FromPoint;
    s.origin_x = 0.0;
    s.origin_y = 0.0;
    const std::size_t n = 5;
    for (std::size_t i = 0; i < n; ++i) {
        const double pos = static_cast<double>(i) / 4.0;
        CHECK(stagger_delay(s, i, n) == doctest::Approx(pos));
    }
    // 焦点挪到中间：最近元素在中点（n=5 时 i=2 距离 0）。
    s.origin_x = 0.5;
    CHECK(stagger_delay(s, 2, n) == doctest::Approx(0.0));
    CHECK(stagger_delay(s, 0, n) == doctest::Approx(0.5));
    CHECK(stagger_delay(s, 4, n) == doctest::Approx(0.5));
    // origin_y 参与欧氏距离（焦点离线一段距离时全体整体后移）。
    s.origin_x = 0.0;
    s.origin_y = 1.0;
    CHECK(stagger_delay(s, 0, n) == doctest::Approx(1.0));

    // 退化：n=0 → 0；n=1 → 全部策略 0。
    Stagger any;
    any.from = StaggerFrom::Random;
    CHECK(stagger_delay(any, 0, 0) == 0.0);
    CHECK(stagger_delay(any, 0, 1) == 0.0);
    any.from = StaggerFrom::FromPoint;
    CHECK(stagger_delay(any, 0, 1) == 0.0);
}
