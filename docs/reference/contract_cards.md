# 组件契约卡（生成物，禁手改）

> 由 `tools/gen_contract_cards.py` 从 `devtools/catalog/*.json` 与
> `tools/gen_components.py::GROUPS` 展开；名单、tier、role、containment、
> concept 标记均来自唯一真源。新增组件只改清单后重跑生成器，不手改本表。
> 跨端语义对拍只比本表的注册名/概念标记与布局矩形，不比字符或像素。

## 汇总

| 口径 | 数量 |
| --- | ---: |
| 登记分组 | 35 |
| 生成组件头 | 741 |
| A 档（纯组合） | 448 |
| B 档（定制测量） | 80 |
| C 档（叶子/端口） | 213 |

### 概念标记分布

| 概念 | 组件数 |
| --- | ---: |
| `C-01` | 94 |
| `C-02` | 78 |
| `C-03` | 74 |
| `C-06` | 22 |
| `C-07` | 78 |
| `C-08` | 257 |
| `C-09` | 181 |
| `C-10` | 28 |
| `C-11` | 175 |
| `C-12` | 191 |

### 角色分布

| 角色 | 组件数 |
| --- | ---: |
| `Button` | 44 |
| `Generic` | 661 |
| `TextBox` | 36 |

## 填实层级（语义层，不是像素层）

> 本表登记的组件在 IR 里已有身份：`NodeDesc` 带 type / key / flags / role，
> 结构指纹非零，可参与语义树对拍、布局与组合；端口组件带能力位、降级路径与
> `Unbound → Active → Degraded` 生命周期。它们**不产出字符或像素**——落笔
> 由 `backend/adapter/*` 唯一负责，容器节点的 `Text` 孩子只是结构占位，
> 不是真实图表内容。从「能站住」到「能住人」还差绘制实现那一层。

## S11.1 · `widget/core`（28）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `props` | `widget/core/props.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `props` |
| `state` | `widget/core/state.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `state` |
| `context` | `widget/core/context.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `context` |
| `key` | `widget/core/key.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `key` |
| `reconcile` | `widget/core/reconcile.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `reconcile` |
| `mount` | `widget/core/mount.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `mount` |
| `lifecycle` | `widget/core/lifecycle.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `lifecycle` |
| `slot` | `widget/core/slot.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `slot` |
| `memo` | `widget/core/memo.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `memo` |
| `error_boundary` | `widget/core/error_boundary.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `error_boundary` |
| `portal` | `widget/core/portal.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `portal` |
| `fragment` | `widget/core/fragment.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `fragment` |
| `suspense` | `widget/core/suspense.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `suspense` |
| `lazy` | `widget/core/lazy.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `lazy` |
| `transition` | `widget/core/transition.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `transition` |
| `animation_driver` | `widget/core/animation_driver.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `animation_driver` |
| `gesture` | `widget/core/gesture.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `gesture` |
| `drag_source` | `widget/core/drag_source.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `drag_source` |
| `drop_target` | `widget/core/drop_target.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `drop_target` |
| `drag_layer` | `widget/core/drag_layer.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `drag_layer` |
| `size_observer` | `widget/core/size_observer.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `size_observer` |
| `visibility_observer` | `widget/core/visibility_observer.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `visibility_observer` |
| `ref` | `widget/core/ref.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `ref` |
| `controlled` | `widget/core/controlled.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `controlled` |
| `hotkey_scope` | `widget/core/hotkey_scope.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `hotkey_scope` |
| `test_id` | `widget/core/test_id.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `test_id` |
| `devtools_hook` | `widget/core/devtools_hook.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `devtools_hook` |
| `composition` | `widget/core/composition.hpp` | `termchart::kit::widget::core` | A | Generic | `C-01 C-03 C-12` | `composition` |

## S11.10 · `widget/data`（22）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `tabs` | `widget/data/tabs.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `tabs` |
| `tab_bar` | `widget/data/tab_bar.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `tab_bar` |
| `tab_drag` | `widget/data/tab_drag.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `tab_drag` |
| `workspace_tabs` | `widget/data/workspace_tabs.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `workspace_tabs` |
| `breadcrumb` | `widget/data/breadcrumb.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `breadcrumb` |
| `accordion` | `widget/data/accordion.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `accordion` |
| `tree_view` | `widget/data/tree_view.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `tree_view` |
| `outline` | `widget/data/outline.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `outline` |
| `menu_bar` | `widget/data/menu_bar.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `menu_bar` |
| `menu` | `widget/data/menu.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `menu` |
| `toolbar` | `widget/data/toolbar.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `toolbar` |
| `status_bar` | `widget/data/status_bar.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `status_bar` |
| `sidebar` | `widget/data/sidebar.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `sidebar` |
| `nav_rail` | `widget/data/nav_rail.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `nav_rail` |
| `pagination` | `widget/data/pagination.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `pagination` |
| `stepper` | `widget/data/stepper.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `stepper` |
| `link` | `widget/data/link.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `link` |
| `back_forward` | `widget/data/back_forward.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `back_forward` |
| `quick_open` | `widget/data/quick_open.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `quick_open` |
| `find_bar` | `widget/data/find_bar.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `find_bar` |
| `filter_bar` | `widget/data/filter_bar.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `filter_bar` |
| `command_bar` | `widget/data/command_bar.hpp` | `termchart::kit::widget::data` | A | Generic | `C-01 C-11` | `command_bar` |

