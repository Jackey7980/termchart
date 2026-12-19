# termchart 示例索引

`examples/` 里每个 `.cpp` 都是能独立编译运行的程序。全部示例都在构建后生成到
`build/ninja/examples/`。

> **新手先看**：[59_quick_plot.cpp](59_quick_plot.cpp) —— 真正的 matplotlib 式一行出图（`api::plot` / `api::bar` / `api::scatter`）。
> [01_hello_color.cpp](01_hello_color.cpp) 只演示底层 `CellBuffer` 上色管线，不画图；[32_quick_text.cpp](32_quick_text.cpp) 只演示文本输出。

```bash
cmake --preset ninja
cmake --build --preset ninja
./build/ninja/examples/59_quick_plot
```

> 说明：个别编号有两个示例：`03`（折线与函数曲线）、`04`（柱状图与热力图）、`40`（旗舰展示与即时模式）、`81`/`81b`（时空网络 TUI+GUI 与纯 Win32 GUI）。

| 示例 | 内容 |
| --- | --- |
| [01_hello_color.cpp](01_hello_color.cpp) | 底层 `CellBuffer` 上色管线（不画图；图表一行式见 59） |
| [02_sine_wave.cpp](02_sine_wave.cpp) | 浮点画布 → 盲文子像素 → CellBuffer → 终端（阶段 2 出口示例） |
| [03_function_plot.cpp](03_function_plot.cpp) | 高级示例：多曲线 + 图例 + 坐标刻度（阶段 2 能力上限演示） |
| [03_line_chart.cpp](03_line_chart.cpp) | 带坐标轴的折线图（阶段出口条件） |
| [04_bar_chart.cpp](04_bar_chart.cpp) | 柱状图（阶段出口条件） |
| [04_heatmap.cpp](04_heatmap.cpp) | 连续色阶热力图（Mandelbrot，viridis 色表 + 半块双纵向像素） |
| [05_showcase.cpp](05_showcase.cpp) | 子像素光栅 + 真彩旗舰展示 |
| [06_dashboard.cpp](06_dashboard.cpp) | 画图能力展示台（line \| bar \| heatmap） |
| [07_fractal.cpp](07_fractal.cpp) | 子像素光栅 + 真彩：Mandelbrot 分形（含降级对比开关） |
| [08_fractal_levels.cpp](08_fractal_levels.cpp) | 四连拍：同一张 Mandelbrot 在 真彩/256/16/ASCII 四档色深同屏 |
| [09_radar.cpp](09_radar.cpp) | 雷达图（规格示例） |
| [10_gauge.cpp](10_gauge.cpp) | 仪表盘（规格示例） |
| [11_wordcloud.cpp](11_wordcloud.cpp) | 词云（规格示例） |
| [12_treemap.cpp](12_treemap.cpp) | 树图（规格示例） |
| [13_sankey.cpp](13_sankey.cpp) | 桑基图（规格示例） |
| [14_flowchart.cpp](14_flowchart.cpp) | 流程图：Graph -> 分层布局 -> 正交路由 -> 画布 -> stdout |
| [15_state_machine.cpp](15_state_machine.cpp) | 状态机图：分层布局 + 转移事件标签 + 起止标记 |
| [16_mindmap.cpp](16_mindmap.cpp) | 思维导图：树布局（根居中、分支分列左右）+ 无箭头连线 |
| [17_uml_class.cpp](17_uml_class.cpp) | UML 类图（三栏类框 + 空心三角泛化箭头 + 总线接点） |
| [18_uml_sequence.cpp](18_uml_sequence.cpp) | UML 时序图（规格示例） |
| [19_metro_map.cpp](19_metro_map.cpp) | 地铁线路图（示意式：环线 + 两条直径 + 交路） |
| [20_force_graph.cpp](20_force_graph.cpp) | 力导向布局 + 通用节点-连线渲染 |
| [21_hover_tooltip.cpp](21_hover_tooltip.cpp) | 悬停数据标签 + 十字准线（规格示例） |
| [22_zoom_pan.cpp](22_zoom_pan.cpp) | 滚轮缩放 + 拖拽平移（规格示例） |
| [23_multi_chart_dashboard.cpp](23_multi_chart_dashboard.cpp) | 多图联动仪表盘：多个面板共享同一个 Viewport |
| [24_theme_switching.cpp](24_theme_switching.cpp) | 运行时切主题：同一图表用两张主题色板各渲一帧 |
| [25_animation.cpp](25_animation.cpp) | 动画与缓动：注入时钟扫描帧序列（输出逐字节可复现） |
| [26_realtime_stream.cpp](26_realtime_stream.cpp) | 实时数据流：主循环驱动滚动窗口折线（注入时钟） |
| [27_background_thread.cpp](27_background_thread.cpp) | 后台线程投递：生产线程 post，主线程 join 后消费 |
| [28_ascii_mode.cpp](28_ascii_mode.cpp) | 颜色降级阶梯（规格示例：降级纯文本/ASCII 场景的能力底座） |
| [29_256color_mode.cpp](29_256color_mode.cpp) | 256 色降级（规格示例） |
| [30_legend_toggle.cpp](30_legend_toggle.cpp) | 图例点击切换（规格示例，阶段 5 出口条件之一） |
| [31_plugin_custom_chart.cpp](31_plugin_custom_chart.cpp) | 注册自定义图表：自定义 Chart 子类注册进注册表 |
| [32_quick_text.cpp](32_quick_text.cpp) | 零配置文本输出（`api::hello` / `print_line`，不画图） |
| [33_mermaid_flowchart.cpp](33_mermaid_flowchart.cpp) | Mermaid 文本 → 流程图（阶段 5 出口条件之一） |
| [34_export_svg.cpp](34_export_svg.cpp) | 矢量导出：Scene → SVG（写 stdout） |
| [35_export_html.cpp](35_export_html.cpp) | 结构化导出：Document → HTML（写 stdout） |
| [36_export_json.cpp](36_export_json.cpp) | 快照导出：Canvas → CellBuffer → JSON（写 stdout） |
| [37_export_latex.cpp](37_export_latex.cpp) | 导出 LaTeX TikZ（规格示例） |
| [38_image_sixel.cpp](38_image_sixel.cpp) | 终端内显示图片（按能力选择 kitty / iterm2 / sixel / 半块） |
| [39_headless_render.cpp](39_headless_render.cpp) | CI 无终端渲染：全程不碰 stdout，收尾一次性输出 |
| [40_advanced_master.cpp](40_advanced_master.cpp) | termchart 高级能力旗舰展示 |
| [40_immediate_mode.cpp](40_immediate_mode.cpp) | 即时模式组件：无状态绘制 + 返回"意图"驱动调用方状态 |
| [41_reactive_dashboard.cpp](41_reactive_dashboard.cpp) | 响应式仪表盘：Observable 值变更驱动面板刷新 |
| [42_single_header_usage.cpp](42_single_header_usage.cpp) | 单头产物自包含验证（阶段 7） |
| [43_contour.cpp](43_contour.cpp) | 等高线：标量场 → marching squares（规格示例） |
| [44_violin.cpp](44_violin.cpp) | 小提琴图：核密度轮廓（规格示例） |
| [45_ridgeline.cpp](45_ridgeline.cpp) | 山脊图：多组分布按行堆叠、后行遮前行（规格示例） |
| [46_parallel.cpp](46_parallel.cpp) | 平行坐标：每维一条竖轴，观测跨轴连折线（规格示例） |
| [47_gantt.cpp](47_gantt.cpp) | 甘特图：任务时间条 + 行标签（规格示例） |
| [48_forest.cpp](48_forest.cpp) | 森林图：各研究点估计 + CI 横线 + 合计菱形（规格示例） |
| [49_ecdf.cpp](49_ecdf.cpp) | 经验分布函数：逐级跳台阶（规格示例） |
| [50_qq.cpp](50_qq.cpp) | QQ 图：样本分位数对正态理论分位数（规格示例） |
| [51_hexbin.cpp](51_hexbin.cpp) | 六边形分箱：偏移网格近似铺排 + 计数分级着色（规格示例） |
| [52_chord.cpp](52_chord.cpp) | 和弦图：实体环形排布 + 弧带连接（规格示例） |
| [53_er_diagram.cpp](53_er_diagram.cpp) | ER 图：实体表框 + 鸭掌记号基数 + 关系名标签（规格示例） |
| [54_dag.cpp](54_dag.cpp) | DAG：无环走分层+正交路由；带环输入走退化路径（规格示例） |
| [55_gui_scene_png.cpp](55_gui_scene_png.cpp) | 生产级观感折线图：deterministic Scene → 超采样位图 → PNG |
| [56_sugiyama.cpp](56_sugiyama.cpp) | Sugiyama 分层图：分层 → 层内降交叉 → 坐标分配 → 正交路由 → 字符画 |
| [57_gui_app.cpp](57_gui_app.cpp) | termchart_gui 平行栈端到端演示（无头） |
| [58_gui_hover.cpp](58_gui_hover.cpp) | GUI 悬停出数据：命中 → 浮层图元 → Scene 重放（无头可跑） |
| [59_quick_plot.cpp](59_quick_plot.cpp) | matplotlib 式「一行出图」（api::plot / bar / scatter） |
| [60_dense_sugiyama.cpp](60_dense_sugiyama.cpp) | 密集图上的 Sugiyama：分层 → 降交叉 → 坐标分配 → 正交路由 |
| [61_gui_terminal.cpp](61_gui_terminal.cpp) | termchart_gui 平行栈经 TuiBackend 真彩出到终端 |
| [62_zoom_pan.cpp](62_zoom_pan.cpp) | 交互缩放与平移（zoom / pan） |
| [65_gui_interactive.cpp](65_gui_interactive.cpp) | termchart_gui 交互闭环演示（事件驱动 → 状态联动 → 重绘） |
| [67_world_map.cpp](67_world_map.cpp) | 世界地图：盲文高清 + 分级着色 |
| [68_cn_province.cpp](68_cn_province.cpp) | 中国省级地图：盲文高清 + 分级着色（墨卡托投影） |
| [69_city_plot.cpp](69_city_plot.cpp) | 主要城市人口气泡图：底图 + 叠加层，盲文高清 + 分级着色 |
| [70_export_pdf.cpp](70_export_pdf.cpp) | Scene → PDF 后端（写文件 / 写 stdout） |
| [71_fetch_stb.cpp](71_fetch_stb.cpp) | 用 termchart 自己的 network 后端拉取 vendored STB 头文件 |
| [72_3d.cpp](72_3d.cpp) | 3D 曲面/散点（规格外补充示例） |
| [73_gui_cjk.cpp](73_gui_cjk.cpp) | GUI 文本出口接系统 TTF 后的中文上屏验证 |
| [74_hypercube_4d.cpp](74_hypercube_4d.cpp) | 4D 超立方体：绕 XW/YZ 平面自转，两阶段投影到终端 |
| [75_gui_cjk_4d.cpp](75_gui_cjk_4d.cpp) | 终极缝合怪：4D 超立方体 + TTF 中文 + GUI 像素画布 |
| [76_csv_to_chart.cpp](76_csv_to_chart.cpp) | 数据管线端到端：CSV → 清洗 → 均线 → 终端图 |
| [77_chart_animation.cpp](77_chart_animation.cpp) | 图表层动画：按名进度 + 折线扫入 / 柱从基线生长 |
| [78_chart_scene.cpp](78_chart_scene.cpp) | 图表的**真实 Scene** 通路 + 动画后处理 |
| [81_spatiotemporal_network_demo.cpp](81_spatiotemporal_network_demo.cpp) | 同时验证 TUI 与 GUI 渲染 3D 时空网络图 + 缩放交互 |
| [81b_gui_only.cpp](81b_gui_only.cpp) | 临时示例：纯 Win32 真窗口 GUI，零回退（没有 TuiBackend 终端分支）。 |
| [82_autoviz_csv.cpp](82_autoviz_csv.cpp) | AutoViz 一行出图：地狱级脏 CSV 全自动 |
| [83_encode_jpeg.cpp](83_encode_jpeg.cpp) | 自包含 baseline JPEG 编码器端到端演示 |
| [84_hevc_video.cpp](84_hevc_video.cpp) | 自写 HEVC (H.265) 视频导出端到端演示 |
| [85_webp_lossless.cpp](85_webp_lossless.cpp) | 自包含 VP8L lossless WebP 编码器端到端演示 |
| [86_hevc_graph_animation.cpp](86_hevc_graph_animation.cpp) | 用自写 H.265(HEVC) 编码器导出一段"图的动画" |
| [87_hevc_annexb.cpp](87_hevc_annexb.cpp) | 自写 HEVC (H.265) 裸流（Annex-B）编码器直接用法演示 |
| [88_hevc_graph_animation.cpp](88_hevc_graph_animation.cpp) | 自写 H.265(HEVC)「图的动画」（自包含、零渲染器依赖） |
| [89_ui_runtime.cpp](89_ui_runtime.cpp) | 阶段 10 UI 运行时一行走查 |
