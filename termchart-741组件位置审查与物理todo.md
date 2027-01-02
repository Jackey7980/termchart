# termchart 741 个生成组件 · 位置与重复审查

> v2 修订版 · 审查对象 `tools/gen_components.py` 输出的 741 个头文件（HEAD `6f04837`）
> 只判两件事：**这个文件该不该在这个目录**、**它是不是已经别处有了**。不判实现完整度。

> 本文是**审计**，不是设计。设计在 `termchart-style-motion-linkage-design-v0.3.md`（4,288 行）；
> 这份只回答"741 个已生成的文件该放哪、有没有重复"，给出可逐条执行的改动清单。

## 一句话结论

741 个文件里，**61 个是别处已有的东西的复本**，**138 个放错了目录**，**226 个根本不是组件**，
真正位置和性质都对的只有 **316 个**。其中最有分量的一条是：`S13.7` 这一整节 19 个文件，
是把手写的 `term/`（15 个）和 `protocol/`（7 个）抄了一遍，靠加 `term_` / `protocol_` 前缀绕开撞名。

---

## 本版相对上一版改了什么

上一版（v1）只做了"按目录名推断"，这一版把 741 个文件的 `tier` / `containment` / `capabilities`
全部从落盘文件里抓出来重算，并做了「生成 vs 手写」全库同名比对。改了 9 处：

| # | v1 的说法 | v2 的事实 |
|---|---|---|
| 1 | 删 4 个 | **删 61 个**。v1 没查同名冲突，漏了 57 个 |
| 2 | 降级 203 个 | **降级 226 个**。v1 漏了 `widget/core` 21 个、`widget/binding` 6 个、`app/telemetry` 4 个；`widget/layout` 13 个（8 搬 5 删）、`widget/theme` 5 个（应删不该降级）也判错了 |
| 3 | 完全没提 | **`S13.7` 整节 19 个是 `term/` + `protocol/` 的抄本**，这是全库最大的一处重复 |
| 4 | 完全没提 | **103 处「生成 vs 手写」同名配对**，涉及 81 个生成文件；29 个因此该删，14 个留下但必须改名 |
| 5 | `widget/canvas` 18 个判"留" | 错。里面是 `chart_widget / legend_widget / crosshair_layer`，**图表嵌入件不是画布**，该 `widget/chart/` |
| 6 | `widget/input` 8 个判"留" | 半错。里面是 `prop_editor / screenshot_runner / a11y_audit_panel`，**全是 devtools 工具**，该 `widget/devtools/` |
| 7 | `widget/theme` 22 个整体降级，未提同名 | 5 个（`theme` `theme_dark` `theme_light` `theme_mono` `token`）与手写同名，**是删不是降级** |
| 8 | `widget/media` 里"8 个原子件"但列了 9 个 | 9 个。`badge tag stat progress gauge sparkline skeleton empty_state metric_tile` |
| 9 | 结尾"≈51 个本该是 UI" | 数字是估的，**删掉**。真实值见下方总账 |

还有一条是 v1 差点写错的，本版核实后**撤销**：

> v1 起草时怀疑「`ansi` 53 个全声明 `0x1f`（全部能力）不合理」。查 `backend/host/host.hpp` 后确认
> `CapabilityBit` 只有 5 位（Color/Mouse/Clipboard/Cpr/Timer），`ansi` 作为文本终端占满 5 位合理；
> `tk` 是 `0x17`（无 Cpr，GUI 不需要光标位置回报）、`png` 是 `0x11`（只有 Color+Timer，静态图）、
> `headless` 是 `0x11`、`plugin` 是 `0x00` —— **这套能力位设计是对的，不用改**。

---

## 判定方法（可复现）

```bash
# 1. 生成文件全表：靠文件头第 2 行的生成标记区分生成/手写
grep -l "由 tools/gen_components.py 生成" -r include/termchart --include=*.hpp | wc -l   # 741

# 2. 从落盘文件抓真实契约（不信 GROUPS 表，信文件里写了什么）
grep -h "contract.tier = " include/termchart/**/*.hpp | sort | uniq -c

# 3. 生成 vs 手写同名比对（103 处）
#    手写 = 无生成标记的 .hpp；按 stem 建索引交叉

# 4. 归一化算真模板数：去注释 → 抹类名/命名空间/字符串/能力位 → 折叠空白
#    741 个文件 → 7 种结构
```

---

## 总账

| 判定 | 数量 | 含义 |
|---|---|---|
| **删** | 61 | 别处已有，留着就是两份同源真相 |
| **搬** | 138 | 目录与内容不符，必须换目录（部分同时改 tier） |
| **降级** | 226 | 目录对，但不是 UI 组件，就地改成普通类/struct |
| **留** | 316 | 位置与性质都对 |
| 合计 | 741 | |

### 61 个「删」的构成（与发现 2 的 ①②③ 对齐）

| 口径 | 数 | 明细 |
|---|---|---|
| **① 与手写同名** | 29 | `ansi` 10（capability_probe/clipboard/color_fallback/halfblock/hyperlink/input_parser/mouse_mode/raw_mode/sgr/sixel）· `png` 1 · `form` 2 · `layout` 3 · `media` 2 · `overlay` 1 · `text` 1 · `theme` 5 · `runtime` 3 · `test` 1 |
| **③ 同义不同名** | 24 | `S13.7` 的 18（`term_*` / `protocol_*`）+ `kitty` `iterm2` `render_sgr` `signal_bridge` `scroll_view` `dock_layout` |
| **内部重复** | 8 | `backend/web` 与 `adapter/web` 重叠：portal / virtual_scroll / hydration / deeplink / router / history / canvas_renderer / svg_renderer |
| **合计** | **61** | |

> `backend/adapter/ansi` 的 32 个删 = ① 里的 10 + ③ 里的 22（`S13.7` 19 + `kitty` `iterm2` `signal_bridge`）。
> `S13.2` 出 13 个、`S13.7` 出 19 个，正好 32。

**动手前必做**：741 个文件头第 2 行都写着「禁手改」，生成器的保护是「前 300 字节含该标记才覆盖」。
你要手改哪个，先把那行删掉，否则下次重跑脚本会把你的改动冲掉。

---

## 发现 0 · 741 个文件其实只有 7 种结构

去注释、抹掉类名/命名空间/字符串/能力位、折叠空白之后，741 个文件塌缩成 **7 种**：

