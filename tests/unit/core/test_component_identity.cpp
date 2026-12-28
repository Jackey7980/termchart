// test_component_identity.cpp —— 236 个低层身份组件回归
//
// 守住身份组件（显式类 + 双 CRTP 底座收敛后的 236 个低层组件）：
// 1. 身份底座 ComponentIdentity<C> 纯静态转发零状态；句柄底座 NodeHandleHolder<C>
//    按值持 64 位代际句柄。两个底座分离，都不带虚表、不增额外状态
//    （!is_polymorphic_v<C> 且 sizeof(C) == sizeof(NodeHandle)）。
// 2. 身份函数强类型：registered_name/concept_tag/role 返回 const char*，tier 返回 char；
//    四个值非空、概念标签为 C-NN、tier ∈ {A,B,C}。
// 3. 句柄保持 64 位代际语义：同槽不同代际不相等，raw()/from_raw() 无损往返，
//    reset_transient() 是 noexcept 且不改变句柄（句柄是节点身份，不是瞬态）。
// 4. 限定名（命名空间::登记名）全局唯一；裸名只允许既有跨层端口别名
//    （surface 6 / measure 2 / window 2），新增裸名重复即失败。
// 5. 236 个头单 TU 全部 include 编译通过，一个都不能少、登记名等于文件名。
#include <doctest.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "termchart/core/component_identity.hpp"
#include "termchart/core/node_handle.hpp"
#include "termchart/core/node_handle_holder.hpp"

