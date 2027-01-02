// @concept C-08 —— 本文件落地：宿主能力面与两形态（S13.1 / S13.9，header-only）
// host.hpp —— 宿主能力面与两形态（S13.1 / S13.9，header-only）
//   调用：IHost::form()/owns_loop()/capabilities()/has()/run()/HeadlessHost()。
//   拒绝：未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_BACKEND_HOST_HOST_HPP
#define TERMCHART_BACKEND_HOST_HOST_HPP

#include <cstdint>
#include <functional>
#include <string_view>

namespace termchart::backend {

enum class HostForm : std::uint8_t { Embedded, OwnsLoop };
enum class CapabilityBit : std::uint8_t {
    Color = 1u << 0,
    Mouse = 1u << 1,
    Clipboard = 1u << 2,
    Cpr = 1u << 3,
    Timer = 1u << 4,
};

class IHost {
public:
    virtual ~IHost() = default;
    [[nodiscard]] virtual HostForm form() const noexcept = 0;
    [[nodiscard]] virtual bool owns_loop() const noexcept {
        return form() == HostForm::OwnsLoop;
    }
    [[nodiscard]] virtual std::uint8_t capabilities() const noexcept = 0;
    [[nodiscard]] bool has(CapabilityBit bit) const noexcept {
        return (capabilities() & static_cast<std::uint8_t>(bit)) != 0;
    }
    virtual void run(std::function<void()> tick) = 0;
};

// 测试/嵌入宿主：不拥有事件循环，tick 由外部泵驱动。
class HeadlessHost final : public IHost {
public:
    explicit HeadlessHost(std::uint8_t capabilities = 0) noexcept : caps_(capabilities) {}
    [[nodiscard]] HostForm form() const noexcept override { return HostForm::Embedded; }
    [[nodiscard]] std::uint8_t capabilities() const noexcept override { return caps_; }
    void run(std::function<void()> tick) override { pending_ = std::move(tick); }
    void pump() {
        if (pending_) {
            auto tick = std::move(pending_);
            pending_ = nullptr;
            tick();
        }
    }
    [[nodiscard]] bool has_pending() const noexcept { return static_cast<bool>(pending_); }

private:
    std::uint8_t caps_;
    std::function<void()> pending_;
};

// 能力降级矩阵：端不支持时明确给出替代路径，不静默假装支持。
[[nodiscard]] constexpr std::string_view fallback_for(CapabilityBit bit) noexcept {
    switch (bit) {
        case CapabilityBit::Color: return "sgr-bold-reverse";
        case CapabilityBit::Mouse: return "keyboard-navigation";
        case CapabilityBit::Clipboard: return "selection-buffer";
        case CapabilityBit::Cpr: return "query-size-once";
        case CapabilityBit::Timer: return "external-pump";
    }
    return "unsupported";
}

}  // namespace termchart::backend

#endif  // TERMCHART_BACKEND_HOST_HOST_HPP