| 数量 | 结构 | 代表 |
|---|---|---|
| **288** | widget 壳：Row 容器 + 一个 Text 孩子，tier A | `props` `state` `reconcile` `mount` `slot` `memo` |
| **275** | 端口壳：句柄 + 能力位 + `Unbound/Active/Degraded` 三态 | `surface` `clock` `negotiate` `file_dialog` |
| **77** | Text 内容节点，tier B | `text_block` `wrap_engine` `bidi_engine` |
| **41** | Glyph 内容节点，tier C | `cell_renderer` `json_viewer` `yaml_viewer` |
| **36** | Text + 可聚焦 | `focus_manager` `keyboard_nav` `spacer` |
| **21** | Grid / Column 容器 | `data_table` `table_virtual` `table_tree` |
| **3** | 其余 | `tree_select` `repeatable_group` `matrix_preview` |

所以"看起来有模有样"是真的 —— 每一份都合法、能编译、过五条 `valid_desc`；
"但又好像都一样"也是真的 —— 734 个文件只是换了类名和注册名。

**这不是 bug**：288 个 widget 壳里确实有约 300 个该是这类容器组件。
错的是**清单把算法、协议、运行时也写成了"组件"**，于是 `reconcile` 变成 Row 盒子、`clock` 拿到 `NodeHandle`。
下面五条发现都是这个病根的具体形状。

---

## 发现 1 · `S13.7` 整节是 `term/` 和 `protocol/` 的抄本（19 个）

`GROUPS` 里 `S13.2`（34 个）和 `S13.7`（19 个）**都映射到 `backend/adapter/ansi`**。两节的 names 交集是 0，
但语义一一对应 —— 因为 S13.7 的清单本身就是拿手写模块的名字加的 `term_` / `protocol_` 前缀：

| 手写已有 | S13.7 抄本 | S13.2 那份 |
|---|---|---|
| `term/capability_probe.hpp` | `term_capability_probe` | `capability_probe` |
| `term/clipboard.hpp` | `term_clipboard` | `clipboard` |
| `term/color_fallback.hpp` | `term_color_fallback` | `color_fallback` |
| `term/hyperlink.hpp` | `term_hyperlink` | `hyperlink` |
| `term/mouse_mode.hpp` | `term_mouse_mode` | `mouse_mode` |
| `term/raw_mode.hpp` | `term_raw_mode` | `raw_mode` |
| `term/signal.hpp` | `term_signal` | `signal_bridge` |
| `term/daemon_safe.hpp` | `term_daemon_safe` | — |
| `term/suspend.hpp` | `term_suspend` | — |
| `term/terminal.hpp` | `term_terminal` | — |
| `term/waker.hpp` | `term_waker` | — |
| `protocol/sixel.hpp` | `protocol_sixel` | `sixel` |
| `protocol/kitty_graphics.hpp` | `protocol_kitty_graphics` | `kitty` |
| `protocol/iterm2_inline.hpp` | `protocol_iterm2_inline` | `iterm2` |
| `protocol/detect.hpp` | `protocol_detect` | — |
| `protocol/fallback.hpp` | `protocol_fallback` | — |
| `protocol/protocol.hpp` | `protocol_protocol` | — |
| `raster/halfblock.hpp` | `protocol_halfblock_image` | `halfblock` |
| `render/sgr.hpp` | `render_sgr` | `sgr` |
| `interaction/input_parser.hpp` | — | `input_parser` |

**同一个概念在库里最多出现了 3 份**（手写 + S13.2 + S13.7）。`protocol_protocol.hpp` 这个名字本身就是
撞名绕路留下的疤 —— 它的原型是 `protocol/protocol.hpp`。

`S13.7` 的 19 个因此**整节删掉**；`S13.2` 里那 12 个同义的也删（`kitty`、`iterm2` 删，因为
`protocol/` 已有真实现；`surface`、`title`、`size_probe` 等 21 个留）。

---

## 发现 2 · 103 处「生成 vs 手写」同名配对

全库手写 `.hpp` 815 个（唯一 stem 743），生成 741 个（唯一 stem 714）。
按 stem 交叉得到 **103 处配对，涉及 81 个生成文件**。分四种情况：

### ① 因同名而该删 — 29 个

| 生成文件 | 手写已有 | 说明 |
|---|---|---|
| `backend/adapter/ansi/capability_probe` | `term/capability_probe.hpp` | |
| `backend/adapter/ansi/clipboard` | `term/clipboard.hpp` | OSC 52 已实现 |
| `backend/adapter/ansi/color_fallback` | `term/color_fallback.hpp` | |
| `backend/adapter/ansi/halfblock` | `raster/halfblock.hpp` | |
| `backend/adapter/ansi/hyperlink` | `term/hyperlink.hpp` | OSC 8 已实现 |
| `backend/adapter/ansi/input_parser` | `interaction/input_parser.hpp` | 那边是 385 行真实现 |
| `backend/adapter/ansi/mouse_mode` | `term/mouse_mode.hpp` | |
| `backend/adapter/ansi/raw_mode` | `term/raw_mode.hpp` | 还有 `src/term/raw_mode.cpp` |
| `backend/adapter/ansi/sgr` | `render/sgr.hpp` | |
| `backend/adapter/ansi/sixel` | `protocol/sixel.hpp` | 还有 138 行 `.cpp` |
| `backend/adapter/png/png_encode` | `media/image/png_encode.hpp` | |
| `app/runtime/loop` | `app/loop.hpp` | |
| `app/runtime/worker` | `app/worker.hpp` | |
| `app/runtime/headless` | `app/headless.hpp` | |
| `app/test/test_pilot` | `app/test_pilot.hpp` | 手写那份是 45 行真驾驶舱 |
| `widget/layout/box_model` | `layout/core/box_model.hpp` | |
| `widget/layout/grid` | `layout/grid.hpp` | 另撞 `layout/chart/grid.hpp` |
| `widget/layout/overflow` | `layout/core/overflow.hpp` | |
| `widget/media/data_table` | `widget/data_table.hpp` | |
| `widget/media/log_view` | `widget/log_view.hpp` | |
| `widget/form/select` | `widget/select.hpp` | 另撞 `interaction/select.hpp` |
| `widget/form/text_area` | `widget/text_area.hpp` | |
| `widget/overlay/toast` | `widget/toast.hpp` | |
| `widget/text/grapheme` | `core/grapheme.hpp` | 还撞 `util/grapheme.hpp` —— 已有两份，这是第三份 |
| `widget/theme/theme` | `widget/theme.hpp` | 另撞 `color/theme.hpp` |
| `widget/theme/theme_dark` | `widget/theme_dark.hpp` | 另撞 `color/theme_dark.hpp` |
| `widget/theme/theme_light` | `widget/theme_light.hpp` | 另撞 `color/theme_light.hpp` |
| `widget/theme/theme_mono` | `widget/theme_mono.hpp` | 另撞 `color/theme_mono.hpp` |
| `widget/theme/token` | `widget/style/token.hpp` | |