#include "termchart/app/command/palette.hpp"
#include "termchart/app/command/which_key.hpp"
#include "termchart/app/window/floating_window.hpp"
#include "termchart/app/window/fullscreen.hpp"
#include "termchart/app/window/layout_preset.hpp"
#include "termchart/app/window/overlay_stack.hpp"
#include "termchart/app/window/pane.hpp"
#include "termchart/app/window/pane_drag.hpp"
#include "termchart/app/window/pane_resize.hpp"
#include "termchart/app/window/splitter_tree.hpp"
#include "termchart/app/window/tab_group.hpp"
#include "termchart/app/window/title_bar.hpp"
#include "termchart/app/window/window.hpp"
#include "termchart/app/window/window_manager.hpp"
#include "termchart/app/window/zoom_level.hpp"
#include "termchart/backend/adapter/ansi/alter_screen.hpp"
#include "termchart/backend/adapter/ansi/box_drawing.hpp"
#include "termchart/backend/adapter/ansi/braille_canvas.hpp"
#include "termchart/backend/adapter/ansi/char_frame.hpp"
#include "termchart/backend/adapter/ansi/color_quantize.hpp"
#include "termchart/backend/adapter/ansi/cursor.hpp"
#include "termchart/backend/adapter/ansi/damage_flush.hpp"
#include "termchart/backend/adapter/ansi/double_buffer.hpp"
#include "termchart/backend/adapter/ansi/draw_fill.hpp"
#include "termchart/backend/adapter/ansi/draw_line.hpp"
#include "termchart/backend/adapter/ansi/draw_text.hpp"
#include "termchart/backend/adapter/ansi/focus_report.hpp"
#include "termchart/backend/adapter/ansi/image_fallback.hpp"
#include "termchart/backend/adapter/ansi/keymap_ansi.hpp"
#include "termchart/backend/adapter/ansi/mouse_report.hpp"
#include "termchart/backend/adapter/ansi/paste_bracket.hpp"
#include "termchart/backend/adapter/ansi/refresh_policy.hpp"
#include "termchart/backend/adapter/ansi/resize_handler.hpp"
#include "termchart/backend/adapter/ansi/size_probe.hpp"
#include "termchart/backend/adapter/ansi/surface.hpp"
#include "termchart/backend/adapter/ansi/title.hpp"
#include "termchart/backend/adapter/headless/assert_hooks.hpp"
#include "termchart/backend/adapter/headless/caps_override.hpp"
#include "termchart/backend/adapter/headless/diff_hook.hpp"
#include "termchart/backend/adapter/headless/fake_clock_bridge.hpp"
#include "termchart/backend/adapter/headless/fake_input.hpp"
#include "termchart/backend/adapter/headless/frame_capture.hpp"
#include "termchart/backend/adapter/headless/golden_writer.hpp"
#include "termchart/backend/adapter/headless/locale_fix.hpp"
#include "termchart/backend/adapter/headless/matrix_runner.hpp"
#include "termchart/backend/adapter/headless/report.hpp"
#include "termchart/backend/adapter/headless/seed_fix.hpp"
#include "termchart/backend/adapter/headless/surface.hpp"
#include "termchart/backend/adapter/png/antialias.hpp"
#include "termchart/backend/adapter/png/blend.hpp"
#include "termchart/backend/adapter/png/clip_mask.hpp"
#include "termchart/backend/adapter/png/dither.hpp"
#include "termchart/backend/adapter/png/dpi.hpp"
#include "termchart/backend/adapter/png/font_resolve.hpp"
#include "termchart/backend/adapter/png/gamma.hpp"
#include "termchart/backend/adapter/png/glyph_raster.hpp"
#include "termchart/backend/adapter/png/hinting.hpp"
#include "termchart/backend/adapter/png/line_raster.hpp"
#include "termchart/backend/adapter/png/painter.hpp"
#include "termchart/backend/adapter/png/path_fill.hpp"
#include "termchart/backend/adapter/png/png_colormap.hpp"
#include "termchart/backend/adapter/png/png_scale.hpp"
#include "termchart/backend/adapter/png/snapshot_hook.hpp"
#include "termchart/backend/adapter/png/surface.hpp"
#include "termchart/backend/adapter/png/text_layout.hpp"
#include "termchart/backend/adapter/tk/native_surface.hpp"
#include "termchart/backend/adapter/tk/surface.hpp"
#include "termchart/backend/adapter/tk/tk_canvas.hpp"
#include "termchart/backend/adapter/tk/tk_clipboard.hpp"
#include "termchart/backend/adapter/tk/tk_cursor.hpp"
#include "termchart/backend/adapter/tk/tk_dialog.hpp"
#include "termchart/backend/adapter/tk/tk_dispatch.hpp"
#include "termchart/backend/adapter/tk/tk_dnd.hpp"
#include "termchart/backend/adapter/tk/tk_dpi.hpp"
#include "termchart/backend/adapter/tk/tk_draw.hpp"
#include "termchart/backend/adapter/tk/tk_event_map.hpp"
#include "termchart/backend/adapter/tk/tk_focus.hpp"
#include "termchart/backend/adapter/tk/tk_font.hpp"
#include "termchart/backend/adapter/tk/tk_graphics.hpp"
#include "termchart/backend/adapter/tk/tk_icon.hpp"
#include "termchart/backend/adapter/tk/tk_idle.hpp"
#include "termchart/backend/adapter/tk/tk_image.hpp"
#include "termchart/backend/adapter/tk/tk_ime.hpp"
#include "termchart/backend/adapter/tk/tk_key.hpp"
#include "termchart/backend/adapter/tk/tk_layout.hpp"
#include "termchart/backend/adapter/tk/tk_loop.hpp"
#include "termchart/backend/adapter/tk/tk_measure.hpp"
#include "termchart/backend/adapter/tk/tk_menu.hpp"
#include "termchart/backend/adapter/tk/tk_notify.hpp"
#include "termchart/backend/adapter/tk/tk_pixmap.hpp"
#include "termchart/backend/adapter/tk/tk_pointer.hpp"
#include "termchart/backend/adapter/tk/tk_scrollbar.hpp"
#include "termchart/backend/adapter/tk/tk_session.hpp"
#include "termchart/backend/adapter/tk/tk_shortcut.hpp"
#include "termchart/backend/adapter/tk/tk_style.hpp"
#include "termchart/backend/adapter/tk/tk_text.hpp"
#include "termchart/backend/adapter/tk/tk_theme.hpp"
#include "termchart/backend/adapter/tk/tk_timer.hpp"
#include "termchart/backend/adapter/tk/tk_titlebar.hpp"
#include "termchart/backend/adapter/tk/tk_tray.hpp"
#include "termchart/backend/adapter/tk/tk_wheel.hpp"
#include "termchart/backend/adapter/tk/tk_widget.hpp"
#include "termchart/backend/adapter/tk/window.hpp"
#include "termchart/backend/adapter/web/a11y_inject.hpp"
#include "termchart/backend/adapter/web/animation_frame.hpp"
#include "termchart/backend/adapter/web/aria_map.hpp"
#include "termchart/backend/adapter/web/canvas_paint.hpp"
#include "termchart/backend/adapter/web/clipboard.hpp"
#include "termchart/backend/adapter/web/console_bridge.hpp"
#include "termchart/backend/adapter/web/css_vars.hpp"
#include "termchart/backend/adapter/web/cursor_style.hpp"
#include "termchart/backend/adapter/web/deeplink.hpp"
#include "termchart/backend/adapter/web/dom_patch.hpp"
#include "termchart/backend/adapter/web/drag.hpp"
#include "termchart/backend/adapter/web/drop.hpp"
#include "termchart/backend/adapter/web/error_overlay.hpp"
#include "termchart/backend/adapter/web/export_hooks.hpp"
#include "termchart/backend/adapter/web/focus.hpp"
#include "termchart/backend/adapter/web/font_metrics.hpp"
#include "termchart/backend/adapter/web/grapheme_map.hpp"
#include "termchart/backend/adapter/web/history_sync.hpp"
#include "termchart/backend/adapter/web/hit_test.hpp"
#include "termchart/backend/adapter/web/hydration.hpp"
#include "termchart/backend/adapter/web/idle.hpp"
#include "termchart/backend/adapter/web/ime.hpp"
#include "termchart/backend/adapter/web/intersection.hpp"
#include "termchart/backend/adapter/web/keyboard.hpp"
#include "termchart/backend/adapter/web/measure.hpp"
#include "termchart/backend/adapter/web/perf_marks.hpp"
#include "termchart/backend/adapter/web/pointer.hpp"
#include "termchart/backend/adapter/web/portal.hpp"
#include "termchart/backend/adapter/web/print.hpp"
#include "termchart/backend/adapter/web/resize_observe.hpp"
#include "termchart/backend/adapter/web/router_sync.hpp"
#include "termchart/backend/adapter/web/scroll.hpp"
#include "termchart/backend/adapter/web/selection.hpp"
#include "termchart/backend/adapter/web/surface.hpp"
#include "termchart/backend/adapter/web/suspense.hpp"
#include "termchart/backend/adapter/web/svg_paint.hpp"
#include "termchart/backend/adapter/web/text_wrap.hpp"
#include "termchart/backend/adapter/web/theme_vars.hpp"
#include "termchart/backend/adapter/web/touch.hpp"
#include "termchart/backend/adapter/web/virtual_scroll.hpp"
#include "termchart/backend/adapter/web/visibility.hpp"
#include "termchart/backend/adapter/web/wheel.hpp"
#include "termchart/backend/host/a11y_sink.hpp"
#include "termchart/backend/host/capability.hpp"
#include "termchart/backend/host/clipboard_port.hpp"
#include "termchart/backend/host/clock.hpp"
#include "termchart/backend/host/degrade.hpp"
#include "termchart/backend/host/file_dialog.hpp"
#include "termchart/backend/host/input_source.hpp"
#include "termchart/backend/host/negotiate.hpp"
#include "termchart/backend/host/surface.hpp"
#include "termchart/backend/host/target_matrix.hpp"
#include "termchart/backend/web/animation_scheduler.hpp"
#include "termchart/backend/web/asset_cache.hpp"
#include "termchart/backend/web/clipboard_export.hpp"
#include "termchart/backend/web/clipboard_import.hpp"
#include "termchart/backend/web/crypto.hpp"
#include "termchart/backend/web/csp.hpp"
#include "termchart/backend/web/csrf.hpp"
#include "termchart/backend/web/dom_bridge.hpp"
#include "termchart/backend/web/download_mgr.hpp"
#include "termchart/backend/web/embed_code.hpp"
#include "termchart/backend/web/export.hpp"
#include "termchart/backend/web/html_snapshot.hpp"
#include "termchart/backend/web/incremental.hpp"
#include "termchart/backend/web/json_state.hpp"
#include "termchart/backend/web/layout_measure.hpp"
#include "termchart/backend/web/memory_bridge.hpp"
#include "termchart/backend/web/module_loader.hpp"
#include "termchart/backend/web/offscreen_canvas.hpp"
#include "termchart/backend/web/origin_check.hpp"
#include "termchart/backend/web/pdf_stub.hpp"
#include "termchart/backend/web/permission_prompt.hpp"
#include "termchart/backend/web/png_export.hpp"
#include "termchart/backend/web/runtime.hpp"
#include "termchart/backend/web/sandbox_origin.hpp"
#include "termchart/backend/web/scroll_observer.hpp"
#include "termchart/backend/web/secure_storage.hpp"
#include "termchart/backend/web/security.hpp"
#include "termchart/backend/web/share_link.hpp"
#include "termchart/backend/web/shim.hpp"
#include "termchart/backend/web/storage_quota.hpp"
#include "termchart/backend/web/svg_export.hpp"
#include "termchart/backend/web/trust_policy.hpp"
#include "termchart/backend/web/worker_bridge.hpp"
#include "termchart/interaction/chord_timeout.hpp"
#include "termchart/interaction/key_chord.hpp"
#include "termchart/interaction/keymap.hpp"
#include "termchart/interaction/keymap_presets.hpp"
#include "termchart/interaction/repeat_last.hpp"
#include "termchart/layout/core/baseline_align.hpp"
#include "termchart/layout/core/breakpoint.hpp"
#include "termchart/layout/core/constraint.hpp"
#include "termchart/layout/core/container_query.hpp"
#include "termchart/layout/core/flex.hpp"
#include "termchart/layout/core/intrinsic_size.hpp"
#include "termchart/layout/core/layout_cache.hpp"
#include "termchart/layout/core/measure.hpp"
#include "termchart/math/motion_curve.hpp"
#include "termchart/network/abort.hpp"
#include "termchart/network/ack.hpp"
#include "termchart/network/backpressure.hpp"
#include "termchart/network/batch.hpp"
#include "termchart/network/channel.hpp"
#include "termchart/network/codec.hpp"
#include "termchart/network/correlation.hpp"
#include "termchart/network/deserialize.hpp"
#include "termchart/network/dispatch.hpp"
#include "termchart/network/envelope.hpp"
#include "termchart/network/error_frame.hpp"
#include "termchart/network/flush.hpp"
#include "termchart/network/framing.hpp"
#include "termchart/network/handshake.hpp"
#include "termchart/network/heartbeat.hpp"
#include "termchart/network/inbox.hpp"
#include "termchart/network/message.hpp"
#include "termchart/network/multiplex.hpp"
#include "termchart/network/nack.hpp"
#include "termchart/network/outbox.hpp"
#include "termchart/network/protocol.hpp"
#include "termchart/network/publish.hpp"
#include "termchart/network/queue.hpp"
#include "termchart/network/reconnect.hpp"
#include "termchart/network/retry.hpp"
#include "termchart/network/route.hpp"
#include "termchart/network/schema.hpp"
#include "termchart/network/serialize.hpp"
#include "termchart/network/session_token.hpp"
#include "termchart/network/stream.hpp"
#include "termchart/network/subscribe.hpp"
#include "termchart/network/transport.hpp"
#include "termchart/network/versioned.hpp"
#include "termchart/network/wire_format.hpp"

