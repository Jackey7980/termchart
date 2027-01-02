// @concept C-11 —— 本文件落地：远端后端（保存远端地址与连接标记）
// backend_remote.hpp —— 远端后端
//   调用：BackendRemote::BackendRemote()/connect()/disconnect()/connected()/url()（用地址构造）；标记已连接。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_BACKEND_REMOTE_HPP
#define TERMCHART_APP_DOC_BACKEND_REMOTE_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::doc {

// 远端后端：地址与连接状态。
class BackendRemote {
public:
    // 用地址构造。
    explicit BackendRemote(std::string url) : url_(std::move(url)) {}
    // 标记已连接。
    void connect() noexcept { connected_ = true; }
    // 标记断开。
    void disconnect() noexcept { connected_ = false; }
    // 是否连接。
    bool connected() const noexcept { return connected_; }
    // 远端地址。
    const std::string& url() const noexcept { return url_; }
private:
    std::string url_;
    bool connected_ = false;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_BACKEND_REMOTE_HPP
