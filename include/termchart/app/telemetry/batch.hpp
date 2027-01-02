// @concept C-12 —— 本文件落地：遥测批处理（攒够一批后交给回调）
// batch.hpp —— 遥测批处理
//   调用：Batch::threshold_()/add()/pending()（用阈值与回调构造）；加入一条事件；达到阈值时触发回调并清空。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TELEMETRY_BATCH_HPP
#define TERMCHART_APP_TELEMETRY_BATCH_HPP

#include <algorithm>

#include <functional>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::telemetry {

// 遥测批处理：攒够阈值触发回调。
class Batch {
public:
    // 用阈值与回调构造。
    Batch(std::size_t threshold, std::function<void(const std::vector<std::string>&)> flush)
        : threshold_(threshold ? threshold : 1), flush_(std::move(flush)) {}
    // 加入一条事件；达到阈值时触发回调并清空。
    void add(std::string_view event) {
        events_.emplace_back(event);
        if (events_.size() >= threshold_) { if (flush_) flush_(events_); events_.clear(); }
    }
    // 当前缓存事件数。
    std::size_t pending() const noexcept { return events_.size(); }
private:
    std::size_t threshold_;
    std::function<void(const std::vector<std::string>&)> flush_;
    std::vector<std::string> events_;
};

}  // namespace termchart::app::telemetry

#endif  // TERMCHART_APP_TELEMETRY_BATCH_HPP
