// @concept C-12 —— 本文件落地：模糊测试驱动（按种子产生伪随机输入）
// fuzz_driver.hpp —— 模糊测试驱动
//   调用：FuzzDriver::FuzzDriver()/next()/below()（用种子构造）；产生下一个 32 位随机值。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_FUZZ_DRIVER_HPP
#define TERMCHART_APP_TEST_FUZZ_DRIVER_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::test {

// 模糊测试驱动：线性同余伪随机源。
class FuzzDriver {
public:
    // 用种子构造。
    explicit FuzzDriver(std::uint64_t seed) noexcept : state_(seed) {}
    // 产生下一个 32 位随机值。
    std::uint32_t next() noexcept {
        state_ = state_ * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<std::uint32_t>(state_ >> 32);
    }
    // 产生指定范围内的值。
    std::uint32_t below(std::uint32_t n) noexcept { return n ? next() % n : 0; }
private:
    std::uint64_t state_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_FUZZ_DRIVER_HPP
