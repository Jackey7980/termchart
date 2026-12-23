# 组件契约卡（生成物，禁手改）

> 由 `tools/gen_contract_cards.py` 从 `devtools/component_plan.json` 与
> `component_catalog.py` 展开；只含位置审查后留下并手工填实的组件。
> 名单依据 `termchart-741组件位置审查与物理todo.md`：删 61 / 搬 138 /
> 降级 226 / 改名 11 / 留 305。概念与契约从落盘头反读，不另立第二份。

## 汇总

| 口径 | 数量 |
| --- | ---: |
| 填实组件（真实现） | 445 |
| A 档（组合） | 118 |
| B 档（定制测量） | 0 |
| C 档（叶子/端口） | 118 |

### 概念标记分布

| 概念 | 组件数 |
| --- | ---: |
| `C-03` | 13 |
| `C-06` | 1 |
| `C-07` | 7 |
| `C-08` | 207 |
| `C-09` | 110 |
| `C-11` | 17 |
| `C-12` | 13 |

## 填实层级（语义层，不是像素层）

> 组件持有统一壳、产出唯一语义的 Node IR（type/key/flags/role，结构指纹
> 非零），可参与语义树对拍、布局与组合；端口组件带端语义。落笔由
> `backend/adapter/*` 唯一负责，容器节点的 Text 孩子只是结构占位。

## S11.2（8）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `constraint` | `layout/core/constraint.hpp` | `termchart::kit::layout::core` | A | Generic | `C-09` | `constraint` |
| `flex` | `layout/core/flex.hpp` | `termchart::kit::layout::core` | A | Generic | `C-09` | `flex` |
| `measure` | `layout/core/measure.hpp` | `termchart::kit::layout::core` | A | Generic | `C-09` | `measure` |
| `breakpoint` | `layout/core/breakpoint.hpp` | `termchart::kit::layout::core` | A | Generic | `C-09` | `breakpoint` |
| `container_query` | `layout/core/container_query.hpp` | `termchart::kit::layout::core` | A | Generic | `C-09` | `container_query` |
| `intrinsic_size` | `layout/core/intrinsic_size.hpp` | `termchart::kit::layout::core` | A | Generic | `C-09` | `intrinsic_size` |
| `baseline_align` | `layout/core/baseline_align.hpp` | `termchart::kit::layout::core` | A | Generic | `C-09` | `baseline_align` |
| `layout_cache` | `layout/core/layout_cache.hpp` | `termchart::kit::layout::core` | A | Generic | `C-09` | `layout_cache` |

## S11.6（1）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `motion_curve` | `math/motion_curve.hpp` | `termchart::kit::math` | A | Generic | `C-06 C-09` | `motion_curve` |

## S12.2（7）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `keymap` | `interaction/keymap.hpp` | `termchart::kit::interaction` | A | Generic | `C-07` | `keymap` |
| `key_chord` | `interaction/key_chord.hpp` | `termchart::kit::interaction` | A | Generic | `C-07` | `key_chord` |
| `palette` | `app/command/palette.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `palette` |
| `keymap_presets` | `interaction/keymap_presets.hpp` | `termchart::kit::interaction` | A | Generic | `C-07` | `keymap_presets` |
| `chord_timeout` | `interaction/chord_timeout.hpp` | `termchart::kit::interaction` | A | Generic | `C-07` | `chord_timeout` |
| `repeat_last` | `interaction/repeat_last.hpp` | `termchart::kit::interaction` | A | Generic | `C-07` | `repeat_last` |
| `which_key` | `app/command/which_key.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `which_key` |

## S12.4（13）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `window` | `app/window/window.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `window` |
| `window_manager` | `app/window/window_manager.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `window_manager` |
| `pane` | `app/window/pane.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `pane` |
| `overlay_stack` | `app/window/overlay_stack.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `overlay_stack` |
| `splitter_tree` | `app/window/splitter_tree.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `splitter_tree` |
| `tab_group` | `app/window/tab_group.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `tab_group` |
| `floating_window` | `app/window/floating_window.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `floating_window` |
| `fullscreen` | `app/window/fullscreen.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `fullscreen` |
| `zoom_level` | `app/window/zoom_level.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `zoom_level` |
| `pane_resize` | `app/window/pane_resize.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `pane_resize` |
| `pane_drag` | `app/window/pane_drag.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `pane_drag` |
| `layout_preset` | `app/window/layout_preset.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `layout_preset` |
| `title_bar` | `app/window/title_bar.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `title_bar` |

