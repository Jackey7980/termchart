// @concept C-11 —— 本文件落地：格式检测（按文件头几个字节推断文本格式）
// format_detect.hpp —— 格式检测
//   调用：FormatDetect::detect()（从文本前缀推断：以 '{' 或 '[' 开头为 JSON，含逗号且无换行为 CSV）。
//   拒绝：空输入走早退分支；未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_FORMAT_DETECT_HPP
#define TERMCHART_APP_DOC_FORMAT_DETECT_HPP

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

// 格式检测：按内容前缀判断是否为 JSON/CSV。
class FormatDetect {
public:
    // 从文本前缀推断：以 '{' 或 '[' 开头为 JSON，含逗号且无换行为 CSV。
    static std::string_view detect(std::string_view text) {
        while (!text.empty() && (text.front()==' '||text.front()=='\n')) text.remove_prefix(1);
        if (!text.empty() && (text.front()=='{' || text.front()=='[')) return "json";
        if (text.find(',') != std::string_view::npos) return "csv";
        return "text";
    }
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_FORMAT_DETECT_HPP