## S11.11 · `widget/media`（44）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `data_table` | `widget/media/data_table.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `data_table` |
| `table_virtual` | `widget/media/table_virtual.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `table_virtual` |
| `table_frozen` | `widget/media/table_frozen.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `table_frozen` |
| `table_tree` | `widget/media/table_tree.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `table_tree` |
| `table_editable` | `widget/media/table_editable.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `table_editable` |
| `table_group` | `widget/media/table_group.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `table_group` |
| `table_aggregate` | `widget/media/table_aggregate.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `table_aggregate` |
| `table_filter_builder` | `widget/media/table_filter_builder.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `table_filter_builder` |
| `column_resize` | `widget/media/column_resize.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `column_resize` |
| `column_reorder` | `widget/media/column_reorder.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `column_reorder` |
| `column_pin` | `widget/media/column_pin.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `column_pin` |
| `row_drag` | `widget/media/row_drag.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `row_drag` |
| `cell_renderer` | `widget/media/cell_renderer.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `cell_renderer` |
| `cell_editor` | `widget/media/cell_editor.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `cell_editor` |
| `virtual_list` | `widget/media/virtual_list.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `virtual_list` |
| `virtual_grid` | `widget/media/virtual_grid.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `virtual_grid` |
| `kv_list` | `widget/media/kv_list.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `kv_list` |
| `tree_table` | `widget/media/tree_table.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `tree_table` |
| `master_detail` | `widget/media/master_detail.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `master_detail` |
| `detail_panel` | `widget/media/detail_panel.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `detail_panel` |
| `property_grid` | `widget/media/property_grid.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `property_grid` |
| `json_viewer` | `widget/media/json_viewer.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `json_viewer` |
| `yaml_viewer` | `widget/media/yaml_viewer.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `yaml_viewer` |
| `xml_viewer` | `widget/media/xml_viewer.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `xml_viewer` |
| `csv_viewer` | `widget/media/csv_viewer.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `csv_viewer` |
| `hex_viewer` | `widget/media/hex_viewer.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `hex_viewer` |
| `log_stream` | `widget/media/log_stream.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `log_stream` |
| `log_view` | `widget/media/log_view.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `log_view` |
| `badge` | `widget/media/badge.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `badge` |
| `tag` | `widget/media/tag.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `tag` |
| `card` | `widget/media/card.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `card` |
| `metric_tile` | `widget/media/metric_tile.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `metric_tile` |
| `kpi_board` | `widget/media/kpi_board.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `kpi_board` |
| `stat` | `widget/media/stat.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `stat` |
| `timeline` | `widget/media/timeline.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `timeline` |
| `empty_state` | `widget/media/empty_state.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `empty_state` |
| `skeleton` | `widget/media/skeleton.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `skeleton` |
| `progress` | `widget/media/progress.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `progress` |
| `gauge` | `widget/media/gauge.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `gauge` |
| `heatmap_matrix` | `widget/media/heatmap_matrix.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `heatmap_matrix` |
| `sparkline` | `widget/media/sparkline.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `sparkline` |
| `media_view` | `widget/media/media_view.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `media_view` |
| `thumbnail_grid` | `widget/media/thumbnail_grid.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `thumbnail_grid` |
| `comparison_view` | `widget/media/comparison_view.hpp` | `termchart::kit::widget::media` | C | Generic | `C-11` | `comparison_view` |

## S11.12 · `widget/canvas`（18）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `chart_widget` | `widget/canvas/chart_widget.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `chart_widget` |
| `chart_panel` | `widget/canvas/chart_panel.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `chart_panel` |
| `chart_toolbar` | `widget/canvas/chart_toolbar.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `chart_toolbar` |
| `chart_export_menu` | `widget/canvas/chart_export_menu.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `chart_export_menu` |
| `legend_widget` | `widget/canvas/legend_widget.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `legend_widget` |
| `legend_group` | `widget/canvas/legend_group.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `legend_group` |
| `tooltip_layer` | `widget/canvas/tooltip_layer.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `tooltip_layer` |
| `data_probe` | `widget/canvas/data_probe.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `data_probe` |
| `crosshair_layer` | `widget/canvas/crosshair_layer.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `crosshair_layer` |
| `brush_layer` | `widget/canvas/brush_layer.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `brush_layer` |
| `link_layer` | `widget/canvas/link_layer.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `link_layer` |
| `annotation_layer` | `widget/canvas/annotation_layer.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `annotation_layer` |
| `selection_sync` | `widget/canvas/selection_sync.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `selection_sync` |
| `axis_editor` | `widget/canvas/axis_editor.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `axis_editor` |
| `dashboard_grid` | `widget/canvas/dashboard_grid.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `dashboard_grid` |
| `chart_preset_picker` | `widget/canvas/chart_preset_picker.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `chart_preset_picker` |
| `chart_error_state` | `widget/canvas/chart_error_state.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `chart_error_state` |
| `chart_loading_state` | `widget/canvas/chart_loading_state.hpp` | `termchart::kit::widget::canvas` | C | Generic | `C-11` | `chart_loading_state` |

## S11.13 · `widget/input`（8）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `catalog` | `widget/input/catalog.hpp` | `termchart::kit::widget::input` | B | TextBox | `C-03 C-07` | `catalog` |
| `story` | `widget/input/story.hpp` | `termchart::kit::widget::input` | B | TextBox | `C-03 C-07` | `story` |
| `matrix_preview` | `widget/input/matrix_preview.hpp` | `termchart::kit::widget::input` | B | TextBox | `C-03 C-07` | `matrix_preview` |
| `prop_editor` | `widget/input/prop_editor.hpp` | `termchart::kit::widget::input` | B | TextBox | `C-03 C-07` | `prop_editor` |
| `screenshot_runner` | `widget/input/screenshot_runner.hpp` | `termchart::kit::widget::input` | B | TextBox | `C-03 C-07` | `screenshot_runner` |
| `interaction_recorder` | `widget/input/interaction_recorder.hpp` | `termchart::kit::widget::input` | B | TextBox | `C-03 C-07` | `interaction_recorder` |
| `a11y_audit_panel` | `widget/input/a11y_audit_panel.hpp` | `termchart::kit::widget::input` | B | TextBox | `C-03 C-07` | `a11y_audit_panel` |
| `token_inspector` | `widget/input/token_inspector.hpp` | `termchart::kit::widget::input` | B | TextBox | `C-03 C-07` | `token_inspector` |

## S11.14 · `widget/devtools`（13）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `widget` | `widget/devtools/widget.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `widget` |
| `core` | `widget/devtools/core.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `core` |
| `layout` | `widget/devtools/layout.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `layout` |
| `state` | `widget/devtools/state.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `state` |
| `binding` | `widget/devtools/binding.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `binding` |
| `form` | `widget/devtools/form.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `form` |
| `overlay` | `widget/devtools/overlay.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `overlay` |
| `nav` | `widget/devtools/nav.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `nav` |
| `data` | `widget/devtools/data.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `data` |
| `text` | `widget/devtools/text.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `text` |
| `chart_embed` | `widget/devtools/chart_embed.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `chart_embed` |
| `theme` | `widget/devtools/theme.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `theme` |
| `a11y` | `widget/devtools/a11y.hpp` | `termchart::kit::widget::devtools` | A | Generic | `C-12` | `a11y` |

## S11.2 · `widget/layout`（26）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `box_model` | `widget/layout/box_model.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `box_model` |
| `constraint` | `widget/layout/constraint.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `constraint` |
| `flex` | `widget/layout/flex.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `flex` |
| `grid` | `widget/layout/grid.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `grid` |
| `stack` | `widget/layout/stack.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `stack` |
| `measure` | `widget/layout/measure.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `measure` |
| `overflow` | `widget/layout/overflow.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `overflow` |
| `splitter` | `widget/layout/splitter.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `splitter` |
| `scroll_view` | `widget/layout/scroll_view.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `scroll_view` |
| `dock_layout` | `widget/layout/dock_layout.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `dock_layout` |
| `aspect_ratio` | `widget/layout/aspect_ratio.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `aspect_ratio` |
| `spacer` | `widget/layout/spacer.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `spacer` |
| `center` | `widget/layout/center.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `center` |
| `align` | `widget/layout/align.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `align` |
| `wrap_flow` | `widget/layout/wrap_flow.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `wrap_flow` |
| `masonry` | `widget/layout/masonry.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `masonry` |
| `table_layout` | `widget/layout/table_layout.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `table_layout` |
| `absolute` | `widget/layout/absolute.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `absolute` |
| `inset` | `widget/layout/inset.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `inset` |
| `sticky` | `widget/layout/sticky.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `sticky` |
| `breakpoint` | `widget/layout/breakpoint.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `breakpoint` |
| `container_query` | `widget/layout/container_query.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `container_query` |
| `intrinsic_size` | `widget/layout/intrinsic_size.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `intrinsic_size` |
| `baseline_align` | `widget/layout/baseline_align.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `baseline_align` |
| `resize_observer_layout` | `widget/layout/resize_observer_layout.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `resize_observer_layout` |
| `layout_cache` | `widget/layout/layout_cache.hpp` | `termchart::kit::widget::layout` | A | Generic | `C-09` | `layout_cache` |

