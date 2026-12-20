// @concept C-08
// adapter_headless.hpp.hpp —— 无头适配器登记
// 手工填实：记录无头适配器是否已登记。
#ifndef TERMCHART_BACKEND_HOST_ADAPTER_HEADLESS_HPP
#define TERMCHART_BACKEND_HOST_ADAPTER_HEADLESS_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::kit::backend::host {

// 无头适配器登记项：端名与是否启用。
struct AdapterHeadless {
    std::string name = "headless";  // 端名
    bool enabled = true;            // 是否启用
};

}  // namespace termchart::kit::backend::host

#endif  // TERMCHART_BACKEND_HOST_ADAPTER_HEADLESS_HPP