> `backend/web/router` 也撞 `autoviz/router.hpp`，但它判删是因为与 `adapter/web` 内部重复，
> 名字撞车只是巧合，不计入这 29。

### ② 留下但**必须改名** — 14 个

不改名的话，`#include "termchart/.../key.hpp"` 会静默选错文件，编译还不报错。

| 生成文件 | 手写同名 | 冲突后果 |
|---|---|---|
| `widget/core/key` | `interaction/key.hpp` | **最危险**：一个是列表项 key 标识，一个是 `Key`/`ModMask`/`KeyEvent` |
| `widget/state/store` | `widget/store.hpp` | 状态容器 vs 状态 store |
| `widget/media/sparkline` | `widget/sparkline.hpp` | 另撞 `chart/sparkline.hpp`、`chart/cartesian/sparkline.hpp` |
| `widget/media/progress` | `chart/text/progress.hpp` | |
| `widget/media/gauge` | `chart/polar/gauge.hpp` | 仪表盘组件 vs 极坐标仪表图 |
| `backend/adapter/png/scale` | `scale/scale.hpp` | 光栅缩放 vs 数据比例尺，五层之隔却同名 |
| `backend/adapter/png/colormap` | `color/colormap.hpp` | 调色板量化 vs 颜色表 |
| `backend/host/clipboard` | `term/clipboard.hpp` | 端能力接口 vs OSC 52 实现，建议加 `_port` 后缀 |
| `app/i18n/format` | `util/format.hpp` | |
| `app/command/command` | `scene/command.hpp` | 命令模式 vs 场景 `GroupOp` |
| `app/diag/log` | `scale/log.hpp` | **日志 vs 对数比例尺** |
| `app/diag/metrics` | `layout/metrics.hpp` | 另撞 `media/encoder/gpa/metrics.hpp` |
| `plugin/error` | `core/error.hpp` | 插件错误 vs `ErrorCode` |
| `plugin/registry` | `app/extension/registry.hpp` 等 6 个 | 库里本来就有 6 个 registry，再来一个没前缀的必然误引 |

### ③ 同义不同名（加前缀绕开，删掉即可）— 24 个

`S13.7` 那 18 个（`term_*` / `protocol_*`），加 6 个单独加的：
`kitty`↔`protocol/kitty_graphics.hpp`、`iterm2`↔`protocol/iterm2_inline.hpp`、
`render_sgr`↔`render/sgr.hpp`、`signal_bridge`↔`term/signal.hpp`、
`scroll_view`↔`widget/scroll.hpp`、`dock_layout`↔`widget/dock.hpp`。

### ④ `surface` ×6 这条不算错

`backend/host/surface.hpp` 定义端能力接口，`ansi` / `tk` / `png` / `web` / `headless` 五个 adapter
各实现一份 —— **这是端口层的正当形态，不是重复**。问题是这 6 个都是空壳且彼此没有声明关系。

改法不是删，是给 5 个实现加 `implements: surface` 标记，让"一份接口、五份实现"显式化。
`clipboard`（host/ansi/web）×3 同理。

---

## 发现 3 · `widget/data` 与 `widget/media` 内容与 tier 双错

从落盘文件抓的真实契约：**`widget/data` 22 个全是 `A / layout,paint`，`widget/media` 44 个全是 `C / size`。**

`widget/media/data_table.hpp` 里写着：

```cpp
contract.tier = 'C';
contract.containment = "size";   // 只量尺寸，装不下任何孩子
```

**表格的 containment 是 `size` —— 物理上做不成表格。** 而 `widget/data/tabs.hpp` 拿的是 `C-01 C-11`
容器契约，`tabs` 当容器倒是对的，可它在叫 `data` 的目录下。

真相：**导航件进了 `data`，数据件进了 `media`，连 tier 一起错位。**

| 现目录 | 实际内容 | 该去哪 | tier |
|---|---|---|---|
| `widget/data/*`（22） | tabs / tab_bar / menu / toolbar / sidebar / breadcrumb / nav_rail / pagination / stepper / quick_open / command_bar | `widget/nav/` | A 保持 |
| `widget/media/*`（33 个容器型） | data_table / table_virtual / tree_table / master_detail / json_viewer / cell_renderer / timeline / comparison_view | `widget/data/` | **C → A** |
| `widget/media/*`（9 个原子） | badge / tag / stat / progress / gauge / sparkline / skeleton / empty_state / metric_tile | `widget/atom/` | C 保持（`progress` `gauge` `sparkline` 还要改名） |

**这是"腾笼换鸟"，不用新建目录**：`widget/data` 的 22 个搬去 `widget/nav`，正好把这个目录腾给
`widget/media` 的 33 个容器型 —— 两个目录的名字对调就行。只有 9 个原子件要真新建 `widget/atom/`。

---

## 发现 4 · `widget/canvas` 和 `widget/input` 装的根本不是那个东西

`widget/canvas` 18 个，tier 全 `C/size`，名字是：
`chart_widget, chart_panel, chart_toolbar, chart_export_menu, legend_widget, legend_group,
tooltip_layer, data_probe, crosshair_layer, brush_layer, link_layer, annotation_layer,
selection_sync, axis_editor, dashboard_grid, chart_preset_picker, chart_error_state, chart_loading_state`

**这是"把图表嵌进 UI"的一整套控件，不是画布。** 而且 `chart_panel` / `dashboard_grid` 要装孩子，
`C/size` 又装不了。该搬 `widget/chart/`，容器型改 tier A。

`widget/input` 8 个，tier 全 `B/measure,hit,paint`，名字是：
`catalog, story, matrix_preview, prop_editor, screenshot_runner, interaction_recorder,
a11y_audit_panel, token_inspector`

**这是 devtools 工具集**（属性编辑器、截图运行器、交互录制器、无障碍审计面板、token 检查器），
与 `widget/devtools/` 13 个 inspector 是同一类东西，被拆到两个目录。该合并进 `widget/devtools/`。

---

## 发现 5 · `app/` 159 个里只有 18 个真 UI

`app/*` 11 节 159 个文件，tier **全部** `A / layout,paint`（容器）。实际性质：