## S11.3 · `widget/state`（8）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `store` | `widget/state/store.hpp` | `termchart::kit::widget::state` | A | Generic | `C-02` | `store` |
| `selector` | `widget/state/selector.hpp` | `termchart::kit::widget::state` | A | Generic | `C-02` | `selector` |
| `subscription` | `widget/state/subscription.hpp` | `termchart::kit::widget::state` | A | Generic | `C-02` | `subscription` |
| `reducer` | `widget/state/reducer.hpp` | `termchart::kit::widget::state` | A | Generic | `C-02` | `reducer` |
| `effect` | `widget/state/effect.hpp` | `termchart::kit::widget::state` | A | Generic | `C-02` | `effect` |
| `atom` | `widget/state/atom.hpp` | `termchart::kit::widget::state` | A | Generic | `C-02` | `atom` |
| `computed` | `widget/state/computed.hpp` | `termchart::kit::widget::state` | A | Generic | `C-02` | `computed` |
| `devtools_hook` | `widget/state/devtools_hook.hpp` | `termchart::kit::widget::state` | A | Generic | `C-02` | `devtools_hook` |

## S11.4 · `widget/binding`（6）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `data_binding` | `widget/binding/data_binding.hpp` | `termchart::kit::widget::binding` | A | Generic | `C-02 C-07` | `data_binding` |
| `format_binding` | `widget/binding/format_binding.hpp` | `termchart::kit::widget::binding` | A | Generic | `C-02 C-07` | `format_binding` |
| `validation_binding` | `widget/binding/validation_binding.hpp` | `termchart::kit::widget::binding` | A | Generic | `C-02 C-07` | `validation_binding` |
| `async_binding` | `widget/binding/async_binding.hpp` | `termchart::kit::widget::binding` | A | Generic | `C-02 C-07` | `async_binding` |
| `collection_binding` | `widget/binding/collection_binding.hpp` | `termchart::kit::widget::binding` | A | Generic | `C-02 C-07` | `collection_binding` |
| `refresh_policy` | `widget/binding/refresh_policy.hpp` | `termchart::kit::widget::binding` | A | Generic | `C-02 C-07` | `refresh_policy` |

## S11.5 · `widget/text`（28）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `text_block` | `widget/text/text_block.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `text_block` |
| `text_layout_cache` | `widget/text/text_layout_cache.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `text_layout_cache` |
| `wrap_engine` | `widget/text/wrap_engine.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `wrap_engine` |
| `tab_stops` | `widget/text/tab_stops.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `tab_stops` |
| `bidi_engine` | `widget/text/bidi_engine.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `bidi_engine` |
| `grapheme` | `widget/text/grapheme.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `grapheme` |
| `rich_text` | `widget/text/rich_text.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `rich_text` |
| `inline_code` | `widget/text/inline_code.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `inline_code` |
| `markdown_view` | `widget/text/markdown_view.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `markdown_view` |
| `code_view` | `widget/text/code_view.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `code_view` |
| `diff_view` | `widget/text/diff_view.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `diff_view` |
| `editor` | `widget/text/editor.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor` |
| `editor_command` | `widget/text/editor_command.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_command` |
| `editor_history` | `widget/text/editor_history.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_history` |
| `editor_selection` | `widget/text/editor_selection.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_selection` |
| `editor_multi_cursor` | `widget/text/editor_multi_cursor.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_multi_cursor` |
| `editor_find` | `widget/text/editor_find.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_find` |
| `editor_replace` | `widget/text/editor_replace.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_replace` |
| `editor_fold` | `widget/text/editor_fold.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_fold` |
| `editor_indent` | `widget/text/editor_indent.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_indent` |
| `editor_completion` | `widget/text/editor_completion.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_completion` |
| `editor_diagnostics` | `widget/text/editor_diagnostics.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_diagnostics` |
| `editor_hover` | `widget/text/editor_hover.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_hover` |
| `editor_inline_hint` | `widget/text/editor_inline_hint.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_inline_hint` |
| `editor_bracket` | `widget/text/editor_bracket.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_bracket` |
| `editor_minimap` | `widget/text/editor_minimap.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `editor_minimap` |
| `clipboard_bridge` | `widget/text/clipboard_bridge.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `clipboard_bridge` |
| `search_bar` | `widget/text/search_bar.hpp` | `termchart::kit::widget::text` | B | TextBox | `C-10 C-11` | `search_bar` |

## S11.6 · `widget/theme`（22）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `token` | `widget/theme/token.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `token` |
| `token_resolver` | `widget/theme/token_resolver.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `token_resolver` |
| `token_inheritance` | `widget/theme/token_inheritance.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `token_inheritance` |
| `theme` | `widget/theme/theme.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `theme` |
| `theme_compose` | `widget/theme/theme_compose.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `theme_compose` |
| `theme_variant` | `widget/theme/theme_variant.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `theme_variant` |
| `palette_bridge` | `widget/theme/palette_bridge.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `palette_bridge` |
| `color_scheme_derive` | `widget/theme/color_scheme_derive.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `color_scheme_derive` |
| `contrast_audit` | `widget/theme/contrast_audit.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `contrast_audit` |
| `density` | `widget/theme/density.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `density` |
| `density_map` | `widget/theme/density_map.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `density_map` |
| `spacing_scale` | `widget/theme/spacing_scale.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `spacing_scale` |
| `typography_scale` | `widget/theme/typography_scale.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `typography_scale` |
| `motion_curve` | `widget/theme/motion_curve.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `motion_curve` |
| `elevation` | `widget/theme/elevation.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `elevation` |
| `radius_scale` | `widget/theme/radius_scale.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `radius_scale` |
| `icon_set` | `widget/theme/icon_set.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `icon_set` |
| `theme_loader` | `widget/theme/theme_loader.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `theme_loader` |
| `theme_snapshot` | `widget/theme/theme_snapshot.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `theme_snapshot` |
| `theme_dark` | `widget/theme/theme_dark.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `theme_dark` |
| `theme_light` | `widget/theme/theme_light.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `theme_light` |
| `theme_mono` | `widget/theme/theme_mono.hpp` | `termchart::kit::widget::theme` | A | Generic | `C-06 C-09` | `theme_mono` |

