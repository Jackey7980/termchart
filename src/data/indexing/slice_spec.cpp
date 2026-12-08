// data/indexing/slice_spec.cpp —— 切片文本解析。
//
// 支持形式（与 NumPy 的字面量一致）：
//   ":"          整维
//   "2" / "-1"   整数索引（负值按长度归一）
//   "1:5"        半开区间
//   "1:5:2"      带步长
//   ":5" / "1:" / "::2"  省略端点
//   "..."        省略号
//   "None" / "newaxis"  新增维度
// 非法输入（空段、非数字、step==0）返回 InvalidArgument，不抛异常。

#include <string>
#include <string_view>
#include <vector>

#include "termchart/data/indexing/slice_spec.hpp"

namespace termchart::data {
namespace {

[[nodiscard]] bool parse_int(std::string_view text, std::ptrdiff_t& out) noexcept {
    if (text.empty()) {
        return false;
    }
    std::size_t i = 0;
    bool neg = false;
    if (text[0] == '+' || text[0] == '-') {
        neg = text[0] == '-';
        i = 1;
        if (text.size() == 1) {
            return false;
        }
    }
    std::ptrdiff_t v = 0;
    for (; i < text.size(); ++i) {
        const char c = text[i];
        if (c < '0' || c > '9') {
            return false;
        }
        v = v * 10 + static_cast<std::ptrdiff_t>(c - '0');
    }
    out = neg ? -v : v;
    return true;
}

[[nodiscard]] std::string_view trim(std::string_view s) noexcept {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) {
        s.remove_prefix(1);
    }
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) {
        s.remove_suffix(1);
    }
    return s;
}

[[nodiscard]] std::vector<std::string_view> split(std::string_view text) {
    std::vector<std::string_view> parts;
    std::size_t begin = 0;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        if (i == text.size() || text[i] == ':') {
            parts.push_back(text.substr(begin, i - begin));
            begin = i + 1;
        }
    }
    return parts;
}

}  // namespace

Result<SliceSpec> parse_slice(std::string_view text) noexcept {
    const std::string_view t = trim(text);

    if (t.empty()) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    if (t == ":") {
        return all();
    }
    if (t == "...") {
        return ellipsis();
    }
    if (t == "None" || t == "none" || t == "newaxis" || t == "np.newaxis") {
        return newaxis();
    }

    // 含冒号 → 切片
    if (t.find(':') != std::string_view::npos) {
        const std::vector<std::string_view> parts = split(t);
        if (parts.size() > 3) {
            return Unexpected{ErrorCode::InvalidArgument};
        }
        SliceSpec spec = all();
        if (!parts.empty()) {
            const std::string_view a = trim(parts[0]);
            if (!a.empty()) {
                std::ptrdiff_t v = 0;
                if (!parse_int(a, v)) {
                    return Unexpected{ErrorCode::InvalidArgument};
                }
                spec.start = v;
            }
        }
        if (parts.size() >= 2) {
            const std::string_view b = trim(parts[1]);
            if (!b.empty()) {
                std::ptrdiff_t v = 0;
                if (!parse_int(b, v)) {
                    return Unexpected{ErrorCode::InvalidArgument};
                }
                spec.stop = v;
            }
        }
        if (parts.size() == 3) {
            const std::string_view c = trim(parts[2]);
            if (!c.empty()) {
                std::ptrdiff_t v = 0;
                if (!parse_int(c, v)) {
                    return Unexpected{ErrorCode::InvalidArgument};
                }
                if (v == 0) {
                    return Unexpected{ErrorCode::InvalidArgument};
                }
                spec.step = v;
            }
        }
        return spec;
    }

    // 纯整数 → 整数索引
    std::ptrdiff_t v = 0;
    if (!parse_int(t, v)) {
        return Unexpected{ErrorCode::InvalidArgument};
    }
    return index(v);
}

}  // namespace termchart::data
