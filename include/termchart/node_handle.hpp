// node_handle.hpp —— 组件树的 64 位代际句柄（header-only，P0 自 core/ 迁入顶层：
// 它被 461 个文件 include 且不属于任何 kit 子空间——§17.34.2 第 1 步）
//
// 为什么不是 32 位（20 位槽 + 12 位代）：虚拟化列表每秒几百次槽复用，
// 12 位代际 4096 次就耗尽，"槽退役"会从理论路径变成常见路径，池必漏。
// 32+32 的复用在每秒 1000 次下也要 136 年才耗尽，退役退回理论路径。
//
// 约定：
//   * `index == 0` 是**空句柄**（kNullNode），因此槽 0 不分配给真实节点，
//     分配器从 1 起。这样 `if (!h)` 就是唯一的有效性判断，不需要额外标志位。
//   * 句柄 8 字节、按值传、constexpr 可比较可哈希——可以直接当 map/键用。
//   * **跨帧只许持句柄**：`Widget*` 只在一次调用栈内有效（销毁延迟到帧末，
//     见分块 arena 的三条纪律）；后台线程连句柄都不许持，只持"数据 id + 版本号"。
#ifndef TERMCHART_NODE_HANDLE_HPP
#define TERMCHART_NODE_HANDLE_HPP

#include <cstddef>
#include <cstdint>
#include <functional>

namespace termchart {

/// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
struct NodeHandle {
    std::uint32_t index = 0;    // 槽下标；0 = 空
    std::uint32_t version = 0;  // 槽代际；槽每次回收 +1

    /// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
    constexpr NodeHandle() noexcept = default;
    /// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
    constexpr NodeHandle(std::uint32_t index_, std::uint32_t version_) noexcept
        : index(index_), version(version_) {}

    // 有效性只看 index：空句柄的 version 恒为 0。
    [[nodiscard]] constexpr bool valid() const noexcept { return index != 0; }
    /// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return valid(); }

    /// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
    constexpr bool operator==(const NodeHandle&) const noexcept = default;
    /// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
    constexpr bool operator!=(const NodeHandle&) const noexcept = default;

    // 打包成 64 位整数：便于日志、序列化、以及"用 64 位键做 unordered_map"。
    [[nodiscard]] constexpr std::uint64_t raw() const noexcept {
        return (static_cast<std::uint64_t>(index) << 32) |
               static_cast<std::uint64_t>(version);
    }
    /// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
    [[nodiscard]] static constexpr NodeHandle from_raw(std::uint64_t v) noexcept {
        return NodeHandle{static_cast<std::uint32_t>(v >> 32),
                          static_cast<std::uint32_t>(v & 0xFFFFFFFFu)};
    }
};

// 空句柄。所有"没有 / 由树根拥有"的语义都用它，不用 nullptr 也不用 0。
inline constexpr NodeHandle kNullNode{};

}  // namespace termchart

template <>
/// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
struct std::hash<termchart::NodeHandle> {
    /// P0 迁入（§17.34.2 第 1 步）；语义与逐行实现见原 behaviors.hpp / core/node_handle.hpp 注释。
    [[nodiscard]] std::size_t operator()(const termchart::NodeHandle& h) const noexcept {
        // 混合高低 32 位：直接用 raw() 会让"同 index 不同 version"的桶过近。
        const std::uint64_t v = h.raw();
        return static_cast<std::size_t>(v ^ (v >> 32));
    }
};

#endif  // TERMCHART_NODE_HANDLE_HPP
