// @concept C-12 —— 本文件落地：快照（保存命名快照文本）
// snapshot.hpp —— 快照
//   调用：Snapshot::save()/get()（保存一个快照）；读取快照；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_SNAPSHOT_HPP
#define TERMCHART_APP_TEST_SNAPSHOT_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::test {

// 快照：名字到文本的映射。
class Snapshot {
public:
    // 保存一个快照。
    void save(std::string_view name, std::string text) { snaps_[std::string(name)] = std::move(text); }
    // 读取快照；不存在返回空串。
    std::string_view get(std::string_view name) const {
        auto it = snaps_.find(std::string(name));
        return it == snaps_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> snaps_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_SNAPSHOT_HPP
