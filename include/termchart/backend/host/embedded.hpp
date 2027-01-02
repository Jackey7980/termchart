// @concept C-08 —— 本文件落地：嵌入宿主五坑（S13.10，header-only）
// embedded.hpp —— 嵌入宿主五坑（S13.10，header-only）
//   调用：DetachToken::alive()/EmbeddedHost()/form()/capabilities()/run()/token()（/ token 是否仍指向活着的宿主）；/ 以能力位构造；能力位与 HostForm 无关（两种形态能力协商一致）。
//   拒绝：条件不满足返回 false；未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_BACKEND_HOST_EMBEDDED_HPP
#define TERMCHART_BACKEND_HOST_EMBEDDED_HPP

#include <cstdint>
#include <functional>
#include <memory>
#include <string_view>
#include <utility>

#include "termchart/backend/host/host.hpp"

namespace termchart::backend {

/// 宿主坐标平面上的点（像素）；IME 坐标换算的输入/输出类型。
struct EmbeddedPoint {
    /// 水平坐标。
    double x = 0.0;
    /// 垂直坐标。
    double y = 0.0;
    /// 逐分量相等，便于测试与调用方比较。
    [[nodiscard]] friend constexpr bool operator==(EmbeddedPoint a, EmbeddedPoint b) noexcept {
        return a.x == b.x && a.y == b.y;
    }
};

/// 嵌入宿主：被动帧驱动 + 五坑显式处理，不启动线程/消息循环。
class EmbeddedHost final : public IHost {
    struct State;

public:
    /// 宿主析构后所有已发出的 token 立即失效，回调不得再触达宿主。
    struct DetachToken {
        /// token 是否仍指向活着的宿主。
        [[nodiscard]] bool alive() const noexcept { return !owner.expired(); }

        /// 只有内部持有弱引用；不允许外部复制出强引用。
        std::weak_ptr<State> owner;
    };

    /// 以能力位构造；能力位与 HostForm 无关（两种形态能力协商一致）。
    explicit EmbeddedHost(std::uint8_t capabilities = 0) noexcept;

    /// 析构即 detach：弱 token 全部过期，待执行回调被丢弃。
    ~EmbeddedHost() noexcept override;

    /// 嵌入形态：owns_loop() 恒为 false。
    [[nodiscard]] HostForm form() const noexcept override;

    /// 宿主提供的能力位。
    [[nodiscard]] std::uint8_t capabilities() const noexcept override;

    /// 只登记 tick，不自行驱动；由宿主在合适时机调用 pump_once()。
    void run(std::function<void()> tick) override;

    /// 发给外部持有者的弱 token，用于宿主先销毁时安全退出。
    [[nodiscard]] DetachToken token() const noexcept;

    /// 仅当 token 仍活着才执行 fn（坑 1：宿主先销毁）。
    static void invoke_if_alive(const DetachToken& token, std::function<void()> fn);

    /// 请求被动重绘；不立即绘制，也不启动循环（坑 2）。
    void request_repaint() noexcept;

    /// 取走并重绘标志；返回 true 表示这一轮需要重绘。
    [[nodiscard]] bool consume_repaint() noexcept;

    /// 宿主泵一次：先执行一次待执行 tick，再处理一次重绘标志。
    void pump_once();

    /// 设置键盘焦点；失焦时 IME 坐标不参与路由（坑 3）。
    void set_focused(bool focused) noexcept;

    /// 当前是否持有焦点。
    [[nodiscard]] bool focused() const noexcept;

    /// 设置按键接收器；set_focused(false) 后按键被丢弃而非误投递。
    void set_key_sink(std::function<void(std::string_view)> sink);

    /// 有焦点且已登记 sink 时投递按键，返回是否投递成功。
    bool route_key(std::string_view key);

    /// 设置 IME 参考原点（相对宿主窗口左上角，像素）。
    void set_ime_origin(EmbeddedPoint origin) noexcept;

    /// 设置内容滚动偏移；IME 坐标需先扣掉它（坑 4）。
    void set_content_offset(EmbeddedPoint offset) noexcept;

    /// IME 屏幕坐标 → 内容局部坐标：(point - origin - offset) / dpi。
    [[nodiscard]] EmbeddedPoint ime_to_local(EmbeddedPoint point) const noexcept;

