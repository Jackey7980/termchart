// @concept C-11 —— 本文件落地：编码检测（识别 UTF-8 BOM 与 ASCII）
// encoding_detect.hpp —— 编码检测
//   调用：EncodingDetect::detect()（检测编码）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_ENCODING_DETECT_HPP
#define TERMCHART_APP_DOC_ENCODING_DETECT_HPP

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

// 编码检测：识别 UTF-8 BOM、ASCII 与其他。
enum class Encoding : std::uint8_t { Ascii, Utf8, Utf8Bom, Other };

// 编码检测器：按前几个字节判断。
class EncodingDetect {
public:
    // 检测编码。
    static Encoding detect(std::string_view bytes) {
        if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0])==0xEF &&
            static_cast<unsigned char>(bytes[1])==0xBB &&
            static_cast<unsigned char>(bytes[2])==0xBF) return Encoding::Utf8Bom;
        bool ascii = true;
        for (char raw : bytes) { unsigned char c = static_cast<unsigned char>(raw); if (c > 0x7F) { ascii = false; break; } }
        if (ascii) return Encoding::Ascii;
        return Encoding::Utf8;
    }
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_ENCODING_DETECT_HPP