namespace {

using termchart::NodeHandle;
using termchart::core::ComponentIdentity;
using termchart::core::NodeHandleHolder;

template <class C>
void verify_identity_component(const char* rel) {
    static_assert(std::is_final_v<C>, "身份组件必须 final");
    static_assert(!std::is_polymorphic_v<C>, "身份组件不得带虚函数/虚表");
    static_assert(std::is_base_of_v<ComponentIdentity<C>, C>, "缺身份底座");
    static_assert(std::is_base_of_v<NodeHandleHolder<C>, C>, "缺句柄底座");
    static_assert(std::is_empty_v<ComponentIdentity<C>>, "身份底座不得持状态");
    static_assert(sizeof(ComponentIdentity<C>) == 1, "身份底座不得有额外内存");
    static_assert(sizeof(NodeHandleHolder<C>) == sizeof(NodeHandle), "句柄底座只持句柄");
    static_assert(sizeof(C) == sizeof(NodeHandle), "身份组件零额外状态");

    // 身份函数签名强类型：身份字符串/char tier，不混成整数或字符串对象
    static_assert(std::is_same_v<decltype(C::registered_name()), const char*>);
    static_assert(std::is_same_v<decltype(C::concept_tag()), const char*>);
    static_assert(std::is_same_v<decltype(C::tier()), char>);
    static_assert(std::is_same_v<decltype(C::role()), const char*>);
    static_assert(std::is_same_v<decltype(std::declval<const C&>().handle()), NodeHandle>,
                  "handle() 必须按值返回 64 位代际句柄 NodeHandle，不得降级");
    static_assert(noexcept(std::declval<const C&>().handle()));
    static_assert(noexcept(std::declval<C&>().reset_transient()));

    // 静态身份常量与 CRTP 转发函数同源（函数只写一次，值不丢）
    CHECK(std::string_view(C::registered_name()) == C::kName);
    CHECK(std::string_view(C::concept_tag()) == C::kConcept);
    CHECK(C::tier() == C::kTier);
    CHECK(std::string_view(C::role()) == C::kRole);
    CHECK(std::string_view(ComponentIdentity<C>::registered_name()) == C::registered_name());
    CHECK(std::string_view(ComponentIdentity<C>::concept_tag()) == C::concept_tag());
    CHECK(ComponentIdentity<C>::tier() == C::tier());
    CHECK(std::string_view(ComponentIdentity<C>::role()) == C::role());

    // 登记名 = 文件名（身份值从原文件保留，未因收敛改动）
    const std::string_view name(C::registered_name());
    const std::string_view rel_view(rel);
    const std::size_t slash = rel_view.rfind('/');
    const std::string_view stem =
        slash == std::string_view::npos ? rel_view : rel_view.substr(slash + 1);
    CHECK(!name.empty());
    CHECK(name == stem);

    // 概念标签强类型：空白分隔的 C-NN token 序列，至少一个
    const std::string_view concept_text(C::concept_tag());
    CHECK(!concept_text.empty());
    int tokens = 0;
    std::size_t pos = 0;
    while (pos < concept_text.size()) {
        while (pos < concept_text.size() && concept_text[pos] == ' ') ++pos;
        if (pos >= concept_text.size()) break;
        const std::size_t end = concept_text.find(' ', pos);
        const std::string_view tok = concept_text.substr(
            pos, end == std::string_view::npos ? std::string_view::npos : end - pos);
        REQUIRE(tok.size() == 4);
        CHECK(tok[0] == 'C');
        CHECK(tok[1] == '-');
        const bool d2 = tok[2] >= '0' && tok[2] <= '9';
        const bool d3 = tok[3] >= '0' && tok[3] <= '9';
        CHECK(d2);
        CHECK(d3);
        ++tokens;
        if (end == std::string_view::npos) break;
        pos = end + 1;
    }
    CHECK(tokens >= 1);
    const char tier = C::tier();
    const bool tier_ok = tier == 'A' || tier == 'B' || tier == 'C';
    CHECK(tier_ok);
    CHECK(C::role() != nullptr);
    CHECK(C::role()[0] != '\0');

    // 句柄代际：同槽不同代际不相等，raw 往返无损
    const NodeHandle h{4242, 7};
    C c(h);
    CHECK(c.handle() == h);
    CHECK(c.handle().index == 4242);
    CHECK(c.handle().version == 7);
    CHECK(NodeHandle::from_raw(c.handle().raw()) == h);
    C stale(NodeHandle{4242, 6});
    CHECK(stale.handle() != c.handle());
    // 空句柄也是合法身份句柄（由树根拥有/未挂载），不崩、不等于非空
    C empty(NodeHandle{});
    CHECK_FALSE(empty.handle().valid());
    CHECK(empty.handle() != h);
    // 瞬态复位：可调用、noexcept、不影响句柄身份
    c.reset_transient();
    CHECK(c.handle() == h);
}

}  // namespace

