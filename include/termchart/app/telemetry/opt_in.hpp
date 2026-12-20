// @concept C-12
// opt_in.hpp.hpp —— 遥测同意
// 手工填实：记录用户是否同意遥测。
#ifndef TERMCHART_APP_TELEMETRY_OPT_IN_HPP
#define TERMCHART_APP_TELEMETRY_OPT_IN_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::kit::app::telemetry {

// 遥测同意状态。
class OptIn {
public:
    // 设置同意标志。
    void set(bool enabled) noexcept { enabled_ = enabled; }
    // 是否已同意。
    bool enabled() const noexcept { return enabled_; }
private:
    bool enabled_ = false;
};

}  // namespace termchart::kit::app::telemetry

#endif  // TERMCHART_APP_TELEMETRY_OPT_IN_HPP
