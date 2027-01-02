// @concept C-12 —— 本文件落地：录制回放（录制输入并原样回放）
// record_replay.hpp —— 录制回放
//   调用：RecordReplay::record()/replay()/size()（录制一条输入）；回放所有输入，交给回调。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_RECORD_REPLAY_HPP
#define TERMCHART_APP_TEST_RECORD_REPLAY_HPP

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

// 录制回放：录制后按序回放。
class RecordReplay {
public:
    // 录制一条输入。
    void record(std::string_view input) { inputs_.emplace_back(input); }
    // 回放所有输入，交给回调。
    void replay(std::function<void(std::string_view)> sink) const {
        for (const auto& input : inputs_) if (sink) sink(input);
    }
    // 录制条数。
    std::size_t size() const noexcept { return inputs_.size(); }
private:
    std::vector<std::string> inputs_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_RECORD_REPLAY_HPP