## S11.7 · `widget/a11y`（18）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `focus_manager` | `widget/a11y/focus_manager.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `focus_manager` |
| `focus_trap` | `widget/a11y/focus_trap.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `focus_trap` |
| `keyboard_nav` | `widget/a11y/keyboard_nav.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `keyboard_nav` |
| `roving_tabindex` | `widget/a11y/roving_tabindex.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `roving_tabindex` |
| `aria` | `widget/a11y/aria.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `aria` |
| `aria_live` | `widget/a11y/aria_live.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `aria_live` |
| `aria_describedby` | `widget/a11y/aria_describedby.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `aria_describedby` |
| `landmark` | `widget/a11y/landmark.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `landmark` |
| `skip_link` | `widget/a11y/skip_link.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `skip_link` |
| `announce` | `widget/a11y/announce.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `announce` |
| `screen_reader_bridge` | `widget/a11y/screen_reader_bridge.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `screen_reader_bridge` |
| `high_contrast` | `widget/a11y/high_contrast.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `high_contrast` |
| `forced_colors` | `widget/a11y/forced_colors.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `forced_colors` |
| `reduced_motion` | `widget/a11y/reduced_motion.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `reduced_motion` |
| `text_scale` | `widget/a11y/text_scale.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `text_scale` |
| `hit_target` | `widget/a11y/hit_target.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `hit_target` |
| `cursor_visibility` | `widget/a11y/cursor_visibility.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `cursor_visibility` |
| `a11y_tree_export` | `widget/a11y/a11y_tree_export.hpp` | `termchart::kit::widget::a11y` | A | Generic | `C-12` | `a11y_tree_export` |

## S11.8 · `widget/form`（44）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `button` | `widget/form/button.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `button` |
| `toggle` | `widget/form/toggle.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `toggle` |
| `switch` | `widget/form/switch.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `switch` |
| `checkbox` | `widget/form/checkbox.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `checkbox` |
| `radio` | `widget/form/radio.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `radio` |
| `radio_group` | `widget/form/radio_group.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `radio_group` |
| `checkbox_group` | `widget/form/checkbox_group.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `checkbox_group` |
| `text_input` | `widget/form/text_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `text_input` |
| `text_area` | `widget/form/text_area.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `text_area` |
| `number_input` | `widget/form/number_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `number_input` |
| `currency_input` | `widget/form/currency_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `currency_input` |
| `percent_input` | `widget/form/percent_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `percent_input` |
| `masked_input` | `widget/form/masked_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `masked_input` |
| `otp_input` | `widget/form/otp_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `otp_input` |
| `password_input` | `widget/form/password_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `password_input` |
| `select` | `widget/form/select.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `select` |
| `combobox` | `widget/form/combobox.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `combobox` |
| `autocomplete` | `widget/form/autocomplete.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `autocomplete` |
| `tree_select` | `widget/form/tree_select.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `tree_select` |
| `cascader` | `widget/form/cascader.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `cascader` |
| `transfer` | `widget/form/transfer.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `transfer` |
| `slider` | `widget/form/slider.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `slider` |
| `range_slider` | `widget/form/range_slider.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `range_slider` |
| `rating` | `widget/form/rating.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `rating` |
| `date_picker` | `widget/form/date_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `date_picker` |
| `date_range_picker` | `widget/form/date_range_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `date_range_picker` |
| `time_picker` | `widget/form/time_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `time_picker` |
| `datetime_picker` | `widget/form/datetime_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `datetime_picker` |
| `month_picker` | `widget/form/month_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `month_picker` |
| `week_picker` | `widget/form/week_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `week_picker` |
| `quarter_picker` | `widget/form/quarter_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `quarter_picker` |
| `color_picker` | `widget/form/color_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `color_picker` |
| `tag_input` | `widget/form/tag_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `tag_input` |
| `mentions` | `widget/form/mentions.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `mentions` |
| `file_picker` | `widget/form/file_picker.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `file_picker` |
| `upload` | `widget/form/upload.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `upload` |
| `dropzone` | `widget/form/dropzone.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `dropzone` |
| `form_field` | `widget/form/form_field.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `form_field` |
| `form_group` | `widget/form/form_group.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `form_group` |
| `validation` | `widget/form/validation.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `validation` |
| `repeatable_group` | `widget/form/repeatable_group.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `repeatable_group` |
| `conditional_field` | `widget/form/conditional_field.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `conditional_field` |
| `command_input` | `widget/form/command_input.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `command_input` |
| `key_value_editor` | `widget/form/key_value_editor.hpp` | `termchart::kit::widget::form` | B | Button | `C-01 C-02 C-12` | `key_value_editor` |

## S11.9 · `widget/overlay`（22）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `anchor` | `widget/overlay/anchor.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `anchor` |
| `popover` | `widget/overlay/popover.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `popover` |
| `popconfirm` | `widget/overlay/popconfirm.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `popconfirm` |
| `dropdown` | `widget/overlay/dropdown.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `dropdown` |
| `context_menu` | `widget/overlay/context_menu.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `context_menu` |
| `submenu` | `widget/overlay/submenu.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `submenu` |
| `dialog` | `widget/overlay/dialog.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `dialog` |
| `alert_dialog` | `widget/overlay/alert_dialog.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `alert_dialog` |
| `confirm` | `widget/overlay/confirm.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `confirm` |
| `prompt` | `widget/overlay/prompt.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `prompt` |
| `sheet` | `widget/overlay/sheet.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `sheet` |
| `drawer` | `widget/overlay/drawer.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `drawer` |
| `toast` | `widget/overlay/toast.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `toast` |
| `snackbar_queue` | `widget/overlay/snackbar_queue.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `snackbar_queue` |
| `tooltip` | `widget/overlay/tooltip.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `tooltip` |
| `tooltip_group` | `widget/overlay/tooltip_group.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `tooltip_group` |
| `hover_card` | `widget/overlay/hover_card.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `hover_card` |
| `lightbox` | `widget/overlay/lightbox.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `lightbox` |
| `floating_panel` | `widget/overlay/floating_panel.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `floating_panel` |
| `notification_center` | `widget/overlay/notification_center.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `notification_center` |
| `tour` | `widget/overlay/tour.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `tour` |
| `overlay_router` | `widget/overlay/overlay_router.hpp` | `termchart::kit::widget::overlay` | A | Generic | `C-03 C-12` | `overlay_router` |

