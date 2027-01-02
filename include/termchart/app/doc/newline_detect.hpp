// @concept C-11 —— 本文件落地：换行检测（识别文本使用的换行符）
// newline_detect.hpp —— 换行检测
//   调用：NewlineDetect::detect()（检测换行风格）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_NEWLINE_DETECT_HPP
#define TERMCHART_APP_DOC_NEWLINE_DETECT_HPP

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

// 换行符类型：LF、CRLF、未知。
enum class Newline : std::uint8_t { Lf, Crlf, Unknown };

// 换行检测器：按首个换行判断。
class NewlineDetect {
public:
    // 检测换行风格。
    static Newline detect(std::string_view text) {
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '\r' && i + 1 < text.size() && text[i+1] == '\n') return Newline::Crlf;
            if (text[i] == '\n') return Newline::Lf;
        }
        return Newline::Unknown;
    }
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_NEWLINE_DETECT_HPP
