// @concept C-12 —— 本文件落地：帧时间线（记录每帧耗时）
// frame_timeline.hpp —— 帧时间线
//   调用：FrameTimeline::add()/average()/size()（记录一帧耗时）；平均耗时；无帧返回 0。
//   拒绝：空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_DIAG_FRAME_TIMELINE_HPP
#define TERMCHART_APP_DIAG_FRAME_TIMELINE_HPP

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

// 帧时间线：逐帧耗时记录。
class FrameTimeline {
public:
    // 记录一帧耗时。
    void add(double ms) { frames_.push_back(ms); }
    // 平均耗时；无帧返回 0。
    double average() const noexcept {
        if (frames_.empty()) return 0.0;
        double sum = 0.0; for (double f : frames_) sum += f;
        return sum / static_cast<double>(frames_.size());
    }
    // 帧数。
    std::size_t size() const noexcept { return frames_.size(); }
private:
    std::vector<double> frames_;
};

}  // namespace termchart::app::diag

#endif  // TERMCHART_APP_DIAG_FRAME_TIMELINE_HPP