| 节 | 数 | 真 UI | 其余是什么 |
|---|---|---|---|
| `app/window` | 16 | 13 | `focus_router` / `layout_persist_hook` / `window_state` 是运行时 |
| `app/doc` | 27 | 2 | `document` / `store` / `persist` / `autosave` / `dirty_tracker` 是文档模型 |
| `app/diag` | 20 | 1 | `log` / `metrics` / `trace` / `profiler_hook` 是采集器 |
| `app/command` | 19 | 2 | `keymap` / `key_chord` 等 5 个该进 `interaction/`，其余 12 个是运行时 |
| `app/test` | 14 | 0 | 测试基础设施 |
| `app/runtime` | 21 | 0 | 循环/调度/actor/mailbox |
| `app/config` `security` `session` `i18n` `telemetry` | 42 | 0 | 配置、策略、存储、国际化、遥测 |
| **合计** | **159** | **18** | 13 + 2 + 1 + 2 |

**`app/command` 那 5 个是你要补的真缺口**：`keymap` / `key_chord` / `chord_timeout` / `keymap_presets` /
`repeat_last` —— 正好是我前面查过的 **`KeyEvent` → `Action` 那个空层**。落点该在
`interaction/keymap.hpp`（与 `key.hpp` 并列），不是 `app/command/` 的 UI 盒子。

---

## 逐节清单

> 只列要动的 425 条；"留"的按节汇总。每条给出改法。


### `backend/adapter/ansi/` — 53 个：删 32 · 搬 0 · 降级 0 · 留 21

S13.2 + S13.7 两节都写进同一目录

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `capability_probe` | 删 | term/capability_probe.hpp 已有 |
| `clipboard` | 删 | term/clipboard.hpp 已有（OSC 52） |
| `color_fallback` | 删 | term/color_fallback.hpp 已有 |
| `halfblock` | 删 | raster/halfblock.hpp 已有 |
| `hyperlink` | 删 | term/hyperlink.hpp 已有（OSC 8） |
| `input_parser` | 删 | interaction/input_parser.hpp 已有（385 行真实现） |
| `iterm2` | 删 | protocol/iterm2_inline.hpp 已有 |
| `kitty` | 删 | protocol/kitty_graphics.hpp 已有 |
| `mouse_mode` | 删 | term/mouse_mode.hpp 已有 |
| `protocol_detect` | 删 | S13.7 抄 protocol/detect.hpp |
| `protocol_fallback` | 删 | S13.7 抄 protocol/fallback.hpp |
| `protocol_halfblock_image` | 删 | S13.7 抄 raster/halfblock.hpp |
| `protocol_iterm2_inline` | 删 | S13.7 抄 protocol/iterm2_inline.hpp |
| `protocol_kitty_graphics` | 删 | S13.7 抄 protocol/kitty_graphics.hpp |
| `protocol_protocol` | 删 | S13.7 抄 protocol/protocol.hpp（名字是撞名绕路留下的疤） |
| `protocol_sixel` | 删 | S13.7 抄 protocol/sixel.hpp |
| `raw_mode` | 删 | term/raw_mode.hpp + src/term/raw_mode.cpp 已有 |
| `render_sgr` | 删 | render/sgr.hpp 已有 |
| `sgr` | 删 | render/sgr.hpp 已有（与 render_sgr 同一概念） |
| `signal_bridge` | 删 | term/signal.hpp 已有 |
| `sixel` | 删 | protocol/sixel.hpp + src/protocol/sixel.cpp 138 行已有 |
| `term_capability_probe` | 删 | S13.7 抄 term/capability_probe.hpp |
| `term_clipboard` | 删 | S13.7 抄 term/clipboard.hpp |
| `term_color_fallback` | 删 | S13.7 抄 term/color_fallback.hpp |
| `term_daemon_safe` | 删 | S13.7 抄 term/daemon_safe.hpp |
| `term_hyperlink` | 删 | S13.7 抄 term/hyperlink.hpp |
| `term_mouse_mode` | 删 | S13.7 抄 term/mouse_mode.hpp |
| `term_raw_mode` | 删 | S13.7 抄 term/raw_mode.hpp |
| `term_signal` | 删 | S13.7 抄 term/signal.hpp |
| `term_suspend` | 删 | S13.7 抄 term/suspend.hpp |
| `term_terminal` | 删 | S13.7 抄 term/terminal.hpp |
| `term_waker` | 删 | S13.7 抄 term/waker.hpp |

### `backend/adapter/web/` — 42 个：删 0 · 搬 0 · 降级 0 · 留 42

42 个浏览器 DOM 适配

### `backend/adapter/tk/` — 38 个：删 0 · 搬 0 · 降级 0 · 留 38

Tk GUI 后端，tk_ 前缀为避撞而加

### `backend/adapter/png/` — 18 个：删 1 · 搬 0 · 降级 0 · 留 17

软件像素光栅化

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `png_encode` | 删 | 与 media/image/png_encode.hpp 同义 |

### `backend/adapter/headless/` — 12 个：删 0 · 搬 0 · 降级 0 · 留 12

无端后端

### `backend/web/` — 75 个：删 8 · 搬 34 · 降级 0 · 留 33

SSR 快照桥 + 混进来的传输协议

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `abort` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `ack` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `backpressure` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `batch` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `canvas_renderer` | 删 | 与 backend/adapter/web 同职责，收敛一份 |
| `channel` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `codec` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `correlation` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `deeplink` | 删 | 与 backend/adapter/web 同职责，收敛一份 |
| `deserialize` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `dispatch` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `envelope` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `error_frame` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `flush` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `framing` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `handshake` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `heartbeat` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `history` | 删 | 与 backend/adapter/web 同职责，收敛一份 |
| `hydration` | 删 | 与 backend/adapter/web 同职责，收敛一份 |
| `inbox` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `message` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `multiplex` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `nack` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `outbox` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `portal` | 删 | 与 backend/adapter/web 同职责，收敛一份 |
| `protocol` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `publish` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `queue` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `reconnect` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `retry` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `route` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `router` | 删 | 与 backend/adapter/web 同职责，收敛一份 |
| `schema` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `serialize` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `session_token` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `stream` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `subscribe` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `svg_renderer` | 删 | 与 backend/adapter/web 同职责，收敛一份 |
| `transport` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `versioned` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |
| `virtual_scroll` | 删 | 与 backend/adapter/web 同职责，收敛一份 |
| `wire_format` | 搬 | 通用传输/消息协议，与 web 无关 → network/ |

### `backend/host/` — 13 个：删 0 · 搬 0 · 降级 3 · 留 10

端能力端口层（六端共用一份）

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `adapter_ansi` | 降级 | 应为注册表一行，不是类 |
| `adapter_headless` | 降级 | 应为注册表一行，不是类 |
| `adapter_tk` | 降级 | 应为注册表一行，不是类 |

### `plugin/` — 18 个：删 0 · 搬 0 · 降级 18 · 留 0

