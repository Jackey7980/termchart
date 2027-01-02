// @concept C-08 —— 本文件落地：信任存储（登记受信任的实体）
// trust_store.hpp —— 信任存储
//   调用：TrustStore::trust()/revoke()/trusted()/size()（加入一个受信任实体）；撤销信任。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SECURITY_TRUST_STORE_HPP
#define TERMCHART_APP_SECURITY_TRUST_STORE_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::security {

// 信任存储：受信任实体集合。
class TrustStore {
public:
    // 加入一个受信任实体。
    void trust(std::string_view id) { trusted_[std::string(id)] = true; }
    // 撤销信任。
    void revoke(std::string_view id) { trusted_.erase(std::string(id)); }
    // 是否被信任。
    bool trusted(std::string_view id) const { return trusted_.count(std::string(id)) != 0; }
    // 实体数。
    std::size_t size() const noexcept { return trusted_.size(); }
private:
    std::unordered_map<std::string, bool> trusted_;
};

}  // namespace termchart::app::security

#endif  // TERMCHART_APP_SECURITY_TRUST_STORE_HPP