## S13.1（10）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `capability` | `backend/host/capability.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `capability` |
| `surface` | `backend/host/surface.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `surface` |
| `input_source` | `backend/host/input_source.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `input_source` |
| `clock` | `backend/host/clock.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `clock` |
| `clipboard_port` | `backend/host/clipboard_port.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `clipboard_port` |
| `a11y_sink` | `backend/host/a11y_sink.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `a11y_sink` |
| `file_dialog` | `backend/host/file_dialog.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `file_dialog` |
| `negotiate` | `backend/host/negotiate.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `negotiate` |
| `degrade` | `backend/host/degrade.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `degrade` |
| `target_matrix` | `backend/host/target_matrix.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `target_matrix` |

## S13.2（21）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `surface` | `backend/adapter/ansi/surface.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `surface` |
| `char_frame` | `backend/adapter/ansi/char_frame.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `char_frame` |
| `draw_text` | `backend/adapter/ansi/draw_text.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `draw_text` |
| `draw_fill` | `backend/adapter/ansi/draw_fill.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `draw_fill` |
| `draw_line` | `backend/adapter/ansi/draw_line.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `draw_line` |
| `box_drawing` | `backend/adapter/ansi/box_drawing.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `box_drawing` |
| `cursor` | `backend/adapter/ansi/cursor.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `cursor` |
| `color_quantize` | `backend/adapter/ansi/color_quantize.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `color_quantize` |
| `alter_screen` | `backend/adapter/ansi/alter_screen.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `alter_screen` |
| `resize_handler` | `backend/adapter/ansi/resize_handler.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `resize_handler` |
| `size_probe` | `backend/adapter/ansi/size_probe.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `size_probe` |
| `image_fallback` | `backend/adapter/ansi/image_fallback.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `image_fallback` |
| `braille_canvas` | `backend/adapter/ansi/braille_canvas.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `braille_canvas` |
| `refresh_policy` | `backend/adapter/ansi/refresh_policy.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `refresh_policy` |
| `damage_flush` | `backend/adapter/ansi/damage_flush.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `damage_flush` |
| `double_buffer` | `backend/adapter/ansi/double_buffer.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `double_buffer` |
| `keymap_ansi` | `backend/adapter/ansi/keymap_ansi.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `keymap_ansi` |
| `paste_bracket` | `backend/adapter/ansi/paste_bracket.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `paste_bracket` |
| `focus_report` | `backend/adapter/ansi/focus_report.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `focus_report` |
| `mouse_report` | `backend/adapter/ansi/mouse_report.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `mouse_report` |
| `title` | `backend/adapter/ansi/title.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `title` |

