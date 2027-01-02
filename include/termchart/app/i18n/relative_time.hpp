// @concept C-12 —— 本文件落地：相对时间（把秒差格式化为相对时间文本）
// relative_time.hpp —— 相对时间
//   调用：RelativeTime::format()（把秒差格式化：分钟/小时/天）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_RELATIVE_TIME_HPP
#define TERMCHART_APP_I18N_RELATIVE_TIME_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::i18n {

// 相对时间格式化。
class RelativeTime {
public:
    // 把秒差格式化：分钟/小时/天。
    static std::string format(std::int64_t seconds) {
        if (seconds < 60) return std::to_string(seconds) + "s";
        if (seconds < 3600) return std::to_string(seconds / 60) + "m";
        if (seconds < 86400) return std::to_string(seconds / 3600) + "h";
        return std::to_string(seconds / 86400) + "d";
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_RELATIVE_TIME_HPP
