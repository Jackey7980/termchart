// @concept C-02 —— 本文件落地：密钥脱敏（登记敏感键并把其值替换为掩码）
// secrets.hpp —— 密钥脱敏
//   调用：Secrets::mark()（把一个键登记为敏感）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_CONFIG_SECRETS_HPP
#define TERMCHART_APP_CONFIG_SECRETS_HPP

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

// 密钥脱敏器：记录需要脱敏的键，输出时以固定掩码替代。
class Secrets {
public:
    // 把一个键登记为敏感。
    void mark(std::string_view key) { secret_keys_[std::string(key)] = true; }
    // 脱敏一张表：敏感键的值替换为 "***"，原表不变。
    std::unordered_map<std::string, std::string> redact(
            const std::unordered_map<std::string, std::string>& cfg) const {
        auto out = cfg;
        for (const auto& entry : secret_keys_) { const auto& key = entry.first;
            auto it = out.find(key);
            if (it != out.end()) it->second = "***";
        }
        return out;
    }
private:
    std::unordered_map<std::string, bool> secret_keys_;
};

}  // namespace termchart::app::config

#endif  // TERMCHART_APP_CONFIG_SECRETS_HPP