## S13.3（38）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `surface` | `backend/adapter/tk/surface.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `surface` |
| `window` | `backend/adapter/tk/window.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `window` |
| `native_surface` | `backend/adapter/tk/native_surface.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `native_surface` |
| `tk_canvas` | `backend/adapter/tk/tk_canvas.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_canvas` |
| `tk_text` | `backend/adapter/tk/tk_text.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_text` |
| `tk_event_map` | `backend/adapter/tk/tk_event_map.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_event_map` |
| `tk_loop` | `backend/adapter/tk/tk_loop.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_loop` |
| `tk_font` | `backend/adapter/tk/tk_font.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_font` |
| `tk_measure` | `backend/adapter/tk/tk_measure.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_measure` |
| `tk_clipboard` | `backend/adapter/tk/tk_clipboard.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_clipboard` |
| `tk_menu` | `backend/adapter/tk/tk_menu.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_menu` |
| `tk_dialog` | `backend/adapter/tk/tk_dialog.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_dialog` |
| `tk_scrollbar` | `backend/adapter/tk/tk_scrollbar.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_scrollbar` |
| `tk_theme` | `backend/adapter/tk/tk_theme.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_theme` |
| `tk_dpi` | `backend/adapter/tk/tk_dpi.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_dpi` |
| `tk_ime` | `backend/adapter/tk/tk_ime.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_ime` |
| `tk_focus` | `backend/adapter/tk/tk_focus.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_focus` |
| `tk_dnd` | `backend/adapter/tk/tk_dnd.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_dnd` |
| `tk_notify` | `backend/adapter/tk/tk_notify.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_notify` |
| `tk_tray` | `backend/adapter/tk/tk_tray.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_tray` |
| `tk_widget` | `backend/adapter/tk/tk_widget.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_widget` |
| `tk_layout` | `backend/adapter/tk/tk_layout.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_layout` |
| `tk_style` | `backend/adapter/tk/tk_style.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_style` |
| `tk_image` | `backend/adapter/tk/tk_image.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_image` |
| `tk_pixmap` | `backend/adapter/tk/tk_pixmap.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_pixmap` |
| `tk_draw` | `backend/adapter/tk/tk_draw.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_draw` |
| `tk_graphics` | `backend/adapter/tk/tk_graphics.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_graphics` |
| `tk_timer` | `backend/adapter/tk/tk_timer.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_timer` |
| `tk_idle` | `backend/adapter/tk/tk_idle.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_idle` |
| `tk_dispatch` | `backend/adapter/tk/tk_dispatch.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_dispatch` |
| `tk_shortcut` | `backend/adapter/tk/tk_shortcut.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_shortcut` |
| `tk_pointer` | `backend/adapter/tk/tk_pointer.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_pointer` |
| `tk_cursor` | `backend/adapter/tk/tk_cursor.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_cursor` |
| `tk_wheel` | `backend/adapter/tk/tk_wheel.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_wheel` |
| `tk_key` | `backend/adapter/tk/tk_key.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_key` |
| `tk_titlebar` | `backend/adapter/tk/tk_titlebar.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_titlebar` |
| `tk_icon` | `backend/adapter/tk/tk_icon.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_icon` |
| `tk_session` | `backend/adapter/tk/tk_session.hpp` | `termchart::kit::backend::adapter::tk` | C | Generic | `C-08 C-09` | `tk_session` |

## S13.4（42）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `surface` | `backend/adapter/web/surface.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `surface` |
| `dom_patch` | `backend/adapter/web/dom_patch.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `dom_patch` |
| `canvas_paint` | `backend/adapter/web/canvas_paint.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `canvas_paint` |
| `svg_paint` | `backend/adapter/web/svg_paint.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `svg_paint` |
| `measure` | `backend/adapter/web/measure.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `measure` |
| `font_metrics` | `backend/adapter/web/font_metrics.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `font_metrics` |
| `focus` | `backend/adapter/web/focus.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `focus` |
| `ime` | `backend/adapter/web/ime.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `ime` |
| `clipboard` | `backend/adapter/web/clipboard.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `clipboard` |
| `selection` | `backend/adapter/web/selection.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `selection` |
| `scroll` | `backend/adapter/web/scroll.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `scroll` |
| `pointer` | `backend/adapter/web/pointer.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `pointer` |
| `wheel` | `backend/adapter/web/wheel.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `wheel` |
| `touch` | `backend/adapter/web/touch.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `touch` |
| `drag` | `backend/adapter/web/drag.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `drag` |
| `drop` | `backend/adapter/web/drop.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `drop` |
| `keyboard` | `backend/adapter/web/keyboard.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `keyboard` |
| `a11y_inject` | `backend/adapter/web/a11y_inject.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `a11y_inject` |
| `aria_map` | `backend/adapter/web/aria_map.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `aria_map` |
| `portal` | `backend/adapter/web/portal.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `portal` |
| `router_sync` | `backend/adapter/web/router_sync.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `router_sync` |
| `history_sync` | `backend/adapter/web/history_sync.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `history_sync` |
| `deeplink` | `backend/adapter/web/deeplink.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `deeplink` |
| `hydration` | `backend/adapter/web/hydration.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `hydration` |
| `suspense` | `backend/adapter/web/suspense.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `suspense` |
| `virtual_scroll` | `backend/adapter/web/virtual_scroll.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `virtual_scroll` |
| `resize_observe` | `backend/adapter/web/resize_observe.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `resize_observe` |
| `intersection` | `backend/adapter/web/intersection.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `intersection` |
| `animation_frame` | `backend/adapter/web/animation_frame.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `animation_frame` |
| `idle` | `backend/adapter/web/idle.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `idle` |
| `visibility` | `backend/adapter/web/visibility.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `visibility` |
| `theme_vars` | `backend/adapter/web/theme_vars.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `theme_vars` |
| `css_vars` | `backend/adapter/web/css_vars.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `css_vars` |
| `text_wrap` | `backend/adapter/web/text_wrap.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `text_wrap` |
| `grapheme_map` | `backend/adapter/web/grapheme_map.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `grapheme_map` |
| `hit_test` | `backend/adapter/web/hit_test.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `hit_test` |
| `cursor_style` | `backend/adapter/web/cursor_style.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `cursor_style` |
| `print` | `backend/adapter/web/print.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `print` |
| `export_hooks` | `backend/adapter/web/export_hooks.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `export_hooks` |
| `error_overlay` | `backend/adapter/web/error_overlay.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `error_overlay` |
| `console_bridge` | `backend/adapter/web/console_bridge.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `console_bridge` |
| `perf_marks` | `backend/adapter/web/perf_marks.hpp` | `termchart::kit::backend::adapter::web` | C | Generic | `C-08 C-09` | `perf_marks` |