插件宿主

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `api_abi` | 降级 | 宿主/类型擦除运行时，非组件 |
| `conformance` | 降级 | 宿主/类型擦除运行时，非组件 |
| `dependency` | 降级 | 宿主/类型擦除运行时，非组件 |
| `descriptor` | 降级 | 宿主/类型擦除运行时，非组件 |
| `discovery` | 降级 | 宿主/类型擦除运行时，非组件 |
| `error` | 降级 | 宿主/类型擦除运行时，非组件 |
| `extension_point` | 降级 | 宿主/类型擦除运行时，非组件 |
| `hot_reload` | 降级 | 宿主/类型擦除运行时，非组件 |
| `lifecycle` | 降级 | 宿主/类型擦除运行时，非组件 |
| `loader_shared` | 降级 | 宿主/类型擦除运行时，非组件 |
| `loader_static` | 降级 | 宿主/类型擦除运行时，非组件 |
| `permissions` | 降级 | 宿主/类型擦除运行时，非组件 |
| `quarantine` | 降级 | 宿主/类型擦除运行时，非组件 |
| `registry` | 降级 | 宿主/类型擦除运行时，非组件 |
| `sandbox` | 降级 | 宿主/类型擦除运行时，非组件 |
| `signature` | 降级 | 宿主/类型擦除运行时，非组件 |
| `telemetry` | 降级 | 宿主/类型擦除运行时，非组件 |
| `version` | 降级 | 宿主/类型擦除运行时，非组件 |

### `util/polymorph/` — 6 个：删 0 · 搬 0 · 降级 6 · 留 0

类型擦除工具

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `any_props` | 降级 | 宿主/类型擦除运行时，非组件 |
| `component_ref` | 降级 | 宿主/类型擦除运行时，非组件 |
| `dispatch_policy` | 降级 | 宿主/类型擦除运行时，非组件 |
| `interface` | 降级 | 宿主/类型擦除运行时，非组件 |
| `small_any` | 降级 | 宿主/类型擦除运行时，非组件 |
| `vtable` | 降级 | 宿主/类型擦除运行时，非组件 |

### `widget/core/` — 28 个：删 0 · 搬 0 · 降级 21 · 留 7

框架树容器 + React 式运行时

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `animation_driver` | 降级 | React 式运行时概念，不是 UI 节点 |
| `context` | 降级 | React 式运行时概念，不是 UI 节点 |
| `controlled` | 降级 | React 式运行时概念，不是 UI 节点 |
| `devtools_hook` | 降级 | React 式运行时概念，不是 UI 节点 |
| `drag_layer` | 降级 | React 式运行时概念，不是 UI 节点 |
| `drag_source` | 降级 | React 式运行时概念，不是 UI 节点 |
| `drop_target` | 降级 | React 式运行时概念，不是 UI 节点 |
| `gesture` | 降级 | React 式运行时概念，不是 UI 节点 |
| `hotkey_scope` | 降级 | React 式运行时概念，不是 UI 节点 |
| `key` | 降级 | React 式运行时概念，不是 UI 节点 |
| `lifecycle` | 降级 | React 式运行时概念，不是 UI 节点 |
| `memo` | 降级 | React 式运行时概念，不是 UI 节点 |
| `mount` | 降级 | React 式运行时概念，不是 UI 节点 |
| `props` | 降级 | React 式运行时概念，不是 UI 节点 |
| `reconcile` | 降级 | React 式运行时概念，不是 UI 节点 |
| `ref` | 降级 | React 式运行时概念，不是 UI 节点 |
| `size_observer` | 降级 | React 式运行时概念，不是 UI 节点 |
| `slot` | 降级 | React 式运行时概念，不是 UI 节点 |
| `state` | 降级 | React 式运行时概念，不是 UI 节点 |
| `test_id` | 降级 | React 式运行时概念，不是 UI 节点 |
| `visibility_observer` | 降级 | React 式运行时概念，不是 UI 节点 |

### `widget/data/` — 22 个：删 0 · 搬 22 · 降级 0 · 留 0

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `accordion` | 搬 | 内容是导航件 → widget/nav/ |
| `back_forward` | 搬 | 内容是导航件 → widget/nav/ |
| `breadcrumb` | 搬 | 内容是导航件 → widget/nav/ |
| `command_bar` | 搬 | 内容是导航件 → widget/nav/ |
| `filter_bar` | 搬 | 内容是导航件 → widget/nav/ |
| `find_bar` | 搬 | 内容是导航件 → widget/nav/ |
| `link` | 搬 | 内容是导航件 → widget/nav/ |
| `menu` | 搬 | 内容是导航件 → widget/nav/ |
| `menu_bar` | 搬 | 内容是导航件 → widget/nav/ |
| `nav_rail` | 搬 | 内容是导航件 → widget/nav/ |
| `outline` | 搬 | 内容是导航件 → widget/nav/ |
| `pagination` | 搬 | 内容是导航件 → widget/nav/ |
| `quick_open` | 搬 | 内容是导航件 → widget/nav/ |
| `sidebar` | 搬 | 内容是导航件 → widget/nav/ |
| `status_bar` | 搬 | 内容是导航件 → widget/nav/ |
| `stepper` | 搬 | 内容是导航件 → widget/nav/ |
| `tab_bar` | 搬 | 内容是导航件 → widget/nav/ |
| `tab_drag` | 搬 | 内容是导航件 → widget/nav/ |
| `tabs` | 搬 | 内容是导航件 → widget/nav/ |
| `toolbar` | 搬 | 内容是导航件 → widget/nav/ |
| `tree_view` | 搬 | 内容是导航件 → widget/nav/ |
| `workspace_tabs` | 搬 | 内容是导航件 → widget/nav/ |

### `widget/media/` — 44 个：删 2 · 搬 42 · 降级 0 · 留 0

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `badge` | 搬 | 原子件 → widget/atom/（tier C 保持） |
| `card` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `cell_editor` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `cell_renderer` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `column_pin` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `column_reorder` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `column_resize` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `comparison_view` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `csv_viewer` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `data_table` | 删 | 手写 widget/data_table.hpp 已存在 |
| `detail_panel` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `empty_state` | 搬 | 原子件 → widget/atom/（tier C 保持） |
| `gauge` | 搬 | 改名：撞 chart/polar/gauge.hpp |
| `heatmap_matrix` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `hex_viewer` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `json_viewer` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `kpi_board` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `kv_list` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `log_stream` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `log_view` | 删 | 手写 widget/log_view.hpp 已存在 |
| `master_detail` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `media_view` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `metric_tile` | 搬 | 原子件 → widget/atom/（tier C 保持） |
| `progress` | 搬 | 改名：撞 chart/text/progress.hpp |
| `property_grid` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `row_drag` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `skeleton` | 搬 | 原子件 → widget/atom/（tier C 保持） |
| `sparkline` | 搬 | 改名：撞 widget/、chart/、chart/cartesian/ 三处 sparkline |
| `stat` | 搬 | 原子件 → widget/atom/（tier C 保持） |
| `table_aggregate` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `table_editable` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `table_filter_builder` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `table_frozen` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `table_group` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `table_tree` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `table_virtual` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `tag` | 搬 | 原子件 → widget/atom/（tier C 保持） |
| `thumbnail_grid` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `timeline` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `tree_table` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `virtual_grid` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `virtual_list` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `xml_viewer` | 搬 | 数据展示容器 → widget/data/，tier C→A |
| `yaml_viewer` | 搬 | 数据展示容器 → widget/data/，tier C→A |