## S12.1 · `app/runtime`（21）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `loop` | `app/runtime/loop.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `loop` |
| `scheduler` | `app/runtime/scheduler.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `scheduler` |
| `worker` | `app/runtime/worker.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `worker` |
| `job_queue` | `app/runtime/job_queue.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `job_queue` |
| `headless` | `app/runtime/headless.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `headless` |
| `signal_bridge` | `app/runtime/signal_bridge.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `signal_bridge` |
| `crash_guard` | `app/runtime/crash_guard.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `crash_guard` |
| `watchdog` | `app/runtime/watchdog.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `watchdog` |
| `actor` | `app/runtime/actor.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `actor` |
| `mailbox` | `app/runtime/mailbox.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `mailbox` |
| `promise` | `app/runtime/promise.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `promise` |
| `cancellation` | `app/runtime/cancellation.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `cancellation` |
| `backpressure` | `app/runtime/backpressure.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `backpressure` |
| `resource_pool` | `app/runtime/resource_pool.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `resource_pool` |
| `timer_wheel` | `app/runtime/timer_wheel.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `timer_wheel` |
| `frame_budget` | `app/runtime/frame_budget.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `frame_budget` |
| `priority_queue` | `app/runtime/priority_queue.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `priority_queue` |
| `idle_task` | `app/runtime/idle_task.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `idle_task` |
| `lifecycle_hooks` | `app/runtime/lifecycle_hooks.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `lifecycle_hooks` |
| `plugin_host` | `app/runtime/plugin_host.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `plugin_host` |
| `hot_restart` | `app/runtime/hot_restart.hpp` | `termchart::kit::app::runtime` | A | Generic | `C-07` | `hot_restart` |

## S12.10 · `app/session`（6）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `session_store` | `app/session/session_store.hpp` | `termchart::kit::app::session` | A | Generic | `C-02 C-11` | `session_store` |
| `session_restore` | `app/session/session_restore.hpp` | `termchart::kit::app::session` | A | Generic | `C-02 C-11` | `session_restore` |
| `crash_session` | `app/session/crash_session.hpp` | `termchart::kit::app::session` | A | Generic | `C-02 C-11` | `crash_session` |
| `multi_session` | `app/session/multi_session.hpp` | `termchart::kit::app::session` | A | Generic | `C-02 C-11` | `multi_session` |
| `session_sync` | `app/session/session_sync.hpp` | `termchart::kit::app::session` | A | Generic | `C-02 C-11` | `session_sync` |
| `session_catalog` | `app/session/session_catalog.hpp` | `termchart::kit::app::session` | A | Generic | `C-02 C-11` | `session_catalog` |

## S12.11 · `app/telemetry`（4）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `opt_in` | `app/telemetry/opt_in.hpp` | `termchart::kit::app::telemetry` | A | Generic | `C-12` | `opt_in` |
| `anonymize` | `app/telemetry/anonymize.hpp` | `termchart::kit::app::telemetry` | A | Generic | `C-12` | `anonymize` |
| `batch` | `app/telemetry/batch.hpp` | `termchart::kit::app::telemetry` | A | Generic | `C-12` | `batch` |
| `endpoint` | `app/telemetry/endpoint.hpp` | `termchart::kit::app::telemetry` | A | Generic | `C-12` | `endpoint` |

## S12.2 · `app/command`（19）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `command` | `app/command/command.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `command` |
| `action` | `app/command/action.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `action` |
| `undo_stack` | `app/command/undo_stack.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `undo_stack` |
| `keymap` | `app/command/keymap.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `keymap` |
| `key_chord` | `app/command/key_chord.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `key_chord` |
| `palette` | `app/command/palette.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `palette` |
| `macro` | `app/command/macro.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `macro` |
| `args_schema` | `app/command/args_schema.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `args_schema` |
| `completion` | `app/command/completion.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `completion` |
| `history` | `app/command/history.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `history` |
| `alias` | `app/command/alias.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `alias` |
| `scope` | `app/command/scope.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `scope` |
| `guard` | `app/command/guard.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `guard` |
| `serialization` | `app/command/serialization.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `serialization` |
| `keymap_presets` | `app/command/keymap_presets.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `keymap_presets` |
| `chord_timeout` | `app/command/chord_timeout.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `chord_timeout` |
| `repeat_last` | `app/command/repeat_last.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `repeat_last` |
| `which_key` | `app/command/which_key.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `which_key` |
| `script_runner` | `app/command/script_runner.hpp` | `termchart::kit::app::command` | A | Generic | `C-07` | `script_runner` |

## S12.3 · `app/doc`（27）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `document` | `app/doc/document.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `document` |
| `document_store` | `app/doc/document_store.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `document_store` |
| `persist` | `app/doc/persist.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `persist` |
| `layout_state` | `app/doc/layout_state.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `layout_state` |
| `recents` | `app/doc/recents.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `recents` |
| `autosave` | `app/doc/autosave.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `autosave` |
| `migration` | `app/doc/migration.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `migration` |
| `workspace` | `app/doc/workspace.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `workspace` |
| `document_type` | `app/doc/document_type.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `document_type` |
| `document_view` | `app/doc/document_view.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `document_view` |
| `split_view` | `app/doc/split_view.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `split_view` |
| `dirty_tracker` | `app/doc/dirty_tracker.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `dirty_tracker` |
| `save_pipeline` | `app/doc/save_pipeline.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `save_pipeline` |
| `format_detect` | `app/doc/format_detect.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `format_detect` |
| `encoding_detect` | `app/doc/encoding_detect.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `encoding_detect` |
| `newline_detect` | `app/doc/newline_detect.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `newline_detect` |
| `file_watch` | `app/doc/file_watch.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `file_watch` |
| `external_change` | `app/doc/external_change.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `external_change` |
| `conflict_resolve` | `app/doc/conflict_resolve.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `conflict_resolve` |
| `snapshot_history` | `app/doc/snapshot_history.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `snapshot_history` |
| `export_pipeline` | `app/doc/export_pipeline.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `export_pipeline` |
| `import_pipeline` | `app/doc/import_pipeline.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `import_pipeline` |
| `reopen_closed` | `app/doc/reopen_closed.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `reopen_closed` |
| `close_guard` | `app/doc/close_guard.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `close_guard` |
| `backend_file` | `app/doc/backend_file.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `backend_file` |
| `backend_remote` | `app/doc/backend_remote.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `backend_remote` |
| `backend_embedded` | `app/doc/backend_embedded.hpp` | `termchart::kit::app::doc` | A | Generic | `C-11` | `backend_embedded` |

## S12.4 · `app/window`（16）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `window` | `app/window/window.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `window` |
| `window_manager` | `app/window/window_manager.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `window_manager` |
| `pane` | `app/window/pane.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `pane` |
| `focus_router` | `app/window/focus_router.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `focus_router` |
| `overlay_stack` | `app/window/overlay_stack.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `overlay_stack` |
| `layout_persist_hook` | `app/window/layout_persist_hook.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `layout_persist_hook` |
| `splitter_tree` | `app/window/splitter_tree.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `splitter_tree` |
| `tab_group` | `app/window/tab_group.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `tab_group` |
| `floating_window` | `app/window/floating_window.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `floating_window` |
| `fullscreen` | `app/window/fullscreen.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `fullscreen` |
| `zoom_level` | `app/window/zoom_level.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `zoom_level` |
| `pane_resize` | `app/window/pane_resize.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `pane_resize` |
| `pane_drag` | `app/window/pane_drag.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `pane_drag` |
| `layout_preset` | `app/window/layout_preset.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `layout_preset` |
| `window_state` | `app/window/window_state.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `window_state` |
| `title_bar` | `app/window/title_bar.hpp` | `termchart::kit::app::window` | A | Generic | `C-03 C-12` | `title_bar` |