## S13.5（17）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `surface` | `backend/adapter/png/surface.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `surface` |
| `painter` | `backend/adapter/png/painter.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `painter` |
| `glyph_raster` | `backend/adapter/png/glyph_raster.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `glyph_raster` |
| `antialias` | `backend/adapter/png/antialias.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `antialias` |
| `blend` | `backend/adapter/png/blend.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `blend` |
| `dither` | `backend/adapter/png/dither.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `dither` |
| `png_colormap` | `backend/adapter/png/png_colormap.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `png_colormap` |
| `text_layout` | `backend/adapter/png/text_layout.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `text_layout` |
| `line_raster` | `backend/adapter/png/line_raster.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `line_raster` |
| `path_fill` | `backend/adapter/png/path_fill.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `path_fill` |
| `clip_mask` | `backend/adapter/png/clip_mask.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `clip_mask` |
| `dpi` | `backend/adapter/png/dpi.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `dpi` |
| `png_scale` | `backend/adapter/png/png_scale.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `png_scale` |
| `snapshot_hook` | `backend/adapter/png/snapshot_hook.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `snapshot_hook` |
| `font_resolve` | `backend/adapter/png/font_resolve.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `font_resolve` |
| `hinting` | `backend/adapter/png/hinting.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `hinting` |
| `gamma` | `backend/adapter/png/gamma.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `gamma` |

## S13.6（12）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `surface` | `backend/adapter/headless/surface.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `surface` |
| `frame_capture` | `backend/adapter/headless/frame_capture.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `frame_capture` |
| `assert_hooks` | `backend/adapter/headless/assert_hooks.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `assert_hooks` |
| `golden_writer` | `backend/adapter/headless/golden_writer.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `golden_writer` |
| `matrix_runner` | `backend/adapter/headless/matrix_runner.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `matrix_runner` |
| `fake_input` | `backend/adapter/headless/fake_input.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `fake_input` |
| `fake_clock_bridge` | `backend/adapter/headless/fake_clock_bridge.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `fake_clock_bridge` |
| `diff_hook` | `backend/adapter/headless/diff_hook.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `diff_hook` |
| `report` | `backend/adapter/headless/report.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `report` |
| `caps_override` | `backend/adapter/headless/caps_override.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `caps_override` |
| `locale_fix` | `backend/adapter/headless/locale_fix.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `locale_fix` |
| `seed_fix` | `backend/adapter/headless/seed_fix.hpp` | `termchart::kit::backend::adapter::headless` | A | Generic | `C-08` | `seed_fix` |

