// @concept C-11 —— 本文件落地：快照历史（按版本保存文档文本快照）
// snapshot_history.hpp —— 快照历史
//   调用：SnapshotHistory::save()/get()/size()（保存一个版本快照）；读取版本快照；不存在返回 nullptr。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DOC_SNAPSHOT_HISTORY_HPP
#define TERMCHART_APP_DOC_SNAPSHOT_HISTORY_HPP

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

// 快照历史：版本到文本的映射。
class SnapshotHistory {
public:
    // 保存一个版本快照。
    void save(std::uint32_t version, std::string text) { snaps_[version] = std::move(text); }
    // 读取版本快照；不存在返回 nullptr。
    const std::string* get(std::uint32_t version) const {
        auto it = snaps_.find(version);
        return it == snaps_.end() ? nullptr : &it->second;
    }
    // 快照数。
    std::size_t size() const noexcept { return snaps_.size(); }
private:
    std::unordered_map<std::uint32_t, std::string> snaps_;
};

}  // namespace termchart::app::doc

#endif  // TERMCHART_APP_DOC_SNAPSHOT_HISTORY_HPP