### `widget/canvas/` — 18 个：删 0 · 搬 18 · 降级 0 · 留 0

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `annotation_layer` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `axis_editor` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `brush_layer` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `chart_error_state` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `chart_export_menu` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `chart_loading_state` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `chart_panel` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `chart_preset_picker` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `chart_toolbar` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `chart_widget` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `crosshair_layer` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `dashboard_grid` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `data_probe` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `legend_group` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `legend_widget` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `link_layer` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `selection_sync` | 搬 | 内容是图表嵌入件 → widget/chart/ |
| `tooltip_layer` | 搬 | 内容是图表嵌入件 → widget/chart/ |

### `widget/input/` — 8 个：删 0 · 搬 8 · 降级 0 · 留 0

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `a11y_audit_panel` | 搬 | 内容是 devtools 工具 → widget/devtools/ |
| `catalog` | 搬 | 内容是 devtools 工具 → widget/devtools/ |
| `interaction_recorder` | 搬 | 内容是 devtools 工具 → widget/devtools/ |
| `matrix_preview` | 搬 | 内容是 devtools 工具 → widget/devtools/ |
| `prop_editor` | 搬 | 内容是 devtools 工具 → widget/devtools/ |
| `screenshot_runner` | 搬 | 内容是 devtools 工具 → widget/devtools/ |
| `story` | 搬 | 内容是 devtools 工具 → widget/devtools/ |
| `token_inspector` | 搬 | 内容是 devtools 工具 → widget/devtools/ |

### `widget/layout/` — 26 个：删 5 · 搬 8 · 降级 0 · 留 13

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `baseline_align` | 搬 | 布局算法 → layout/core/（算法不归 widget） |
| `box_model` | 删 | 与 layout/ 顶层或 widget/ 顶层同名同义 |
| `breakpoint` | 搬 | 布局算法 → layout/core/（算法不归 widget） |
| `constraint` | 搬 | 布局算法 → layout/core/（算法不归 widget） |
| `container_query` | 搬 | 布局算法 → layout/core/（算法不归 widget） |
| `dock_layout` | 删 | 与 layout/ 顶层或 widget/ 顶层同名同义 |
| `flex` | 搬 | 布局算法 → layout/core/（算法不归 widget） |
| `grid` | 删 | 与 layout/ 顶层或 widget/ 顶层同名同义 |
| `intrinsic_size` | 搬 | 布局算法 → layout/core/（算法不归 widget） |
| `layout_cache` | 搬 | 布局算法 → layout/core/（算法不归 widget） |
| `measure` | 搬 | 布局算法 → layout/core/（算法不归 widget） |
| `overflow` | 删 | 与 layout/ 顶层或 widget/ 顶层同名同义 |
| `scroll_view` | 删 | 与 layout/ 顶层或 widget/ 顶层同名同义 |

### `widget/form/` — 44 个：删 2 · 搬 0 · 降级 0 · 留 42

表单控件

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `select` | 删 | 手写 widget/select.hpp 已存在 |
| `text_area` | 删 | 手写 widget/text_area.hpp 已存在 |

### `widget/text/` — 28 个：删 1 · 搬 0 · 降级 0 · 留 27

文本与编辑器

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `grapheme` | 删 | 与 core/grapheme + util/grapheme 重复 |

### `widget/overlay/` — 22 个：删 1 · 搬 0 · 降级 0 · 留 21

浮层

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `toast` | 删 | 手写 widget/toast.hpp 已存在 |

### `widget/a11y/` — 18 个：删 0 · 搬 0 · 降级 16 · 留 2

无障碍

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `a11y_tree_export` | 降级 | 无障碍策略，不是可视控件 |
| `aria` | 降级 | 无障碍策略，不是可视控件 |
| `aria_describedby` | 降级 | 无障碍策略，不是可视控件 |
| `aria_live` | 降级 | 无障碍策略，不是可视控件 |
| `cursor_visibility` | 降级 | 无障碍策略，不是可视控件 |
| `focus_manager` | 降级 | 无障碍策略，不是可视控件 |
| `focus_trap` | 降级 | 无障碍策略，不是可视控件 |
| `forced_colors` | 降级 | 无障碍策略，不是可视控件 |
| `high_contrast` | 降级 | 无障碍策略，不是可视控件 |
| `hit_target` | 降级 | 无障碍策略，不是可视控件 |
| `keyboard_nav` | 降级 | 无障碍策略，不是可视控件 |
| `landmark` | 降级 | 无障碍策略，不是可视控件 |
| `reduced_motion` | 降级 | 无障碍策略，不是可视控件 |
| `roving_tabindex` | 降级 | 无障碍策略，不是可视控件 |
| `screen_reader_bridge` | 降级 | 无障碍策略，不是可视控件 |
| `text_scale` | 降级 | 无障碍策略，不是可视控件 |

### `widget/theme/` — 22 个：删 5 · 搬 1 · 降级 16 · 留 0

设计令牌

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `color_scheme_derive` | 降级 | 设计令牌/标度 = 数据 |
| `contrast_audit` | 降级 | 设计令牌/标度 = 数据 |
| `density` | 降级 | 设计令牌/标度 = 数据 |
| `density_map` | 降级 | 设计令牌/标度 = 数据 |
| `elevation` | 降级 | 设计令牌/标度 = 数据 |
| `icon_set` | 降级 | 设计令牌/标度 = 数据 |
| `motion_curve` | 搬 | 缓动数学 → math/（算法不归 theme） |
| `palette_bridge` | 降级 | 设计令牌/标度 = 数据 |
| `radius_scale` | 降级 | 设计令牌/标度 = 数据 |
| `spacing_scale` | 降级 | 设计令牌/标度 = 数据 |
| `theme` | 删 | 手写 widget/theme*.hpp 已存在 |
| `theme_compose` | 降级 | 设计令牌/标度 = 数据 |
| `theme_dark` | 删 | 手写 widget/theme*.hpp 已存在 |
| `theme_light` | 删 | 手写 widget/theme*.hpp 已存在 |
| `theme_loader` | 降级 | 设计令牌/标度 = 数据 |
| `theme_mono` | 删 | 手写 widget/theme*.hpp 已存在 |
| `theme_snapshot` | 降级 | 设计令牌/标度 = 数据 |
| `theme_variant` | 降级 | 设计令牌/标度 = 数据 |
| `token` | 删 | 手写 widget/theme*.hpp 已存在 |
| `token_inheritance` | 降级 | 设计令牌/标度 = 数据 |
| `token_resolver` | 降级 | 设计令牌/标度 = 数据 |
| `typography_scale` | 降级 | 设计令牌/标度 = 数据 |

