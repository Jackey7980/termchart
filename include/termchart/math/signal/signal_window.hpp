// signal_window —— math/signal_window.hpp —— 窗函数（header-only）
// math/signal_window.hpp —— 窗函数（header-only）
#ifndef TERMCHART_MATH_SIGNAL_WINDOW_HPP
#define TERMCHART_MATH_SIGNAL_WINDOW_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace termchart::math::signal {

enum class WindowType : std::uint8_t { Rectangular, Hann, Hamming, Blackman };

[[nodiscard]] inline double window_value(WindowType type, std::size_t i,
                                         std::size_t count) noexcept {
    if (count <= 1) return 1.0;
    const double t = static_cast<double>(i) / static_cast<double>(count - 1);
    constexpr double kPi = 3.14159265358979323846;
    switch (type) {
        case WindowType::Rectangular: return 1.0;
        case WindowType::Hann: return 0.5 - 0.5 * std::cos(2.0 * kPi * t);
        case WindowType::Hamming: return 0.54 - 0.46 * std::cos(2.0 * kPi * t);
        case WindowType::Blackman:
            return 0.42 - 0.5 * std::cos(2.0 * kPi * t) +
                   0.08 * std::cos(4.0 * kPi * t);
    }
    return 1.0;
}

[[nodiscard]] inline std::vector<double> window(WindowType type, std::size_t count) noexcept {
    std::vector<double> out(count);
    for (std::size_t i = 0; i < count; ++i) out[i] = window_value(type, i, count);
    return out;
}

}  // namespace termchart::math::signal

#endif  // TERMCHART_MATH_SIGNAL_WINDOW_HPP
