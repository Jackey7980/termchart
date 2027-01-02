// @concept C-07 —— 本文件落地：看门狗（记录喂狗时刻并检测超时）
// watchdog.hpp —— 看门狗
//   调用：Watchdog::Watchdog()/feed()/expired()（用超时阈值构造）；喂狗：重置计时。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_WATCHDOG_HPP
#define TERMCHART_APP_RUNTIME_WATCHDOG_HPP

#include <algorithm>
#include <unordered_map>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::app::runtime {

// 看门狗：以抽象时间单位检测是否超时未喂。
class Watchdog {
public:
    // 用超时阈值构造。
    explicit Watchdog(double timeout) noexcept : timeout_(timeout) {}
    // 喂狗：重置计时。
    void feed(double now) noexcept { last_feed_ = now; fed_ = true; }
    // 检查是否超时；未喂过视为超时。
    bool expired(double now) const noexcept {
        return !fed_ || now - last_feed_ > timeout_;
    }
private:
    double timeout_;
    double last_feed_ = 0.0;
    bool fed_ = false;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_WATCHDOG_HPP
