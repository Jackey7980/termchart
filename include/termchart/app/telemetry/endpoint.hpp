// @concept C-12 —— 本文件落地：遥测端点（保存上传地址与可用性）
// endpoint.hpp —— 遥测端点
//   调用：Endpoint::Endpoint()/enable()/disable()/available()/url()（用地址构造）；标记端点可用。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TELEMETRY_ENDPOINT_HPP
#define TERMCHART_APP_TELEMETRY_ENDPOINT_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::telemetry {

// 遥测端点：地址与可用性标记。
class Endpoint {
public:
    // 用地址构造。
    explicit Endpoint(std::string url) : url_(std::move(url)) {}
    // 标记端点可用。
    void enable() noexcept { available_ = true; }
    // 标记端点不可用。
    void disable() noexcept { available_ = false; }
    // 是否可用。
    bool available() const noexcept { return available_; }
    // 端点地址。
    const std::string& url() const noexcept { return url_; }
private:
    std::string url_;
    bool available_ = false;
};

}  // namespace termchart::app::telemetry

#endif  // TERMCHART_APP_TELEMETRY_ENDPOINT_HPP
