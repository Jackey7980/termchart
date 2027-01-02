// @concept C-07 —— 本文件落地：资源池（按可用集合借出与归还资源）
// resource_pool.hpp —— 资源池
//   调用：ResourcePool::ResourcePool()/acquire()/release()/available()（用资源 id 列表构造池）；借出一个资源；池空返回 false。
//   拒绝：条件不满足返回 false；空输入走早退分支。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_RUNTIME_RESOURCE_POOL_HPP
#define TERMCHART_APP_RUNTIME_RESOURCE_POOL_HPP

#include <algorithm>
#include <unordered_map>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace termchart::app::runtime {

// 资源池：以整数 id 表示资源，借出后从空闲集合移除。
class ResourcePool {
public:
    // 用资源 id 列表构造池。
    explicit ResourcePool(std::vector<std::uint32_t> ids) {
        for (auto id : ids) free_.push_back(id);
    }
    // 借出一个资源；池空返回 false。
    bool acquire(std::uint32_t& out) {
        if (free_.empty()) return false;
        out = free_.back();
        free_.pop_back();
        return true;
    }
    // 归还一个资源。
    void release(std::uint32_t id) { free_.push_back(id); }
    // 空闲资源数。
    std::size_t available() const noexcept { return free_.size(); }
private:
    std::vector<std::uint32_t> free_;
};

}  // namespace termchart::app::runtime

#endif  // TERMCHART_APP_RUNTIME_RESOURCE_POOL_HPP