## S13.8（67）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `transport` | `network/transport.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `transport` |
| `stream` | `network/stream.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `stream` |
| `framing` | `network/framing.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `framing` |
| `reconnect` | `network/reconnect.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `reconnect` |
| `heartbeat` | `network/heartbeat.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `heartbeat` |
| `backpressure` | `network/backpressure.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `backpressure` |
| `flush` | `network/flush.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `flush` |
| `retry` | `network/retry.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `retry` |
| `outbox` | `network/outbox.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `outbox` |
| `inbox` | `network/inbox.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `inbox` |
| `queue` | `network/queue.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `queue` |
| `batch` | `network/batch.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `batch` |
| `multiplex` | `network/multiplex.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `multiplex` |
| `abort` | `network/abort.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `abort` |
| `protocol` | `network/protocol.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `protocol` |
| `message` | `network/message.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `message` |
| `envelope` | `network/envelope.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `envelope` |
| `serialize` | `network/serialize.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `serialize` |
| `deserialize` | `network/deserialize.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `deserialize` |
| `codec` | `network/codec.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `codec` |
| `versioned` | `network/versioned.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `versioned` |
| `schema` | `network/schema.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `schema` |
| `handshake` | `network/handshake.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `handshake` |
| `session_token` | `network/session_token.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `session_token` |
| `correlation` | `network/correlation.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `correlation` |
| `ack` | `network/ack.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `ack` |
| `nack` | `network/nack.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `nack` |
| `subscribe` | `network/subscribe.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `subscribe` |
| `publish` | `network/publish.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `publish` |
| `channel` | `network/channel.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `channel` |
| `route` | `network/route.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `route` |
| `dispatch` | `network/dispatch.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `dispatch` |
| `error_frame` | `network/error_frame.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `error_frame` |
| `wire_format` | `network/wire_format.hpp` | `termchart::kit::network` | A | Generic | `C-08` | `wire_format` |
| `runtime` | `backend/web/runtime.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `runtime` |
| `dom_bridge` | `backend/web/dom_bridge.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `dom_bridge` |
| `incremental` | `backend/web/incremental.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `incremental` |
| `layout_measure` | `backend/web/layout_measure.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `layout_measure` |
| `scroll_observer` | `backend/web/scroll_observer.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `scroll_observer` |
| `animation_scheduler` | `backend/web/animation_scheduler.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `animation_scheduler` |
| `worker_bridge` | `backend/web/worker_bridge.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `worker_bridge` |
| `offscreen_canvas` | `backend/web/offscreen_canvas.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `offscreen_canvas` |
| `export` | `backend/web/export.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `export` |
| `html_snapshot` | `backend/web/html_snapshot.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `html_snapshot` |
| `svg_export` | `backend/web/svg_export.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `svg_export` |
| `png_export` | `backend/web/png_export.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `png_export` |
| `pdf_stub` | `backend/web/pdf_stub.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `pdf_stub` |
| `json_state` | `backend/web/json_state.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `json_state` |
| `clipboard_export` | `backend/web/clipboard_export.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `clipboard_export` |
| `clipboard_import` | `backend/web/clipboard_import.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `clipboard_import` |
| `share_link` | `backend/web/share_link.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `share_link` |
| `embed_code` | `backend/web/embed_code.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `embed_code` |
| `download_mgr` | `backend/web/download_mgr.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `download_mgr` |
| `asset_cache` | `backend/web/asset_cache.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `asset_cache` |
| `security` | `backend/web/security.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `security` |
| `csp` | `backend/web/csp.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `csp` |
| `sandbox_origin` | `backend/web/sandbox_origin.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `sandbox_origin` |
| `csrf` | `backend/web/csrf.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `csrf` |
| `trust_policy` | `backend/web/trust_policy.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `trust_policy` |
| `permission_prompt` | `backend/web/permission_prompt.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `permission_prompt` |
| `storage_quota` | `backend/web/storage_quota.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `storage_quota` |
| `secure_storage` | `backend/web/secure_storage.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `secure_storage` |
| `origin_check` | `backend/web/origin_check.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `origin_check` |
| `crypto` | `backend/web/crypto.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `crypto` |
| `module_loader` | `backend/web/module_loader.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `module_loader` |
| `memory_bridge` | `backend/web/memory_bridge.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `memory_bridge` |
| `shim` | `backend/web/shim.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `shim` |
