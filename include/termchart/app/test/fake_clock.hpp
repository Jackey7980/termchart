// @concept C-12
// fake_clock.hpp.hpp —— 假时钟
// 手工填实：可控时钟供测试注入时间。
#ifndef TERMCHART_APP_TEST_FAKE_CLOCK_HPP
#define TERMCHART_APP_TEST_FAKE_CLOCK_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::kit::app::test {

// 假时钟：手动推进的当前时间。
class FakeClock {
public:
    // 设置当前时间。
    void set(double now) noexcept { now_ = now; }
    // 推进一段时间。
    void advance(double dt) noexcept { now_ += dt; }
    // 当前时间。
    double now() const noexcept { return now_; }
private:
    double now_ = 0.0;
};

}  // namespace termchart::kit::app::test

#endif  // TERMCHART_APP_TEST_FAKE_CLOCK_HPP
