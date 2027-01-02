// @concept C-11 —— 本文件落地：导入管线（按分隔符把文本拆成段落）
// import_pipeline.hpp —— 导入管线
//   调用：ImportPipeline::ImportPipeline()/import_text()（用分隔符构造）；导入文本为段落列表。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_IMPORT_PIPELINE_HPP
#define TERMCHART_APP_DOC_IMPORT_PIPELINE_HPP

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

// 导入管线：按分隔符拆分文本。
class ImportPipeline {
public:
    // 用分隔符构造。
    explicit ImportPipeline(std::string sep) : sep_(std::move(sep)) {}
    // 导入文本为段落列表。
    std::vector<std::string> import_text(std::string_view text) const {
        std::vector<std::string> out;
        std::size_t pos = 0;
        while (pos < text.size()) {
            std::size_t end = text.find(sep_, pos);
            if (end == std::string_view::npos) end = text.size();
            out.emplace_back(text.substr(pos, end - pos));
            pos = end + sep_.size();
        }
        return out;
    }
private:
    std::string sep_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_IMPORT_PIPELINE_HPP