## S12.5 · `app/i18n`（12）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `locale` | `app/i18n/locale.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `locale` |
| `catalog` | `app/i18n/catalog.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `catalog` |
| `format` | `app/i18n/format.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `format` |
| `rtl` | `app/i18n/rtl.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `rtl` |
| `translator` | `app/i18n/translator.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `translator` |
| `pseudo` | `app/i18n/pseudo.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `pseudo` |
| `message_extract` | `app/i18n/message_extract.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `message_extract` |
| `plural_rules` | `app/i18n/plural_rules.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `plural_rules` |
| `relative_time` | `app/i18n/relative_time.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `relative_time` |
| `collation` | `app/i18n/collation.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `collation` |
| `fallback_chain` | `app/i18n/fallback_chain.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `fallback_chain` |
| `i18n_lint` | `app/i18n/i18n_lint.hpp` | `termchart::kit::app::i18n` | A | Generic | `C-11 C-12` | `i18n_lint` |

## S12.6 · `app/diag`（20）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `log` | `app/diag/log.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `log` |
| `log_sink` | `app/diag/log_sink.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `log_sink` |
| `metrics` | `app/diag/metrics.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `metrics` |
| `trace` | `app/diag/trace.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `trace` |
| `profiler_hook` | `app/diag/profiler_hook.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `profiler_hook` |
| `inspector` | `app/diag/inspector.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `inspector` |
| `replay` | `app/diag/replay.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `replay` |
| `assertion` | `app/diag/assertion.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `assertion` |
| `heap_track` | `app/diag/heap_track.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `heap_track` |
| `stack_trace` | `app/diag/stack_trace.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `stack_trace` |
| `symbol_resolve` | `app/diag/symbol_resolve.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `symbol_resolve` |
| `frame_timeline` | `app/diag/frame_timeline.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `frame_timeline` |
| `event_log` | `app/diag/event_log.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `event_log` |
| `render_stats` | `app/diag/render_stats.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `render_stats` |
| `layout_stats` | `app/diag/layout_stats.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `layout_stats` |
| `memory_snapshot` | `app/diag/memory_snapshot.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `memory_snapshot` |
| `dump_writer` | `app/diag/dump_writer.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `dump_writer` |
| `bug_report` | `app/diag/bug_report.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `bug_report` |
| `health_check` | `app/diag/health_check.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `health_check` |
| `benchmark_harness` | `app/diag/benchmark_harness.hpp` | `termchart::kit::app::diag` | A | Generic | `C-12` | `benchmark_harness` |

## S12.7 · `app/config`（14）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `config_schema` | `app/config/config_schema.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `config_schema` |
| `config_loader` | `app/config/config_loader.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `config_loader` |
| `config_validate` | `app/config/config_validate.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `config_validate` |
| `profile` | `app/config/profile.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `profile` |
| `feature_flag` | `app/config/feature_flag.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `feature_flag` |
| `secrets` | `app/config/secrets.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `secrets` |
| `config_merge` | `app/config/config_merge.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `config_merge` |
| `config_migration` | `app/config/config_migration.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `config_migration` |
| `config_diff` | `app/config/config_diff.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `config_diff` |
| `env_overlay` | `app/config/env_overlay.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `env_overlay` |
| `cli_parser` | `app/config/cli_parser.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `cli_parser` |
| `usage_gen` | `app/config/usage_gen.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `usage_gen` |
| `config_watch` | `app/config/config_watch.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `config_watch` |
| `config_scope` | `app/config/config_scope.hpp` | `termchart::kit::app::config` | A | Generic | `C-02` | `config_scope` |

## S12.8 · `app/test`（14）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `test_pilot` | `app/test/test_pilot.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `test_pilot` |
| `snapshot` | `app/test/snapshot.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `snapshot` |
| `fixture` | `app/test/fixture.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `fixture` |
| `fake_clock` | `app/test/fake_clock.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `fake_clock` |
| `input_script` | `app/test/input_script.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `input_script` |
| `golden_manager` | `app/test/golden_manager.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `golden_manager` |
| `region_diff` | `app/test/region_diff.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `region_diff` |
| `fuzzy_compare` | `app/test/fuzzy_compare.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `fuzzy_compare` |
| `record_replay` | `app/test/record_replay.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `record_replay` |
| `scenario` | `app/test/scenario.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `scenario` |
| `assertion_helpers` | `app/test/assertion_helpers.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `assertion_helpers` |
| `matrix_runner` | `app/test/matrix_runner.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `matrix_runner` |
| `coverage_hooks` | `app/test/coverage_hooks.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `coverage_hooks` |
| `fuzz_driver` | `app/test/fuzz_driver.hpp` | `termchart::kit::app::test` | A | Generic | `C-12` | `fuzz_driver` |

## S12.9 · `app/security`（6）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `sandbox_policy` | `app/security/sandbox_policy.hpp` | `termchart::kit::app::security` | A | Generic | `C-08` | `sandbox_policy` |
| `permission_prompt` | `app/security/permission_prompt.hpp` | `termchart::kit::app::security` | A | Generic | `C-08` | `permission_prompt` |
| `audit_log` | `app/security/audit_log.hpp` | `termchart::kit::app::security` | A | Generic | `C-08` | `audit_log` |
| `path_guard` | `app/security/path_guard.hpp` | `termchart::kit::app::security` | A | Generic | `C-08` | `path_guard` |
| `secret_redaction` | `app/security/secret_redaction.hpp` | `termchart::kit::app::security` | A | Generic | `C-08` | `secret_redaction` |
| `trust_store` | `app/security/trust_store.hpp` | `termchart::kit::app::security` | A | Generic | `C-08` | `trust_store` |

