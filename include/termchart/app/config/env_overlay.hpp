// @concept C-02 —— 本文件落地：环境变量覆盖层（把环境变量按前缀映射为配置键并覆盖）
// env_overlay.hpp —— 环境变量覆盖层
//   调用：EnvOverlay::EnvOverlay()/prefix()（显式构造前缀（如 "APP_"））；当前前缀。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_ENV_OVERLAY_HPP
#define TERMCHART_APP_CONFIG_ENV_OVERLAY_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::config {

// 环境变量覆盖器：只接受带指定前缀的变量，前缀之后的部分作为键。
class EnvOverlay {
public:
    // 显式构造前缀（如 "APP_"）。
    explicit EnvOverlay(std::string prefix) : prefix_(std::move(prefix)) {}
    // 应用一条环境变量：匹配前缀则写入配置表，返回是否命中。
    bool apply(std::string_view name, std::string_view value,
               std::unordered_map<std::string, std::string>& cfg) const {
        if (name.size() <= prefix_.size()) return false;
        if (name.substr(0, prefix_.size()) != prefix_) return false;
        cfg[std::string(name.substr(prefix_.size()))] = std::string(value);
        return true;
    }
    // 当前前缀。
    const std::string& prefix() const noexcept { return prefix_; }
private:
    std::string prefix_;
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_ENV_OVERLAY_HPP
