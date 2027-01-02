// @concept C-12 —— 本文件落地：转储写入器（把键值表拼成可落盘的转储文本）
// dump_writer.hpp —— 转储写入器
//   调用：DumpWriter::dump()（生成转储文本：每行 "key=value"）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_DUMP_WRITER_HPP
#define TERMCHART_APP_DIAG_DUMP_WRITER_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::diag {

// 转储写入器：把键值表拼成文本。
class DumpWriter {
public:
    // 生成转储文本：每行 "key=value"。
    static std::string dump(const std::unordered_map<std::string, std::string>& values) {
        std::string out;
        for (const auto& [k, v] : values) out.append(k).append("=").append(v).push_back('\n');
        return out;
    }
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_DUMP_WRITER_HPP
