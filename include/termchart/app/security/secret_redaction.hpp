// @concept C-08 —— 本文件落地：密钥脱敏（按前缀识别并遮蔽密钥）
// secret_redaction.hpp —— 密钥脱敏
//   调用：SecretRedaction::redact()/sensitive()（脱敏单个值）；判断键名是否敏感（含 key/token/secret）。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_SECURITY_SECRET_REDACTION_HPP
#define TERMCHART_APP_SECURITY_SECRET_REDACTION_HPP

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

// 密钥脱敏：以固定掩码替换敏感值。
class SecretRedaction {
public:
    // 脱敏单个值。
    static std::string redact(std::string_view value) { return value.empty() ? std::string{} : std::string("***"); }
    // 判断键名是否敏感（含 key/token/secret）。
    static bool sensitive(std::string_view name) {
        return name.find("key") != std::string_view::npos ||
               name.find("token") != std::string_view::npos ||
               name.find("secret") != std::string_view::npos;
    }
};

}  // namespace termchart::app::security

#endif  // TERMCHART_APP_SECURITY_SECRET_REDACTION_HPP
