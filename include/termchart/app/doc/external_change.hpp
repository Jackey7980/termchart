// @concept C-11 —— 本文件落地：外部变更记录（记录外部编辑的路径与检测时刻）
// external_change.hpp —— 外部变更记录
//   调用：ExternalChangeLog::record()/size()/at()（记录一次外部变更）；变更数。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_EXTERNAL_CHANGE_HPP
#define TERMCHART_APP_DOC_EXTERNAL_CHANGE_HPP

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

// 外部变更：路径与检测时刻。
struct ExternalChange {
    std::string path;
    double detected_at = 0.0;
};

// 外部变更记录器：保存最近的变更列表。
class ExternalChangeLog {
public:
    // 记录一次外部变更。
    void record(std::string_view path, double now) { changes_.push_back({std::string(path), now}); }
    // 变更数。
    std::size_t size() const noexcept { return changes_.size(); }
    // 读取第 i 条；越界返回 nullptr。
    const ExternalChange* at(std::size_t i) const {
        return i < changes_.size() ? &changes_[i] : nullptr;
    }
private:
    std::vector<ExternalChange> changes_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_EXTERNAL_CHANGE_HPP