## S13.1 · `backend/host`（13）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `capability` | `backend/host/capability.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `capability` |
| `surface` | `backend/host/surface.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `surface` |
| `input_source` | `backend/host/input_source.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `input_source` |
| `clock` | `backend/host/clock.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `clock` |
| `clipboard` | `backend/host/clipboard.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `clipboard` |
| `a11y_sink` | `backend/host/a11y_sink.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `a11y_sink` |
| `file_dialog` | `backend/host/file_dialog.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `file_dialog` |
| `negotiate` | `backend/host/negotiate.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `negotiate` |
| `degrade` | `backend/host/degrade.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `degrade` |
| `target_matrix` | `backend/host/target_matrix.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `target_matrix` |
| `adapter_ansi` | `backend/host/adapter_ansi.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `adapter_ansi` |
| `adapter_tk` | `backend/host/adapter_tk.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `adapter_tk` |
| `adapter_headless` | `backend/host/adapter_headless.hpp` | `termchart::kit::backend::host` | A | Generic | `C-08` | `adapter_headless` |

## S13.2 · `backend/adapter/ansi`（34）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `surface` | `backend/adapter/ansi/surface.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `surface` |
| `char_frame` | `backend/adapter/ansi/char_frame.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `char_frame` |
| `draw_text` | `backend/adapter/ansi/draw_text.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `draw_text` |
| `draw_fill` | `backend/adapter/ansi/draw_fill.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `draw_fill` |
| `draw_line` | `backend/adapter/ansi/draw_line.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `draw_line` |
| `box_drawing` | `backend/adapter/ansi/box_drawing.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `box_drawing` |
| `sgr` | `backend/adapter/ansi/sgr.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `sgr` |
| `cursor` | `backend/adapter/ansi/cursor.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `cursor` |
| `color_fallback` | `backend/adapter/ansi/color_fallback.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `color_fallback` |
| `color_quantize` | `backend/adapter/ansi/color_quantize.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `color_quantize` |
| `hyperlink` | `backend/adapter/ansi/hyperlink.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `hyperlink` |
| `mouse_mode` | `backend/adapter/ansi/mouse_mode.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `mouse_mode` |
| `raw_mode` | `backend/adapter/ansi/raw_mode.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `raw_mode` |
| `alter_screen` | `backend/adapter/ansi/alter_screen.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `alter_screen` |
| `resize_handler` | `backend/adapter/ansi/resize_handler.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `resize_handler` |
| `signal_bridge` | `backend/adapter/ansi/signal_bridge.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `signal_bridge` |
| `clipboard` | `backend/adapter/ansi/clipboard.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `clipboard` |
| `size_probe` | `backend/adapter/ansi/size_probe.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `size_probe` |
| `capability_probe` | `backend/adapter/ansi/capability_probe.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `capability_probe` |
| `sixel` | `backend/adapter/ansi/sixel.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `sixel` |
| `kitty` | `backend/adapter/ansi/kitty.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `kitty` |
| `iterm2` | `backend/adapter/ansi/iterm2.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `iterm2` |
| `halfblock` | `backend/adapter/ansi/halfblock.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `halfblock` |
| `image_fallback` | `backend/adapter/ansi/image_fallback.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `image_fallback` |
| `braille_canvas` | `backend/adapter/ansi/braille_canvas.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `braille_canvas` |
| `refresh_policy` | `backend/adapter/ansi/refresh_policy.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `refresh_policy` |
| `damage_flush` | `backend/adapter/ansi/damage_flush.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `damage_flush` |
| `double_buffer` | `backend/adapter/ansi/double_buffer.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `double_buffer` |
| `input_parser` | `backend/adapter/ansi/input_parser.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `input_parser` |
| `keymap_ansi` | `backend/adapter/ansi/keymap_ansi.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `keymap_ansi` |
| `paste_bracket` | `backend/adapter/ansi/paste_bracket.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `paste_bracket` |
| `focus_report` | `backend/adapter/ansi/focus_report.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `focus_report` |
| `mouse_report` | `backend/adapter/ansi/mouse_report.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `mouse_report` |
| `title` | `backend/adapter/ansi/title.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `title` |

## S13.3 · `backend/adapter/tk`（38）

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

## S13.4 · `backend/adapter/web`（42）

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

## S13.5 · `backend/adapter/png`（18）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `surface` | `backend/adapter/png/surface.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `surface` |
| `painter` | `backend/adapter/png/painter.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `painter` |
| `glyph_raster` | `backend/adapter/png/glyph_raster.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `glyph_raster` |
| `antialias` | `backend/adapter/png/antialias.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `antialias` |
| `blend` | `backend/adapter/png/blend.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `blend` |
| `dither` | `backend/adapter/png/dither.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `dither` |
| `colormap` | `backend/adapter/png/colormap.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `colormap` |
| `text_layout` | `backend/adapter/png/text_layout.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `text_layout` |
| `line_raster` | `backend/adapter/png/line_raster.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `line_raster` |
| `path_fill` | `backend/adapter/png/path_fill.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `path_fill` |
| `clip_mask` | `backend/adapter/png/clip_mask.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `clip_mask` |
| `png_encode` | `backend/adapter/png/png_encode.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `png_encode` |
| `dpi` | `backend/adapter/png/dpi.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `dpi` |
| `scale` | `backend/adapter/png/scale.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `scale` |
| `snapshot_hook` | `backend/adapter/png/snapshot_hook.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `snapshot_hook` |
| `font_resolve` | `backend/adapter/png/font_resolve.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `font_resolve` |
| `hinting` | `backend/adapter/png/hinting.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `hinting` |
| `gamma` | `backend/adapter/png/gamma.hpp` | `termchart::kit::backend::adapter::png` | C | Generic | `C-08 C-11` | `gamma` |

## S13.6 · `backend/adapter/headless`（12）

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

