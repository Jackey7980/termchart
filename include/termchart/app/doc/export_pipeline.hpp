// @concept C-11 —— 本文件落地：导出管线（把文档段落按分隔符导出）
// export_pipeline.hpp —— 导出管线
//   调用：ExportPipeline::ExportPipeline()/export_text()（用分隔符构造）；导出段落列表。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_EXPORT_PIPELINE_HPP
#define TERMCHART_APP_DOC_EXPORT_PIPELINE_HPP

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

// 导出管线：按分隔符把段落拼成文本。
class ExportPipeline {
public:
    // 用分隔符构造。
    explicit ExportPipeline(std::string sep) : sep_(std::move(sep)) {}
    // 导出段落列表。
    std::string export_text(const std::vector<std::string>& paragraphs) const {
        std::string out;
        for (std::size_t i = 0; i < paragraphs.size(); ++i) {
            if (i) out.append(sep_);
            out.append(paragraphs[i]);
        }
        return out;
    }
private:
    std::string sep_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_EXPORT_PIPELINE_HPP
