// @concept C-12 —— 本文件落地：错误报告（汇总标题、描述与附加上下文）
// bug_report.hpp —— 错误报告
//   调用：BugReport::set_title()/add()/text()（设置标题）；追加一条上下文。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_BUG_REPORT_HPP
#define TERMCHART_APP_DIAG_BUG_REPORT_HPP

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

// 错误报告：标题、描述与上下文条目。
class BugReport {
public:
    // 设置标题。
    void set_title(std::string_view title) { title_ = title; }
    // 追加一条上下文。
    void add(std::string_view key, std::string_view value) { context_[std::string(key)] = value; }
    // 生成报告文本。
    std::string text() const {
        std::string out{"# "}; out.append(title_).push_back('\n');
        for (const auto& [k, v] : context_) out.append(k).append(": ").append(v).push_back('\n');
        return out;
    }
private:
    std::string title_;
    std::unordered_map<std::string, std::string> context_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_BUG_REPORT_HPP
