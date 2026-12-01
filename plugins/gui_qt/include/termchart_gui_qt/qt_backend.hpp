// qt_backend.hpp —— 原生 Qt 后端（可选插件，默认不编进核心）
//
// 定位：termchart_gui 平行栈的**真实窗口后端**之一（与 gui_win32 并列）。
// 实现策略与 Win32 后端同构：控件/布局/绘制零改动（只面向 TkCanvas 抽象），
// 本后端持一块离屏 termchart::media::image::Bitmap 当画布（复用 BitmapCanvas），QWidget 的
// paintEvent 把位图整块贴进窗口（RGBA → QImage::Format_RGBA8888 直 Compatibility）。
//
// 为什么它是插件而非核心：Qt 是重量级外部依赖（多模块二进制），违背核心
// "零强制依赖、header-only"硬约束。故独立目标、CMake 选项默认 OFF；
// 显式开启但找不到 Qt 时**配置期报错**（fail-loud，不静默跳过）。
//
// 平台隔离：Qt 头只出现在 src/qt_backend.cpp；本公开头不泄漏任何 Qt
// 类型（QApplication/QWidget 全部藏进 PIMPL）。Qt5 / Qt6 均可（cpp 内按
// QT_VERSION 分支）。
//
// 许可边界（重要）：Qt 是 LGPLv3 / GPLv3 / 商业 三重授权，termchart 本体是
// 宽松许可。二者组合同样受约束：
//   - **动态链接** Qt 时，只要随分发物附上 LGPLv3 全文与 Qt 源码获取途径、
//     且不阻止用户替换 Qt 库本身，即可保持本项目的宽松许可（§4 合规）；
//   - **静态链接** Qt 会触发 §4(d) 的「安装信息 / 可重链接」义务，需向用户
//     提供目标文件或等效手段，与本项目定位冲突 —— CMakeLists 已 fail-loud
//     拦截静态 Qt；
//   - **不要**为了省事把本项目改成 GPLv3：那会让所有使用者被传染，且与
//     APACHE-2.0/MIT 的既有声明也不一致。
// 本后端**不 vendoring 任何 Qt 二进制**，一切经 find_package 由使用者自备。
#ifndef TERMCHART_GUI_QT_BACKEND_HPP
#define TERMCHART_GUI_QT_BACKEND_HPP

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#include "termchart_gui/backend_tk/backend.hpp"
#include "termchart_gui/backend_tk/native_surface.hpp"
#include "termchart_gui/backend_tk/tk_window.hpp"

// 前向声明（全局命名空间）：blit() 签名只需 QPainter 这个名字；完整类型由
// src/qt_backend.cpp 与宿主 paintEvent（各自 #include <QPainter>）提供。这里只前向声明、
// 不 #include <QPainter>，避免把 Qt 头强加给所有仅链接本后端的 TU（保持「公开头不泄漏
// Qt 头」的契约）。放在全局命名空间，避免遮蔽真正的 ::QPainter。
class QPainter;

namespace termchart_gui_qt {

class QtBackend final : public termchart_gui::Backend {
public:
    // Impl 定义在 .cpp（PIMPL，持 QApplication/QWidget）。
    struct Impl;

    // width/height 为初始客户区尺寸（像素）；title 为窗口标题。
    QtBackend(std::uint32_t width, std::uint32_t height, std::string title);

    // Take 2：句柄注入。绑定到**用户已创建并拥有**的 QWidget（host.surface 即其指针），
    // 后端不再创建/销毁窗口，只持一块离线画布；宿主在自己的 paintEvent 里调 blit()
    // 把当前帧画进去，并把原生事件 inject_event 回传。host.width/height 为初始尺寸。
    explicit QtBackend(const termchart_gui::NativeSurface& host);

    ~QtBackend() override;
    QtBackend(const QtBackend&) = delete;
    QtBackend& operator=(const QtBackend&) = delete;

