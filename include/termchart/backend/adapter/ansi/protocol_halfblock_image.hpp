// @concept C-08 C-09
// protocol_halfblock_image.hpp —— S13.7 端口组件（由 tools/gen_components.py 生成，禁手改）
#ifndef TERMCHART_KIT_S13_7_PROTOCOL_HALFBLOCK_IMAGE_HPP
#define TERMCHART_KIT_S13_7_PROTOCOL_HALFBLOCK_IMAGE_HPP

#include <cstdint>

#include "termchart/core/node_handle.hpp"

namespace termchart::kit::backend::adapter::ansi {

// 端口组件：零 widget 依赖，持句柄 + 端能力位 + 降级路径 + 绑定生命周期。
class ProtocolHalfblockImageComponent final {
public:
    enum class State : std::uint8_t { Unbound, Active, Degraded };  // 端口生命周期三态

    explicit constexpr ProtocolHalfblockImageComponent(::termchart::NodeHandle handle) noexcept : handle_(handle) {}  // 以节点句柄构造
    [[nodiscard]] constexpr ::termchart::NodeHandle handle() const noexcept { return handle_; }  // 节点句柄
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "protocol_halfblock_image"; }  // 稳定注册名
    [[nodiscard]] static constexpr const char* concept_tag() noexcept { return "C-08 C-09"; }  // 概念标记
    [[nodiscard]] static constexpr const char* endpoint() noexcept { return "ansi"; }  // 所属端

    // 能力位来自 host.hpp::CapabilityBit，0x1f 表示本端声明支持的能力集合。
    [[nodiscard]] static constexpr std::uint8_t capabilities() noexcept { return 0x1f; }
    // 能力缺失时的降级路径，来自 host.hpp::fallback_for，不静默假装支持。
    [[nodiscard]] static constexpr const char* fallback() noexcept { return "sgr-bold-reverse"; }
    [[nodiscard]] constexpr bool has(std::uint8_t bit) const noexcept { return (capabilities() & bit) != 0; }  // 能力位查询

    [[nodiscard]] constexpr State state() const noexcept { return state_; }  // 当前生命周期状态
    constexpr void activate() noexcept { state_ = State::Active; }  // 绑定完成后转活跃
    constexpr void degrade() noexcept { state_ = State::Degraded; }  // 能力缺失走降级
    void reset_transient() noexcept { state_ = State::Unbound; }  // 复位到未绑定

private:
    ::termchart::NodeHandle handle_;  // 只持句柄（纪律 6.41）
    State state_ = State::Unbound;  // 瞬态，可复位（纪律 6.41）
};

}  // namespace termchart::kit::backend::adapter::ansi

#endif  // TERMCHART_KIT_S13_7_PROTOCOL_HALFBLOCK_IMAGE_HPP
