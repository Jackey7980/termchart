// @concept C-08 —— 本文件落地：ANSI 适配器登记（记录 ANSI 适配器是否已登记）
// adapter_ansi.hpp.hpp —— ANSI 适配器登记
// 本文件：记录 ANSI 适配器是否已登记。
#ifndef TERMCHART_BACKEND_HOST_ADAPTER_ANSI_HPP
#define TERMCHART_BACKEND_HOST_ADAPTER_ANSI_HPP

#include <algorithm>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>

namespace termchart::backend::host {

// ANSI 适配器登记项：端名与是否启用。
struct AdapterAnsi {
    std::string name = "ansi";  // 端名
    bool enabled = true;        // 是否启用
};

}  // namespace termchart::backend::host

#endif  // TERMCHART_BACKEND_HOST_ADAPTER_ANSI_HPP