    // QApplication / 窗口是否就绪（无显示环境时构造失败）。
    [[nodiscard]] bool valid() const noexcept;

    // 是否处于「外部句柄注入」模式（用户拥有窗口；析构不销毁该窗口）。
    [[nodiscard]] bool is_external() const noexcept;

    // Take 2 用：把当前帧（termchart::media::image::Bitmap）整块画进宿主传入的 QPainter（例如宿主
    // QWidget 的 paintEvent 里）。RGBA 直贴，与 CanvasWidget 同款上屏逻辑。
    void blit(QPainter& painter);

    // Take 2 用：设置设备像素比（高 DPI 屏）。blit 据此把 QImage 标为 dpr，让 Qt 把
    // 物理分辨率位图按逻辑尺寸铺到窗口，避免位图被拉伸发糊；默认 1。
    void set_device_pixel_ratio(double dpr) noexcept;

    // Take 2 用：读取当前设备像素比；默认 1。
    [[nodiscard]] double device_pixel_ratio() const noexcept;

    // Take 2 用：当前帧像素（RGBA），宿主可据此做再合成 / 导出。
    [[nodiscard]] const termchart::media::image::Bitmap& frame() const;

    // Take 2 用：宿主在窗口尺寸变化时调用——重排画布缓冲并投递 Resize 事件。
    void resize(std::uint32_t width, std::uint32_t height);

    // Backend 接口。
    [[nodiscard]] std::unique_ptr<termchart_gui::TkWindow> create_window(
        std::uint32_t w, std::uint32_t h, std::string title) override;
    [[nodiscard]] termchart_gui::TkCanvas& canvas() override;
    [[nodiscard]] bool poll_event(termchart_gui::Event& out) override;
    // Take 2 用：宿主（QWidget 的各类事件处理器）把剥壳后的原生事件注入后端队列，
    // 由应用经 poll_event 抽干并 dispatch_event 到控件树。此前未重写、走了基类 no-op，
    // 导致 Take 2 宿主注入的事件被静默丢弃（交互失效）——现补上。
    void inject_event(termchart_gui::Event e) override;
    void present() override;
    void run_loop(termchart_gui::EventLoop& loop) override;

    // 请求关闭窗口（触发 closeEvent → Quit 事件 + 退出消息循环）。
    void request_close();

    // "尺寸变化时同步重渲染"钩子（与 Win32 同款语义）：resizeEvent 里就地
    // 回调（传新客户区宽高），应用可立刻重排版 + 重绘，避免拖动卡顿。
    void set_render_hook(std::function<void(std::uint32_t, std::uint32_t)> hook);

    // 供应用层主动泵一次 Qt 事件（不依赖 run_loop 的自持循环模式也用得上）。
    void process_events();

    // 显式把 QWidget 显示出来。Qt 不像 Win32/Tk 那样构造即可见，必须 show()
    // 窗口才会弹出；run_loop() 内部也会 show()，二者不冲突（幂等）。
    // 适用「应用自持 process_events 循环」模式（见 qt_demo）。
    void show() noexcept;

    // 每帧回调：run_loop 用 QTimer 周期调用，供应用接入自持事件泵（抽干事件 + 重绘）。
    // 见 qt_demo——把"抽干原生事件并路由到控件树"的逻辑挂在这里，由 exec() 循环驱动。
    void set_frame_callback(std::function<void()> cb) noexcept;

    // 便捷入口：开一个独立的 Qt 窗口把一张位图（例如 SceneRenderer 的产物）显示出来，
    // 阻塞到窗口关闭。供 Python 桥 show_qt 与「只想看一张图」的场景使用；不参与
    // widget_tree 事件循环。
    static void show_bitmap(const termchart::media::image::Bitmap& bitmap, const std::string& title);

private:
    std::unique_ptr<Impl> impl_;
};

}  // namespace termchart_gui_qt

#endif  // TERMCHART_GUI_QT_BACKEND_HPP
