// @concept C-11 —— 本文件落地：保存管线（按顺序执行保存步骤并汇总结果）
// save_pipeline.hpp —— 保存管线
//   调用：SavePipeline::add()/run()/size()（登记一个步骤（返回 bool 表示成功））；执行全部步骤；任一步失败即停止并返回 false。
//   拒绝：条件不满足返回 false。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_SAVE_PIPELINE_HPP
#define TERMCHART_APP_DOC_SAVE_PIPELINE_HPP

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

// 保存管线：依次执行各保存步骤。
class SavePipeline {
public:
    // 登记一个步骤（返回 bool 表示成功）。
    void add(std::function<bool()> step) { steps_.push_back(std::move(step)); }
    // 执行全部步骤；任一步失败即停止并返回 false。
    bool run() const {
        for (const auto& step : steps_) if (step && !step()) return false;
        return true;
    }
    // 步骤数。
    std::size_t size() const noexcept { return steps_.size(); }
private:
    std::vector<std::function<bool()>> steps_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_SAVE_PIPELINE_HPP