## S13.7 · `backend/adapter/ansi`（19）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `term_capability_probe` | `backend/adapter/ansi/term_capability_probe.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_capability_probe` |
| `term_clipboard` | `backend/adapter/ansi/term_clipboard.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_clipboard` |
| `term_color_fallback` | `backend/adapter/ansi/term_color_fallback.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_color_fallback` |
| `term_daemon_safe` | `backend/adapter/ansi/term_daemon_safe.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_daemon_safe` |
| `term_hyperlink` | `backend/adapter/ansi/term_hyperlink.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_hyperlink` |
| `term_mouse_mode` | `backend/adapter/ansi/term_mouse_mode.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_mouse_mode` |
| `term_raw_mode` | `backend/adapter/ansi/term_raw_mode.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_raw_mode` |
| `term_signal` | `backend/adapter/ansi/term_signal.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_signal` |
| `term_suspend` | `backend/adapter/ansi/term_suspend.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_suspend` |
| `term_terminal` | `backend/adapter/ansi/term_terminal.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_terminal` |
| `term_waker` | `backend/adapter/ansi/term_waker.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `term_waker` |
| `protocol_detect` | `backend/adapter/ansi/protocol_detect.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `protocol_detect` |
| `protocol_fallback` | `backend/adapter/ansi/protocol_fallback.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `protocol_fallback` |
| `protocol_halfblock_image` | `backend/adapter/ansi/protocol_halfblock_image.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `protocol_halfblock_image` |
| `protocol_iterm2_inline` | `backend/adapter/ansi/protocol_iterm2_inline.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `protocol_iterm2_inline` |
| `protocol_kitty_graphics` | `backend/adapter/ansi/protocol_kitty_graphics.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `protocol_kitty_graphics` |
| `protocol_protocol` | `backend/adapter/ansi/protocol_protocol.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `protocol_protocol` |
| `protocol_sixel` | `backend/adapter/ansi/protocol_sixel.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `protocol_sixel` |
| `render_sgr` | `backend/adapter/ansi/render_sgr.hpp` | `termchart::kit::backend::adapter::ansi` | C | Generic | `C-08 C-09` | `render_sgr` |

## S13.8 · `backend/web`（75）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `transport` | `backend/web/transport.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `transport` |
| `stream` | `backend/web/stream.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `stream` |
| `framing` | `backend/web/framing.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `framing` |
| `reconnect` | `backend/web/reconnect.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `reconnect` |
| `heartbeat` | `backend/web/heartbeat.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `heartbeat` |
| `backpressure` | `backend/web/backpressure.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `backpressure` |
| `flush` | `backend/web/flush.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `flush` |
| `retry` | `backend/web/retry.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `retry` |
| `outbox` | `backend/web/outbox.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `outbox` |
| `inbox` | `backend/web/inbox.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `inbox` |
| `queue` | `backend/web/queue.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `queue` |
| `batch` | `backend/web/batch.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `batch` |
| `multiplex` | `backend/web/multiplex.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `multiplex` |
| `abort` | `backend/web/abort.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `abort` |
| `protocol` | `backend/web/protocol.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `protocol` |
| `message` | `backend/web/message.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `message` |
| `envelope` | `backend/web/envelope.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `envelope` |
| `serialize` | `backend/web/serialize.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `serialize` |
| `deserialize` | `backend/web/deserialize.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `deserialize` |
| `codec` | `backend/web/codec.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `codec` |
| `versioned` | `backend/web/versioned.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `versioned` |
| `schema` | `backend/web/schema.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `schema` |
| `handshake` | `backend/web/handshake.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `handshake` |
| `session_token` | `backend/web/session_token.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `session_token` |
| `correlation` | `backend/web/correlation.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `correlation` |
| `ack` | `backend/web/ack.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `ack` |
| `nack` | `backend/web/nack.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `nack` |
| `subscribe` | `backend/web/subscribe.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `subscribe` |
| `publish` | `backend/web/publish.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `publish` |
| `channel` | `backend/web/channel.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `channel` |
| `route` | `backend/web/route.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `route` |
| `dispatch` | `backend/web/dispatch.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `dispatch` |
| `error_frame` | `backend/web/error_frame.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `error_frame` |
| `wire_format` | `backend/web/wire_format.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `wire_format` |
| `runtime` | `backend/web/runtime.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `runtime` |
| `dom_bridge` | `backend/web/dom_bridge.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `dom_bridge` |
| `incremental` | `backend/web/incremental.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `incremental` |
| `hydration` | `backend/web/hydration.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `hydration` |
| `router` | `backend/web/router.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `router` |
| `history` | `backend/web/history.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `history` |
| `deeplink` | `backend/web/deeplink.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `deeplink` |
| `portal` | `backend/web/portal.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `portal` |
| `virtual_scroll` | `backend/web/virtual_scroll.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `virtual_scroll` |
| `canvas_renderer` | `backend/web/canvas_renderer.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `canvas_renderer` |
| `svg_renderer` | `backend/web/svg_renderer.hpp` | `termchart::kit::backend::web` | A | Generic | `C-08` | `svg_renderer` |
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

## S14.1 · `plugin`（18）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `api_abi` | `plugin/api_abi.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `api_abi` |
| `descriptor` | `plugin/descriptor.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `descriptor` |
| `registry` | `plugin/registry.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `registry` |
| `discovery` | `plugin/discovery.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `discovery` |
| `loader_static` | `plugin/loader_static.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `loader_static` |
| `loader_shared` | `plugin/loader_shared.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `loader_shared` |
| `version` | `plugin/version.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `version` |
| `dependency` | `plugin/dependency.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `dependency` |
| `extension_point` | `plugin/extension_point.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `extension_point` |
| `lifecycle` | `plugin/lifecycle.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `lifecycle` |
| `sandbox` | `plugin/sandbox.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `sandbox` |
| `permissions` | `plugin/permissions.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `permissions` |
| `signature` | `plugin/signature.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `signature` |
| `hot_reload` | `plugin/hot_reload.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `hot_reload` |
| `conformance` | `plugin/conformance.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `conformance` |
| `quarantine` | `plugin/quarantine.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `quarantine` |
| `telemetry` | `plugin/telemetry.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `telemetry` |
| `error` | `plugin/error.hpp` | `termchart::kit::plugin` | A | Generic | `C-07` | `error` |

## S14.2 · `util/polymorph`（6）

| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |
| --- | --- | --- | :---: | --- | --- | --- |
| `vtable` | `util/polymorph/vtable.hpp` | `termchart::kit::util::polymorph` | A | Generic | `C-07` | `vtable` |
| `small_any` | `util/polymorph/small_any.hpp` | `termchart::kit::util::polymorph` | A | Generic | `C-07` | `small_any` |
| `component_ref` | `util/polymorph/component_ref.hpp` | `termchart::kit::util::polymorph` | A | Generic | `C-07` | `component_ref` |
| `any_props` | `util/polymorph/any_props.hpp` | `termchart::kit::util::polymorph` | A | Generic | `C-07` | `any_props` |
| `interface` | `util/polymorph/interface.hpp` | `termchart::kit::util::polymorph` | A | Generic | `C-07` | `interface` |
| `dispatch_policy` | `util/polymorph/dispatch_policy.hpp` | `termchart::kit::util::polymorph` | A | Generic | `C-07` | `dispatch_policy` |