    /// 设置 DPI 缩放；非正值被忽略，避免除零（坑 5）。
    void set_dpi_scale(double scale) noexcept;

    /// 当前 DPI 缩放。
    [[nodiscard]] double dpi_scale() const noexcept;

    /// DPI 变化：更新缩放并请求一次全量被动重绘。
    void on_dpi_changed(double scale) noexcept;

private:
    /// 内部共享状态；析构时弱 token 自然过期。
    struct State {
        /// 能力位。
        std::uint8_t caps = 0;
        /// 待执行的一次 tick。
        std::function<void()> pending;
        /// 重绘脏标记。
        bool repaint = false;
        /// 是否持有键盘焦点。
        bool focused = false;
        /// 按键接收器。
        std::function<void(std::string_view)> key_sink;
        /// IME 参考原点。
        EmbeddedPoint ime_origin{};
        /// 内容滚动偏移。
        EmbeddedPoint content_offset{};
        /// DPI 缩放（恒 > 0）。
        double dpi = 1.0;
    };

    /// 强引用只在宿主自身；外部一律弱 token。
    std::shared_ptr<State> state_;
};

inline EmbeddedHost::EmbeddedHost(std::uint8_t capabilities) noexcept
    : state_(std::make_shared<State>()) {
    state_->caps = capabilities;
}

inline EmbeddedHost::~EmbeddedHost() noexcept = default;

inline HostForm EmbeddedHost::form() const noexcept { return HostForm::Embedded; }

inline std::uint8_t EmbeddedHost::capabilities() const noexcept { return state_->caps; }

inline void EmbeddedHost::run(std::function<void()> tick) { state_->pending = std::move(tick); }

inline EmbeddedHost::DetachToken EmbeddedHost::token() const noexcept {
    return DetachToken{state_};
}

inline void EmbeddedHost::invoke_if_alive(const DetachToken& token, std::function<void()> fn) {
    if (auto state = token.owner.lock()) {
        (void)state;
        if (fn) {
            fn();  // token 有效才调用
        }
    }
}

inline void EmbeddedHost::request_repaint() noexcept { state_->repaint = true; }

inline bool EmbeddedHost::consume_repaint() noexcept {
    const bool dirty = state_->repaint;
    state_->repaint = false;
    return dirty;
}

inline void EmbeddedHost::pump_once() {
    if (state_->pending) {
        auto tick = std::move(state_->pending);
        state_->pending = nullptr;
        tick();  // 一次泵只执行一次 tick
    }
    (void)consume_repaint();  // 一次泵最多处理一次重绘
}

inline void EmbeddedHost::set_focused(bool focused) noexcept { state_->focused = focused; }

inline bool EmbeddedHost::focused() const noexcept { return state_->focused; }

inline void EmbeddedHost::set_key_sink(std::function<void(std::string_view)> sink) {
    state_->key_sink = std::move(sink);
}

inline bool EmbeddedHost::route_key(std::string_view key) {
    if (!state_->focused || !state_->key_sink) {
        return false;
    }
    state_->key_sink(key);
    return true;
}

inline void EmbeddedHost::set_ime_origin(EmbeddedPoint origin) noexcept {
    state_->ime_origin = origin;
}

inline void EmbeddedHost::set_content_offset(EmbeddedPoint offset) noexcept {
    state_->content_offset = offset;
}

inline EmbeddedPoint EmbeddedHost::ime_to_local(EmbeddedPoint point) const noexcept {
    const double dpi = state_->dpi > 0.0 ? state_->dpi : 1.0;
    return EmbeddedPoint{
        (point.x - state_->ime_origin.x - state_->content_offset.x) / dpi,
        (point.y - state_->ime_origin.y - state_->content_offset.y) / dpi,
    };
}

inline void EmbeddedHost::set_dpi_scale(double scale) noexcept {
    if (scale > 0.0) {
        state_->dpi = scale;
    }
}

inline double EmbeddedHost::dpi_scale() const noexcept { return state_->dpi; }

inline void EmbeddedHost::on_dpi_changed(double scale) noexcept {
    set_dpi_scale(scale);  // 非正值由 setter 忽略
    request_repaint();  // DPI 变化必须全量重绘
}

}  // namespace termchart::backend

#endif  // TERMCHART_BACKEND_HOST_EMBEDDED_HPP