// 236 个低层身份组件全量清单（rel 为头文件相对 include/termchart 的路径，去掉 .hpp）。
#define TERMCHART_EACH_IDENTITY_COMPONENT(X) \
    X(termchart::kit::app::command::PaletteComponent, "termchart::kit::app::command", "app/command/palette") \
    X(termchart::kit::app::command::WhichKeyComponent, "termchart::kit::app::command", "app/command/which_key") \
    X(termchart::kit::app::window::FloatingWindowComponent, "termchart::kit::app::window", "app/window/floating_window") \
    X(termchart::kit::app::window::FullscreenComponent, "termchart::kit::app::window", "app/window/fullscreen") \
    X(termchart::kit::app::window::LayoutPresetComponent, "termchart::kit::app::window", "app/window/layout_preset") \
    X(termchart::kit::app::window::OverlayStackComponent, "termchart::kit::app::window", "app/window/overlay_stack") \
    X(termchart::kit::app::window::PaneComponent, "termchart::kit::app::window", "app/window/pane") \
    X(termchart::kit::app::window::PaneDragComponent, "termchart::kit::app::window", "app/window/pane_drag") \
    X(termchart::kit::app::window::PaneResizeComponent, "termchart::kit::app::window", "app/window/pane_resize") \
    X(termchart::kit::app::window::SplitterTreeComponent, "termchart::kit::app::window", "app/window/splitter_tree") \
    X(termchart::kit::app::window::TabGroupComponent, "termchart::kit::app::window", "app/window/tab_group") \
    X(termchart::kit::app::window::TitleBarComponent, "termchart::kit::app::window", "app/window/title_bar") \
    X(termchart::kit::app::window::WindowComponent, "termchart::kit::app::window", "app/window/window") \
    X(termchart::kit::app::window::WindowManagerComponent, "termchart::kit::app::window", "app/window/window_manager") \
    X(termchart::kit::app::window::ZoomLevelComponent, "termchart::kit::app::window", "app/window/zoom_level") \
    X(termchart::kit::backend::adapter::ansi::AlterScreenComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/alter_screen") \
    X(termchart::kit::backend::adapter::ansi::BoxDrawingComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/box_drawing") \
    X(termchart::kit::backend::adapter::ansi::BrailleCanvasComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/braille_canvas") \
    X(termchart::kit::backend::adapter::ansi::CharFrameComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/char_frame") \
    X(termchart::kit::backend::adapter::ansi::ColorQuantizeComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/color_quantize") \
    X(termchart::kit::backend::adapter::ansi::CursorComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/cursor") \
    X(termchart::kit::backend::adapter::ansi::DamageFlushComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/damage_flush") \
    X(termchart::kit::backend::adapter::ansi::DoubleBufferComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/double_buffer") \
    X(termchart::kit::backend::adapter::ansi::DrawFillComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/draw_fill") \
    X(termchart::kit::backend::adapter::ansi::DrawLineComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/draw_line") \
    X(termchart::kit::backend::adapter::ansi::DrawTextComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/draw_text") \
    X(termchart::kit::backend::adapter::ansi::FocusReportComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/focus_report") \
    X(termchart::kit::backend::adapter::ansi::ImageFallbackComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/image_fallback") \
    X(termchart::kit::backend::adapter::ansi::KeymapAnsiComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/keymap_ansi") \
    X(termchart::kit::backend::adapter::ansi::MouseReportComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/mouse_report") \
    X(termchart::kit::backend::adapter::ansi::PasteBracketComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/paste_bracket") \
    X(termchart::kit::backend::adapter::ansi::RefreshPolicyComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/refresh_policy") \
    X(termchart::kit::backend::adapter::ansi::ResizeHandlerComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/resize_handler") \
    X(termchart::kit::backend::adapter::ansi::SizeProbeComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/size_probe") \
    X(termchart::kit::backend::adapter::ansi::SurfaceComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/surface") \
    X(termchart::kit::backend::adapter::ansi::TitleComponent, "termchart::kit::backend::adapter::ansi", "backend/adapter/ansi/title") \
    X(termchart::kit::backend::adapter::headless::AssertHooksComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/assert_hooks") \
    X(termchart::kit::backend::adapter::headless::CapsOverrideComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/caps_override") \
    X(termchart::kit::backend::adapter::headless::DiffHookComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/diff_hook") \
    X(termchart::kit::backend::adapter::headless::FakeClockBridgeComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/fake_clock_bridge") \
    X(termchart::kit::backend::adapter::headless::FakeInputComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/fake_input") \
    X(termchart::kit::backend::adapter::headless::FrameCaptureComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/frame_capture") \
    X(termchart::kit::backend::adapter::headless::GoldenWriterComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/golden_writer") \
    X(termchart::kit::backend::adapter::headless::LocaleFixComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/locale_fix") \
    X(termchart::kit::backend::adapter::headless::MatrixRunnerComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/matrix_runner") \
    X(termchart::kit::backend::adapter::headless::ReportComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/report") \
    X(termchart::kit::backend::adapter::headless::SeedFixComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/seed_fix") \
    X(termchart::kit::backend::adapter::headless::SurfaceComponent, "termchart::kit::backend::adapter::headless", "backend/adapter/headless/surface") \
    X(termchart::kit::backend::adapter::png::AntialiasComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/antialias") \
    X(termchart::kit::backend::adapter::png::BlendComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/blend") \
    X(termchart::kit::backend::adapter::png::ClipMaskComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/clip_mask") \
    X(termchart::kit::backend::adapter::png::DitherComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/dither") \
    X(termchart::kit::backend::adapter::png::DpiComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/dpi") \
    X(termchart::kit::backend::adapter::png::FontResolveComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/font_resolve") \
    X(termchart::kit::backend::adapter::png::GammaComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/gamma") \
    X(termchart::kit::backend::adapter::png::GlyphRasterComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/glyph_raster") \
    X(termchart::kit::backend::adapter::png::HintingComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/hinting") \
    X(termchart::kit::backend::adapter::png::LineRasterComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/line_raster") \
    X(termchart::kit::backend::adapter::png::PainterComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/painter") \
    X(termchart::kit::backend::adapter::png::PathFillComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/path_fill") \
    X(termchart::kit::backend::adapter::png::PngColormapComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/png_colormap") \
    X(termchart::kit::backend::adapter::png::PngScaleComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/png_scale") \
    X(termchart::kit::backend::adapter::png::SnapshotHookComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/snapshot_hook") \
    X(termchart::kit::backend::adapter::png::SurfaceComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/surface") \
    X(termchart::kit::backend::adapter::png::TextLayoutComponent, "termchart::kit::backend::adapter::png", "backend/adapter/png/text_layout") \
    X(termchart::kit::backend::adapter::tk::NativeSurfaceComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/native_surface") \
    X(termchart::kit::backend::adapter::tk::SurfaceComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/surface") \
    X(termchart::kit::backend::adapter::tk::TkCanvasComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_canvas") \
    X(termchart::kit::backend::adapter::tk::TkClipboardComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_clipboard") \
    X(termchart::kit::backend::adapter::tk::TkCursorComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_cursor") \
    X(termchart::kit::backend::adapter::tk::TkDialogComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_dialog") \
    X(termchart::kit::backend::adapter::tk::TkDispatchComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_dispatch") \
    X(termchart::kit::backend::adapter::tk::TkDndComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_dnd") \
    X(termchart::kit::backend::adapter::tk::TkDpiComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_dpi") \
    X(termchart::kit::backend::adapter::tk::TkDrawComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_draw") \
    X(termchart::kit::backend::adapter::tk::TkEventMapComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_event_map") \
    X(termchart::kit::backend::adapter::tk::TkFocusComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_focus") \
    X(termchart::kit::backend::adapter::tk::TkFontComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_font") \
    X(termchart::kit::backend::adapter::tk::TkGraphicsComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_graphics") \
    X(termchart::kit::backend::adapter::tk::TkIconComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_icon") \
    X(termchart::kit::backend::adapter::tk::TkIdleComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_idle") \
    X(termchart::kit::backend::adapter::tk::TkImageComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_image") \
    X(termchart::kit::backend::adapter::tk::TkImeComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_ime") \
    X(termchart::kit::backend::adapter::tk::TkKeyComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_key") \
    X(termchart::kit::backend::adapter::tk::TkLayoutComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_layout") \
    X(termchart::kit::backend::adapter::tk::TkLoopComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_loop") \
    X(termchart::kit::backend::adapter::tk::TkMeasureComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_measure") \
    X(termchart::kit::backend::adapter::tk::TkMenuComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_menu") \
    X(termchart::kit::backend::adapter::tk::TkNotifyComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_notify") \
    X(termchart::kit::backend::adapter::tk::TkPixmapComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_pixmap") \
    X(termchart::kit::backend::adapter::tk::TkPointerComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_pointer") \
    X(termchart::kit::backend::adapter::tk::TkScrollbarComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_scrollbar") \
    X(termchart::kit::backend::adapter::tk::TkSessionComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_session") \
    X(termchart::kit::backend::adapter::tk::TkShortcutComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_shortcut") \
    X(termchart::kit::backend::adapter::tk::TkStyleComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_style") \
    X(termchart::kit::backend::adapter::tk::TkTextComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_text") \
    X(termchart::kit::backend::adapter::tk::TkThemeComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_theme") \
    X(termchart::kit::backend::adapter::tk::TkTimerComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_timer") \
    X(termchart::kit::backend::adapter::tk::TkTitlebarComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_titlebar") \
    X(termchart::kit::backend::adapter::tk::TkTrayComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_tray") \
    X(termchart::kit::backend::adapter::tk::TkWheelComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_wheel") \
    X(termchart::kit::backend::adapter::tk::TkWidgetComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/tk_widget") \
    X(termchart::kit::backend::adapter::tk::WindowComponent, "termchart::kit::backend::adapter::tk", "backend/adapter/tk/window") \
    X(termchart::kit::backend::adapter::web::A11yInjectComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/a11y_inject") \
    X(termchart::kit::backend::adapter::web::AnimationFrameComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/animation_frame") \
    X(termchart::kit::backend::adapter::web::AriaMapComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/aria_map") \
    X(termchart::kit::backend::adapter::web::CanvasPaintComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/canvas_paint") \
    X(termchart::kit::backend::adapter::web::ClipboardComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/clipboard") \
    X(termchart::kit::backend::adapter::web::ConsoleBridgeComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/console_bridge") \
    X(termchart::kit::backend::adapter::web::CssVarsComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/css_vars") \
    X(termchart::kit::backend::adapter::web::CursorStyleComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/cursor_style") \
    X(termchart::kit::backend::adapter::web::DeeplinkComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/deeplink") \
    X(termchart::kit::backend::adapter::web::DomPatchComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/dom_patch") \
    X(termchart::kit::backend::adapter::web::DragComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/drag") \
    X(termchart::kit::backend::adapter::web::DropComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/drop") \
    X(termchart::kit::backend::adapter::web::ErrorOverlayComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/error_overlay") \
    X(termchart::kit::backend::adapter::web::ExportHooksComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/export_hooks") \
    X(termchart::kit::backend::adapter::web::FocusComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/focus") \
    X(termchart::kit::backend::adapter::web::FontMetricsComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/font_metrics") \
    X(termchart::kit::backend::adapter::web::GraphemeMapComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/grapheme_map") \
    X(termchart::kit::backend::adapter::web::HistorySyncComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/history_sync") \
    X(termchart::kit::backend::adapter::web::HitTestComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/hit_test") \
    X(termchart::kit::backend::adapter::web::HydrationComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/hydration") \
    X(termchart::kit::backend::adapter::web::IdleComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/idle") \
    X(termchart::kit::backend::adapter::web::ImeComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/ime") \
    X(termchart::kit::backend::adapter::web::IntersectionComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/intersection") \
    X(termchart::kit::backend::adapter::web::KeyboardComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/keyboard") \
    X(termchart::kit::backend::adapter::web::MeasureComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/measure") \
    X(termchart::kit::backend::adapter::web::PerfMarksComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/perf_marks") \
    X(termchart::kit::backend::adapter::web::PointerComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/pointer") \
    X(termchart::kit::backend::adapter::web::PortalComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/portal") \
    X(termchart::kit::backend::adapter::web::PrintComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/print") \
    X(termchart::kit::backend::adapter::web::ResizeObserveComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/resize_observe") \
    X(termchart::kit::backend::adapter::web::RouterSyncComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/router_sync") \
    X(termchart::kit::backend::adapter::web::ScrollComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/scroll") \
    X(termchart::kit::backend::adapter::web::SelectionComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/selection") \
    X(termchart::kit::backend::adapter::web::SurfaceComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/surface") \
    X(termchart::kit::backend::adapter::web::SuspenseComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/suspense") \
    X(termchart::kit::backend::adapter::web::SvgPaintComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/svg_paint") \
    X(termchart::kit::backend::adapter::web::TextWrapComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/text_wrap") \
    X(termchart::kit::backend::adapter::web::ThemeVarsComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/theme_vars") \
    X(termchart::kit::backend::adapter::web::TouchComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/touch") \
    X(termchart::kit::backend::adapter::web::VirtualScrollComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/virtual_scroll") \
    X(termchart::kit::backend::adapter::web::VisibilityComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/visibility") \
    X(termchart::kit::backend::adapter::web::WheelComponent, "termchart::kit::backend::adapter::web", "backend/adapter/web/wheel") \
    X(termchart::kit::backend::host::A11ySinkComponent, "termchart::kit::backend::host", "backend/host/a11y_sink") \
    X(termchart::kit::backend::host::CapabilityComponent, "termchart::kit::backend::host", "backend/host/capability") \
    X(termchart::kit::backend::host::ClipboardPortComponent, "termchart::kit::backend::host", "backend/host/clipboard_port") \
    X(termchart::kit::backend::host::ClockComponent, "termchart::kit::backend::host", "backend/host/clock") \
    X(termchart::kit::backend::host::DegradeComponent, "termchart::kit::backend::host", "backend/host/degrade") \
    X(termchart::kit::backend::host::FileDialogComponent, "termchart::kit::backend::host", "backend/host/file_dialog") \
    X(termchart::kit::backend::host::InputSourceComponent, "termchart::kit::backend::host", "backend/host/input_source") \
    X(termchart::kit::backend::host::NegotiateComponent, "termchart::kit::backend::host", "backend/host/negotiate") \
    X(termchart::kit::backend::host::SurfaceComponent, "termchart::kit::backend::host", "backend/host/surface") \
    X(termchart::kit::backend::host::TargetMatrixComponent, "termchart::kit::backend::host", "backend/host/target_matrix") \
    X(termchart::kit::backend::web::AnimationSchedulerComponent, "termchart::kit::backend::web", "backend/web/animation_scheduler") \
    X(termchart::kit::backend::web::AssetCacheComponent, "termchart::kit::backend::web", "backend/web/asset_cache") \
    X(termchart::kit::backend::web::ClipboardExportComponent, "termchart::kit::backend::web", "backend/web/clipboard_export") \
    X(termchart::kit::backend::web::ClipboardImportComponent, "termchart::kit::backend::web", "backend/web/clipboard_import") \
    X(termchart::kit::backend::web::CryptoComponent, "termchart::kit::backend::web", "backend/web/crypto") \
    X(termchart::kit::backend::web::CspComponent, "termchart::kit::backend::web", "backend/web/csp") \
    X(termchart::kit::backend::web::CsrfComponent, "termchart::kit::backend::web", "backend/web/csrf") \
    X(termchart::kit::backend::web::DomBridgeComponent, "termchart::kit::backend::web", "backend/web/dom_bridge") \
    X(termchart::kit::backend::web::DownloadMgrComponent, "termchart::kit::backend::web", "backend/web/download_mgr") \
    X(termchart::kit::backend::web::EmbedCodeComponent, "termchart::kit::backend::web", "backend/web/embed_code") \
    X(termchart::kit::backend::web::ExportComponent, "termchart::kit::backend::web", "backend/web/export") \
    X(termchart::kit::backend::web::HtmlSnapshotComponent, "termchart::kit::backend::web", "backend/web/html_snapshot") \
    X(termchart::kit::backend::web::IncrementalComponent, "termchart::kit::backend::web", "backend/web/incremental") \
    X(termchart::kit::backend::web::JsonStateComponent, "termchart::kit::backend::web", "backend/web/json_state") \
    X(termchart::kit::backend::web::LayoutMeasureComponent, "termchart::kit::backend::web", "backend/web/layout_measure") \
    X(termchart::kit::backend::web::MemoryBridgeComponent, "termchart::kit::backend::web", "backend/web/memory_bridge") \
    X(termchart::kit::backend::web::ModuleLoaderComponent, "termchart::kit::backend::web", "backend/web/module_loader") \
    X(termchart::kit::backend::web::OffscreenCanvasComponent, "termchart::kit::backend::web", "backend/web/offscreen_canvas") \
    X(termchart::kit::backend::web::OriginCheckComponent, "termchart::kit::backend::web", "backend/web/origin_check") \
    X(termchart::kit::backend::web::PdfStubComponent, "termchart::kit::backend::web", "backend/web/pdf_stub") \
    X(termchart::kit::backend::web::PermissionPromptComponent, "termchart::kit::backend::web", "backend/web/permission_prompt") \
    X(termchart::kit::backend::web::PngExportComponent, "termchart::kit::backend::web", "backend/web/png_export") \
    X(termchart::kit::backend::web::RuntimeComponent, "termchart::kit::backend::web", "backend/web/runtime") \
    X(termchart::kit::backend::web::SandboxOriginComponent, "termchart::kit::backend::web", "backend/web/sandbox_origin") \
    X(termchart::kit::backend::web::ScrollObserverComponent, "termchart::kit::backend::web", "backend/web/scroll_observer") \
    X(termchart::kit::backend::web::SecureStorageComponent, "termchart::kit::backend::web", "backend/web/secure_storage") \
    X(termchart::kit::backend::web::SecurityComponent, "termchart::kit::backend::web", "backend/web/security") \
    X(termchart::kit::backend::web::ShareLinkComponent, "termchart::kit::backend::web", "backend/web/share_link") \
    X(termchart::kit::backend::web::ShimComponent, "termchart::kit::backend::web", "backend/web/shim") \
    X(termchart::kit::backend::web::StorageQuotaComponent, "termchart::kit::backend::web", "backend/web/storage_quota") \
    X(termchart::kit::backend::web::SvgExportComponent, "termchart::kit::backend::web", "backend/web/svg_export") \
    X(termchart::kit::backend::web::TrustPolicyComponent, "termchart::kit::backend::web", "backend/web/trust_policy") \
    X(termchart::kit::backend::web::WorkerBridgeComponent, "termchart::kit::backend::web", "backend/web/worker_bridge") \
    X(termchart::kit::interaction::ChordTimeoutComponent, "termchart::kit::interaction", "interaction/chord_timeout") \
    X(termchart::kit::interaction::KeyChordComponent, "termchart::kit::interaction", "interaction/key_chord") \
    X(termchart::kit::interaction::KeymapComponent, "termchart::kit::interaction", "interaction/keymap") \
    X(termchart::kit::interaction::KeymapPresetsComponent, "termchart::kit::interaction", "interaction/keymap_presets") \
    X(termchart::kit::interaction::RepeatLastComponent, "termchart::kit::interaction", "interaction/repeat_last") \
    X(termchart::kit::layout::core::BaselineAlignComponent, "termchart::kit::layout::core", "layout/core/baseline_align") \
    X(termchart::kit::layout::core::BreakpointComponent, "termchart::kit::layout::core", "layout/core/breakpoint") \
    X(termchart::kit::layout::core::ConstraintComponent, "termchart::kit::layout::core", "layout/core/constraint") \
    X(termchart::kit::layout::core::ContainerQueryComponent, "termchart::kit::layout::core", "layout/core/container_query") \
    X(termchart::kit::layout::core::FlexComponent, "termchart::kit::layout::core", "layout/core/flex") \
    X(termchart::kit::layout::core::IntrinsicSizeComponent, "termchart::kit::layout::core", "layout/core/intrinsic_size") \
    X(termchart::kit::layout::core::LayoutCacheComponent, "termchart::kit::layout::core", "layout/core/layout_cache") \
    X(termchart::kit::layout::core::MeasureComponent, "termchart::kit::layout::core", "layout/core/measure") \
    X(termchart::kit::math::MotionCurveComponent, "termchart::kit::math", "math/motion_curve") \
    X(termchart::kit::network::AbortComponent, "termchart::kit::network", "network/abort") \
    X(termchart::kit::network::AckComponent, "termchart::kit::network", "network/ack") \
    X(termchart::kit::network::BackpressureComponent, "termchart::kit::network", "network/backpressure") \
    X(termchart::kit::network::BatchComponent, "termchart::kit::network", "network/batch") \
    X(termchart::kit::network::ChannelComponent, "termchart::kit::network", "network/channel") \
    X(termchart::kit::network::CodecComponent, "termchart::kit::network", "network/codec") \
    X(termchart::kit::network::CorrelationComponent, "termchart::kit::network", "network/correlation") \
    X(termchart::kit::network::DeserializeComponent, "termchart::kit::network", "network/deserialize") \
    X(termchart::kit::network::DispatchComponent, "termchart::kit::network", "network/dispatch") \
    X(termchart::kit::network::EnvelopeComponent, "termchart::kit::network", "network/envelope") \
    X(termchart::kit::network::ErrorFrameComponent, "termchart::kit::network", "network/error_frame") \
    X(termchart::kit::network::FlushComponent, "termchart::kit::network", "network/flush") \
    X(termchart::kit::network::FramingComponent, "termchart::kit::network", "network/framing") \
    X(termchart::kit::network::HandshakeComponent, "termchart::kit::network", "network/handshake") \
    X(termchart::kit::network::HeartbeatComponent, "termchart::kit::network", "network/heartbeat") \
    X(termchart::kit::network::InboxComponent, "termchart::kit::network", "network/inbox") \
    X(termchart::kit::network::MessageComponent, "termchart::kit::network", "network/message") \
    X(termchart::kit::network::MultiplexComponent, "termchart::kit::network", "network/multiplex") \
    X(termchart::kit::network::NackComponent, "termchart::kit::network", "network/nack") \
    X(termchart::kit::network::OutboxComponent, "termchart::kit::network", "network/outbox") \
    X(termchart::kit::network::ProtocolComponent, "termchart::kit::network", "network/protocol") \
    X(termchart::kit::network::PublishComponent, "termchart::kit::network", "network/publish") \
    X(termchart::kit::network::QueueComponent, "termchart::kit::network", "network/queue") \
    X(termchart::kit::network::ReconnectComponent, "termchart::kit::network", "network/reconnect") \
    X(termchart::kit::network::RetryComponent, "termchart::kit::network", "network/retry") \
    X(termchart::kit::network::RouteComponent, "termchart::kit::network", "network/route") \
    X(termchart::kit::network::SchemaComponent, "termchart::kit::network", "network/schema") \
    X(termchart::kit::network::SerializeComponent, "termchart::kit::network", "network/serialize") \
    X(termchart::kit::network::SessionTokenComponent, "termchart::kit::network", "network/session_token") \
    X(termchart::kit::network::StreamComponent, "termchart::kit::network", "network/stream") \
    X(termchart::kit::network::SubscribeComponent, "termchart::kit::network", "network/subscribe") \
    X(termchart::kit::network::TransportComponent, "termchart::kit::network", "network/transport") \
    X(termchart::kit::network::VersionedComponent, "termchart::kit::network", "network/versioned") \
    X(termchart::kit::network::WireFormatComponent, "termchart::kit::network", "network/wire_format")

TEST_CASE("core/component_identity: 236 个低层身份组件身份、句柄代际与瞬态回归") {
    int count = 0;
    std::unordered_set<std::string> qualified;
    std::unordered_map<std::string, int> bare;

#define TERMCHART_IDENTITY_CASE(Type, Ns, Rel)                                  \
    do {                                                                       \
        ++count;                                                                \
        verify_identity_component<Type>(Rel);                                   \
        const std::string qname = std::string(Ns) + "::" + Type::registered_name(); \
        CHECK_MESSAGE(qualified.insert(qname).second, "限定名重复：" << qname); \
        ++bare[Type::registered_name()];                                        \
    } while (false);

    TERMCHART_EACH_IDENTITY_COMPONENT(TERMCHART_IDENTITY_CASE)
#undef TERMCHART_IDENTITY_CASE

    CHECK(count == 236);
    CHECK(qualified.size() == 236);
    // 裸名口径：236 个组件里只有三组既有跨层端口别名（236 - 5 - 1 - 1 = 229 个裸名）
    CHECK(bare.size() == 229);
    CHECK(bare["surface"] == 6);
    CHECK(bare["measure"] == 2);
    CHECK(bare["window"] == 2);
    for (const auto& [name, n] : bare) {
        const bool alias = name == "surface" || name == "measure" || name == "window";
        if (!alias) {
            CHECK_MESSAGE(n == 1, "未登记的裸名重复：" << name << " x" << n);
        }
    }
}