### `widget/state/` — 8 个：删 0 · 搬 0 · 降级 8 · 留 0

状态模型

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `atom` | 降级 | 状态模型，非组件；store 改名 |
| `computed` | 降级 | 状态模型，非组件；store 改名 |
| `devtools_hook` | 降级 | 状态模型，非组件；store 改名 |
| `effect` | 降级 | 状态模型，非组件；store 改名 |
| `reducer` | 降级 | 状态模型，非组件；store 改名 |
| `selector` | 降级 | 状态模型，非组件；store 改名 |
| `store` | 降级 | 状态模型，非组件；store 改名 |
| `subscription` | 降级 | 状态模型，非组件；store 改名 |

### `widget/binding/` — 6 个：删 0 · 搬 0 · 降级 6 · 留 0

数据流

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `async_binding` | 降级 | 数据流运行时；目录改名 widget/dataflow |
| `collection_binding` | 降级 | 数据流运行时；目录改名 widget/dataflow |
| `data_binding` | 降级 | 数据流运行时；目录改名 widget/dataflow |
| `format_binding` | 降级 | 数据流运行时；目录改名 widget/dataflow |
| `refresh_policy` | 降级 | 数据流运行时；目录改名 widget/dataflow |
| `validation_binding` | 降级 | 数据流运行时；目录改名 widget/dataflow |

### `widget/devtools/` — 13 个：删 0 · 搬 0 · 降级 0 · 留 13

每模块一个 inspector

### `app/command/` — 19 个：删 0 · 搬 5 · 降级 12 · 留 2

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `action` | 降级 | 命令系统运行时 |
| `alias` | 降级 | 命令系统运行时 |
| `args_schema` | 降级 | 命令系统运行时 |
| `chord_timeout` | 搬 | 按键绑定层 → interaction/keymap.hpp |
| `command` | 降级 | 命令系统运行时 |
| `completion` | 降级 | 命令系统运行时 |
| `guard` | 降级 | 命令系统运行时 |
| `history` | 降级 | 命令系统运行时 |
| `key_chord` | 搬 | 按键绑定层 → interaction/keymap.hpp |
| `keymap` | 搬 | 按键绑定层 → interaction/keymap.hpp |
| `keymap_presets` | 搬 | 按键绑定层 → interaction/keymap.hpp |
| `macro` | 降级 | 命令系统运行时 |
| `repeat_last` | 搬 | 按键绑定层 → interaction/keymap.hpp |
| `scope` | 降级 | 命令系统运行时 |
| `script_runner` | 降级 | 命令系统运行时 |
| `serialization` | 降级 | 命令系统运行时 |
| `undo_stack` | 降级 | 命令系统运行时 |

### `app/config/` — 14 个：删 0 · 搬 0 · 降级 14 · 留 0

配置处理

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `cli_parser` | 降级 | 非 UI |
| `config_diff` | 降级 | 非 UI |
| `config_loader` | 降级 | 非 UI |
| `config_merge` | 降级 | 非 UI |
| `config_migration` | 降级 | 非 UI |
| `config_schema` | 降级 | 非 UI |
| `config_scope` | 降级 | 非 UI |
| `config_validate` | 降级 | 非 UI |
| `config_watch` | 降级 | 非 UI |
| `env_overlay` | 降级 | 非 UI |
| `feature_flag` | 降级 | 非 UI |
| `profile` | 降级 | 非 UI |
| `secrets` | 降级 | 非 UI |
| `usage_gen` | 降级 | 非 UI |

### `app/runtime/` — 21 个：删 3 · 搬 0 · 降级 18 · 留 0

运行时对象

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `actor` | 降级 | 运行时对象 |
| `backpressure` | 降级 | 运行时对象 |
| `cancellation` | 降级 | 运行时对象 |
| `crash_guard` | 降级 | 运行时对象 |
| `frame_budget` | 降级 | 运行时对象 |
| `headless` | 删 | 手写 app/headless.hpp 已存在 |
| `hot_restart` | 降级 | 运行时对象 |
| `idle_task` | 降级 | 运行时对象 |
| `job_queue` | 降级 | 运行时对象 |
| `lifecycle_hooks` | 降级 | 运行时对象 |
| `loop` | 删 | 手写 app/loop.hpp 已存在 |
| `mailbox` | 降级 | 运行时对象 |
| `plugin_host` | 降级 | 运行时对象 |
| `priority_queue` | 降级 | 运行时对象 |
| `promise` | 降级 | 运行时对象 |
| `resource_pool` | 降级 | 运行时对象 |
| `scheduler` | 降级 | 运行时对象 |
| `signal_bridge` | 降级 | 运行时对象 |
| `timer_wheel` | 降级 | 运行时对象 |
| `watchdog` | 降级 | 运行时对象 |
| `worker` | 删 | 手写 app/worker.hpp 已存在 |

### `app/window/` — 16 个：删 0 · 搬 0 · 降级 3 · 留 13

窗口系统

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `focus_router` | 降级 | 窗口状态/路由运行时 |
| `layout_persist_hook` | 降级 | 窗口状态/路由运行时 |
| `window_state` | 降级 | 窗口状态/路由运行时 |

### `app/doc/` — 27 个：删 0 · 搬 0 · 降级 25 · 留 2

文档模型

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `autosave` | 降级 | 文档模型/持久化 |
| `backend_embedded` | 降级 | 文档模型/持久化 |
| `backend_file` | 降级 | 文档模型/持久化 |
| `backend_remote` | 降级 | 文档模型/持久化 |
| `close_guard` | 降级 | 文档模型/持久化 |
| `conflict_resolve` | 降级 | 文档模型/持久化 |
| `dirty_tracker` | 降级 | 文档模型/持久化 |
| `document` | 降级 | 文档模型/持久化 |
| `document_store` | 降级 | 文档模型/持久化 |
| `document_type` | 降级 | 文档模型/持久化 |
| `encoding_detect` | 降级 | 文档模型/持久化 |
| `export_pipeline` | 降级 | 文档模型/持久化 |
| `external_change` | 降级 | 文档模型/持久化 |
| `file_watch` | 降级 | 文档模型/持久化 |
| `format_detect` | 降级 | 文档模型/持久化 |
| `import_pipeline` | 降级 | 文档模型/持久化 |
| `layout_state` | 降级 | 文档模型/持久化 |
| `migration` | 降级 | 文档模型/持久化 |
| `newline_detect` | 降级 | 文档模型/持久化 |
| `persist` | 降级 | 文档模型/持久化 |
| `recents` | 降级 | 文档模型/持久化 |
| `reopen_closed` | 降级 | 文档模型/持久化 |
| `save_pipeline` | 降级 | 文档模型/持久化 |
| `snapshot_history` | 降级 | 文档模型/持久化 |
| `workspace` | 降级 | 文档模型/持久化 |

### `app/diag/` — 20 个：删 0 · 搬 0 · 降级 19 · 留 1

诊断

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `assertion` | 降级 | 诊断采集 |
| `benchmark_harness` | 降级 | 诊断采集 |
| `bug_report` | 降级 | 诊断采集 |
| `dump_writer` | 降级 | 诊断采集 |
| `event_log` | 降级 | 诊断采集 |
| `frame_timeline` | 降级 | 诊断采集 |
| `health_check` | 降级 | 诊断采集 |
| `heap_track` | 降级 | 诊断采集 |
| `layout_stats` | 降级 | 诊断采集 |
| `log` | 降级 | 诊断采集 |
| `log_sink` | 降级 | 诊断采集 |
| `memory_snapshot` | 降级 | 诊断采集 |
| `metrics` | 降级 | 诊断采集 |
| `profiler_hook` | 降级 | 诊断采集 |
| `render_stats` | 降级 | 诊断采集 |
| `replay` | 降级 | 诊断采集 |
| `stack_trace` | 降级 | 诊断采集 |
| `symbol_resolve` | 降级 | 诊断采集 |
| `trace` | 降级 | 诊断采集 |

### `app/i18n/` — 12 个：删 0 · 搬 0 · 降级 12 · 留 0

国际化

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `catalog` | 降级 | 非 UI |
| `collation` | 降级 | 非 UI |
| `fallback_chain` | 降级 | 非 UI |
| `format` | 降级 | 非 UI |
| `i18n_lint` | 降级 | 非 UI |
| `locale` | 降级 | 非 UI |
| `message_extract` | 降级 | 非 UI |
| `plural_rules` | 降级 | 非 UI |
| `pseudo` | 降级 | 非 UI |
| `relative_time` | 降级 | 非 UI |
| `rtl` | 降级 | 非 UI |
| `translator` | 降级 | 非 UI |

### `app/security/` — 6 个：删 0 · 搬 0 · 降级 6 · 留 0

安全策略

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `audit_log` | 降级 | 非 UI |
| `path_guard` | 降级 | 非 UI |
| `permission_prompt` | 降级 | 非 UI |
| `sandbox_policy` | 降级 | 非 UI |
| `secret_redaction` | 降级 | 非 UI |
| `trust_store` | 降级 | 非 UI |

### `app/session/` — 6 个：删 0 · 搬 0 · 降级 6 · 留 0

会话存储

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `crash_session` | 降级 | 非 UI |
| `multi_session` | 降级 | 非 UI |
| `session_catalog` | 降级 | 非 UI |
| `session_restore` | 降级 | 非 UI |
| `session_store` | 降级 | 非 UI |
| `session_sync` | 降级 | 非 UI |

### `app/telemetry/` — 4 个：删 0 · 搬 0 · 降级 4 · 留 0

遥测

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `anonymize` | 降级 | 非 UI |
| `batch` | 降级 | 非 UI |
| `endpoint` | 降级 | 非 UI |
| `opt_in` | 降级 | 非 UI |

### `app/test/` — 14 个：删 1 · 搬 0 · 降级 13 · 留 0

测试基础设施

| 文件 | 判定 | 依据 / 目标 |
|---|---|---|
| `assertion_helpers` | 降级 | 测试基础设施 |
| `coverage_hooks` | 降级 | 测试基础设施 |
| `fake_clock` | 降级 | 测试基础设施 |
| `fixture` | 降级 | 测试基础设施 |
| `fuzz_driver` | 降级 | 测试基础设施 |
| `fuzzy_compare` | 降级 | 测试基础设施 |
| `golden_manager` | 降级 | 测试基础设施 |
| `input_script` | 降级 | 测试基础设施 |
| `matrix_runner` | 降级 | 测试基础设施 |
| `record_replay` | 降级 | 测试基础设施 |
| `region_diff` | 降级 | 测试基础设施 |
| `scenario` | 降级 | 测试基础设施 |
| `snapshot` | 降级 | 测试基础设施 |
| `test_pilot` | 删 | 与手写 app/test_pilot.hpp 重复 |

---

## 修复顺序（按依赖）

1. **先删 61 个**，尤其 `S13.7` 整节 19 个 —— 它们和手写模块同义，留着会让人误以为有实现。
2. **再改名 14 个同名不同义**（`key` / `scale` / `log` / `format` / `error` / `registry` / `store` / `command` …），
   这一步不做，后面 `#include` 会静默选错文件。
3. **再搬 138 个**（`widget/media → widget/data` 那 42 个要同时把 tier 从 `C/size` 改成 `A/layout,paint`，
   否则搬完还是装不下孩子）。
4. **最后降级 226 个**：摘 `NodeHandle`、`WidgetContract`、`descriptions()`，改成普通 class/struct。
   这一步可以按目录整体做，不用逐文件。
5. `surface` 6 份保留，补 `implements: surface` 标记；`clipboard` 3 份同理。

## 附录 · 生成内部跨节同名（21 个名字 / 27 个冗余文件）

`surface`×6、`clipboard`×3、`portal`×3、`history`×2、`catalog`×2、`backpressure`×2、
`signal_bridge`×2、`permission_prompt`×2、`batch`×2、`matrix_runner`×2、`window`×2、
`refresh_policy`×2、`deeplink`×2、`hydration`×2、`measure`×2、`suspense`×2、`virtual_scroll`×2、
`lifecycle`×2、`devtools_hook`×2、`state`×2、`theme`×2

其中 `permission_prompt` 同时出现在 `app/security` 和 `backend/web`，`measure` 同时出现在
`backend/adapter/web` 和 `widget/layout` —— 这两对是**真的应该只有一份**的东西被拆成了两节。

> （注：部分内容由豆包 AI 生成）