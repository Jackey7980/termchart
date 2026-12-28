<!-- 由 tools/gen_gallery.py 生成，禁手改。更新方式：重跑该脚本。 -->
# 示例画廊

表里每个示例都对应一个可以直接跑的源码：点『在浏览器里运行』会打开 `editor.html`，
页面用 Emception（Emscripten 的纯 WASM 移植）把示例源码现场编译成 wasm 再执行，
右侧就是它在终端里本该输出的字符画面（带颜色）。首次打开需下载工具链，约 20–40 秒。

依赖桌面后端（Qt / Tk / X11 / Win32 / Cocoa / JNI）或原生线程的示例，浏览器内的工具链
编不出来，编辑器里只展示源码并说明原因；它们的终端输出仍以文本快照形式保留。

| 示例 | 职责 | 运行 | 快照 |
| --- | --- | --- | --- |
| `01_hello_color` | 终端底层上色管线并正常退出（不画图） | [在浏览器里运行](editor.html?example=01_hello_color) | [文本快照](gallery/01_hello_color.txt) |
| `02_sine_wave` | 浮点画布 → 盲文子像素 → CellBuffer → 终端（阶段 2 出口示例） | [在浏览器里运行](editor.html?example=02_sine_wave) | [文本快照](gallery/02_sine_wave.txt) |
| `05_showcase` | 子像素光栅 + 真彩旗舰展示 | [在浏览器里运行](editor.html?example=05_showcase) | [文本快照](gallery/05_showcase.txt) |
| `06_dashboard` | 画图能力展示台（line · bar · heatmap） | [在浏览器里运行](editor.html?example=06_dashboard) | [文本快照](gallery/06_dashboard.txt) |
| `07_fractal` | 子像素光栅 + 真彩：Mandelbrot 分形（含降级对比开关） | [在浏览器里运行](editor.html?example=07_fractal) | [文本快照](gallery/07_fractal.txt) |
| `08_fractal_levels` | 四连拍：同一张 Mandelbrot 在 真彩/256/16/ASCII 四档色深同屏 | [在浏览器里运行](editor.html?example=08_fractal_levels) | [文本快照](gallery/08_fractal_levels.txt) |
| `03_function_plot` | 高级示例：多曲线 + 图例 + 坐标刻度（阶段 2 能力上限演示） | [在浏览器里运行](editor.html?example=03_function_plot) | [文本快照](gallery/03_function_plot.txt) |
| `03_line_chart` | 带坐标轴的折线图（阶段出口条件） | [在浏览器里运行](editor.html?example=03_line_chart) | [文本快照](gallery/03_line_chart.txt) |
| `04_bar_chart` | 柱状图（阶段出口条件） | [在浏览器里运行](editor.html?example=04_bar_chart) | [文本快照](gallery/04_bar_chart.txt) |
| `04_heatmap` | 连续色阶热力图（Mandelbrot，viridis 色表 + 半块双纵向像素） | [在浏览器里运行](editor.html?example=04_heatmap) | [文本快照](gallery/04_heatmap.txt) |
| `09_radar` | 雷达图（规格示例） | [在浏览器里运行](editor.html?example=09_radar) | [文本快照](gallery/09_radar.txt) |
| `10_gauge` | 仪表盘（规格示例） | [在浏览器里运行](editor.html?example=10_gauge) | [文本快照](gallery/10_gauge.txt) |
| `11_wordcloud` | 词云（规格示例） | [在浏览器里运行](editor.html?example=11_wordcloud) | [文本快照](gallery/11_wordcloud.txt) |
| `12_treemap` | 树图（规格示例） | [在浏览器里运行](editor.html?example=12_treemap) | [文本快照](gallery/12_treemap.txt) |
| `13_sankey` | 桑基图（规格示例） | [在浏览器里运行](editor.html?example=13_sankey) | [文本快照](gallery/13_sankey.txt) |
| `18_uml_sequence` | UML 时序图（规格示例） | [在浏览器里运行](editor.html?example=18_uml_sequence) | [文本快照](gallery/18_uml_sequence.txt) |
| `28_ascii_mode` | 颜色降级阶梯（规格示例：降级纯文本/ASCII 场景的能力底座） | [在浏览器里运行](editor.html?example=28_ascii_mode) | [文本快照](gallery/28_ascii_mode.txt) |
| `29_256color_mode` | 256 色降级（规格示例） | [在浏览器里运行](editor.html?example=29_256color_mode) | [文本快照](gallery/29_256color_mode.txt) |
| `14_flowchart` | 流程图：Graph -> 分层布局 -> 正交路由 -> 画布 -> stdout | [在浏览器里运行](editor.html?example=14_flowchart) | [文本快照](gallery/14_flowchart.txt) |
| `15_state_machine` | 状态机图：分层布局 + 转移事件标签 + 起止标记 | [在浏览器里运行](editor.html?example=15_state_machine) | [文本快照](gallery/15_state_machine.txt) |
| `16_mindmap` | 思维导图：树布局（根居中、分支分列左右）+ 无箭头连线 | [在浏览器里运行](editor.html?example=16_mindmap) | [文本快照](gallery/16_mindmap.txt) |
| `17_uml_class` | UML 类图（三栏类框 + 空心三角泛化箭头 + 总线接点） | [在浏览器里运行](editor.html?example=17_uml_class) | [文本快照](gallery/17_uml_class.txt) |
| `20_force_graph` | 力导向布局 + 通用节点-连线渲染 | [在浏览器里运行](editor.html?example=20_force_graph) | [文本快照](gallery/20_force_graph.txt) |
| `19_metro_map` | 地铁线路图（示意式：环线 + 两条直径 + 交路） | [在浏览器里运行](editor.html?example=19_metro_map) | [文本快照](gallery/19_metro_map.txt) |
| `21_hover_tooltip` | 悬停数据标签 + 十字准线（规格示例） | [在浏览器里运行](editor.html?example=21_hover_tooltip) | [文本快照](gallery/21_hover_tooltip.txt) |
| `22_zoom_pan` | 滚轮缩放 + 拖拽平移（规格示例） | [在浏览器里运行](editor.html?example=22_zoom_pan) | [文本快照](gallery/22_zoom_pan.txt) |
| `30_legend_toggle` | 图例点击切换（规格示例，阶段 5 出口条件之一） | [在浏览器里运行](editor.html?example=30_legend_toggle) | [文本快照](gallery/30_legend_toggle.txt) |
| `32_quick_text` | 零配置文本输出（不画图） | [在浏览器里运行](editor.html?example=32_quick_text) | [文本快照](gallery/32_quick_text.txt) |
| `33_mermaid_flowchart` | Mermaid 文本 → 流程图（阶段 5 出口条件之一） | [在浏览器里运行](editor.html?example=33_mermaid_flowchart) | [文本快照](gallery/33_mermaid_flowchart.txt) |
| `42_single_header_usage` | 单头产物自包含验证（阶段 7） | [在浏览器里运行](editor.html?example=42_single_header_usage) | [文本快照](gallery/42_single_header_usage.txt) |
| `23_multi_chart_dashboard` | 多图联动仪表盘：多个面板共享同一个 Viewport | [在浏览器里运行](editor.html?example=23_multi_chart_dashboard) | [文本快照](gallery/23_multi_chart_dashboard.txt) |
| `24_theme_switching` | 运行时切主题：同一图表用两张主题色板各渲一帧 | [在浏览器里运行](editor.html?example=24_theme_switching) | [文本快照](gallery/24_theme_switching.txt) |
| `25_animation` | 动画与缓动：注入时钟扫描帧序列（输出逐字节可复现） | [在浏览器里运行](editor.html?example=25_animation) | [文本快照](gallery/25_animation.txt) |
| `26_realtime_stream` | 实时数据流：主循环驱动滚动窗口折线（注入时钟） | [在浏览器里运行](editor.html?example=26_realtime_stream) | [文本快照](gallery/26_realtime_stream.txt) |
| `27_background_thread` | 后台线程投递：生产线程 post，主线程 join 后消费 | [在浏览器里运行](editor.html?example=27_background_thread) | [文本快照](gallery/27_background_thread.txt) |
| `31_plugin_custom_chart` | 注册自定义图表：自定义 Chart 子类注册进注册表 | [在浏览器里运行](editor.html?example=31_plugin_custom_chart) | [文本快照](gallery/31_plugin_custom_chart.txt) |
| `39_headless_render` | CI 无终端渲染：全程不碰 stdout，收尾一次性输出 | [在浏览器里运行](editor.html?example=39_headless_render) | [文本快照](gallery/39_headless_render.txt) |
| `40_immediate_mode` | 即时模式组件：无状态绘制 + 返回"意图"驱动调用方状态 | [在浏览器里运行](editor.html?example=40_immediate_mode) | [文本快照](gallery/40_immediate_mode.txt) |
| `41_reactive_dashboard` | 响应式仪表盘：Observable 值变更驱动面板刷新 | [在浏览器里运行](editor.html?example=41_reactive_dashboard) | [文本快照](gallery/41_reactive_dashboard.txt) |
| `43_contour` | 等高线：标量场 → marching squares（规格示例） | [在浏览器里运行](editor.html?example=43_contour) | [文本快照](gallery/43_contour.txt) |
| `44_violin` | 小提琴图：核密度轮廓（规格示例） | [在浏览器里运行](editor.html?example=44_violin) | [文本快照](gallery/44_violin.txt) |
| `45_ridgeline` | 山脊图：多组分布按行堆叠、后行遮前行（规格示例） | [在浏览器里运行](editor.html?example=45_ridgeline) | [文本快照](gallery/45_ridgeline.txt) |
| `46_parallel` | 平行坐标：每维一条竖轴，观测跨轴连折线（规格示例） | [在浏览器里运行](editor.html?example=46_parallel) | [文本快照](gallery/46_parallel.txt) |
| `47_gantt` | 甘特图：任务时间条 + 行标签（规格示例） | [在浏览器里运行](editor.html?example=47_gantt) | [文本快照](gallery/47_gantt.txt) |
| `48_forest` | 森林图：各研究点估计 + CI 横线 + 合计菱形（规格示例） | [在浏览器里运行](editor.html?example=48_forest) | [文本快照](gallery/48_forest.txt) |
| `49_ecdf` | 经验分布函数：逐级跳台阶（规格示例） | [在浏览器里运行](editor.html?example=49_ecdf) | [文本快照](gallery/49_ecdf.txt) |
| `50_qq` | QQ 图：样本分位数对正态理论分位数（规格示例） | [在浏览器里运行](editor.html?example=50_qq) | [文本快照](gallery/50_qq.txt) |
| `51_hexbin` | 六边形分箱：偏移网格近似铺排 + 计数分级着色（规格示例） | [在浏览器里运行](editor.html?example=51_hexbin) | [文本快照](gallery/51_hexbin.txt) |
| `52_chord` | 和弦图：实体环形排布 + 弧带连接（规格示例） | [在浏览器里运行](editor.html?example=52_chord) | [文本快照](gallery/52_chord.txt) |
| `53_er_diagram` | ER 图：实体表框 + 鸭掌记号基数 + 关系名标签（规格示例） | [在浏览器里运行](editor.html?example=53_er_diagram) | [文本快照](gallery/53_er_diagram.txt) |
| `54_dag` | DAG：无环走分层+正交路由；带环输入走退化路径（规格示例） | [在浏览器里运行](editor.html?example=54_dag) | [文本快照](gallery/54_dag.txt) |
| `55_gui_scene_png` | 生产级观感折线图：deterministic Scene → 超采样位图 → PNG | [在浏览器里运行](editor.html?example=55_gui_scene_png) | [文本快照](gallery/55_gui_scene_png.txt) |
| `56_sugiyama` | Sugiyama 分层图：分层 → 层内降交叉 → 坐标分配 → 正交路由 → 字符画 | [在浏览器里运行](editor.html?example=56_sugiyama) | [文本快照](gallery/56_sugiyama.txt) |
| `60_dense_sugiyama` | 密集图上的 Sugiyama：分层 → 降交叉 → 坐标分配 → 正交路由 | [在浏览器里运行](editor.html?example=60_dense_sugiyama) | [文本快照](gallery/60_dense_sugiyama.txt) |
| `58_gui_hover` | GUI 悬停出数据：命中 → 浮层图元 → Scene 重放（无头可跑） | [在浏览器里运行](editor.html?example=58_gui_hover) | [文本快照](gallery/58_gui_hover.txt) |
| `34_export_svg` | 矢量导出：Scene → SVG（写 stdout） | [在浏览器里运行](editor.html?example=34_export_svg) | [文本快照](gallery/34_export_svg.txt) |
| `37_export_latex` | 导出 LaTeX TikZ（规格示例） | [在浏览器里运行](editor.html?example=37_export_latex) | [文本快照](gallery/37_export_latex.txt) |
| `35_export_html` | 结构化导出：Document → HTML（写 stdout） | [在浏览器里运行](editor.html?example=35_export_html) | [文本快照](gallery/35_export_html.txt) |
| `36_export_json` | 快照导出：Canvas → CellBuffer → JSON（写 stdout） | [在浏览器里运行](editor.html?example=36_export_json) | [文本快照](gallery/36_export_json.txt) |
| `38_image_sixel` | 终端内显示图片（按能力选择 kitty / iterm2 / sixel / 半块） | [在浏览器里运行](editor.html?example=38_image_sixel) | [文本快照](gallery/38_image_sixel.txt) |
| `40_advanced_master` | termchart 高级能力旗舰展示 | [在浏览器里运行](editor.html?example=40_advanced_master) | [文本快照](gallery/40_advanced_master.txt) |
| `59_quick_plot` | matplotlib 式「一行出图」（api::plot / bar / scatter） | [在浏览器里运行](editor.html?example=59_quick_plot) | [文本快照](gallery/59_quick_plot.txt) |
| `62_zoom_pan` | （源文件首行注释未写职责，待补） | [在浏览器里运行](editor.html?example=62_zoom_pan) | [文本快照](gallery/62_zoom_pan.txt) |
| `67_world_map` | （源文件首行注释未写职责，待补） | [在浏览器里运行](editor.html?example=67_world_map) | [文本快照](gallery/67_world_map.txt) |
| `68_cn_province` | （源文件首行注释未写职责，待补） | [在浏览器里运行](editor.html?example=68_cn_province) | [文本快照](gallery/68_cn_province.txt) |
| `69_city_plot` | （源文件首行注释未写职责，待补） | [在浏览器里运行](editor.html?example=69_city_plot) | [文本快照](gallery/69_city_plot.txt) |
| `70_export_pdf` | （源文件首行注释未写职责，待补） | [在浏览器里运行](editor.html?example=70_export_pdf) | [文本快照](gallery/70_export_pdf.txt) |
| `71_fetch_stb` | 用 termchart 自己的 network 后端拉取 vendored STB 头文件 | [在浏览器里运行](editor.html?example=71_fetch_stb) | [文本快照](gallery/71_fetch_stb.txt) |
| `72_3d` | 3D 曲面/散点（规格外补充示例） | [在浏览器里运行](editor.html?example=72_3d) | [文本快照](gallery/72_3d.txt) |
| `73_gui_cjk` | GUI 文本出口接系统 TTF 后的中文上屏验证 | [在浏览器里运行](editor.html?example=73_gui_cjk) | [文本快照](gallery/73_gui_cjk.txt) |
| `74_hypercube_4d` | 4D 超立方体：绕 XW/YZ 平面自转，两阶段投影到终端 | [在浏览器里运行](editor.html?example=74_hypercube_4d) | [文本快照](gallery/74_hypercube_4d.txt) |
| `75_gui_cjk_4d` | 终极缝合怪：4D 超立方体 + TTF 中文 + GUI 像素画布 | [在浏览器里运行](editor.html?example=75_gui_cjk_4d) | [文本快照](gallery/75_gui_cjk_4d.txt) |
| `76_csv_to_chart` | 数据管线端到端：CSV → 清洗 → 均线 → 终端图 | [在浏览器里运行](editor.html?example=76_csv_to_chart) | [文本快照](gallery/76_csv_to_chart.txt) |
| `77_chart_animation` | 图表层动画：按名进度 + 折线扫入 / 柱从基线生长 | [在浏览器里运行](editor.html?example=77_chart_animation) | [文本快照](gallery/77_chart_animation.txt) |
| `78_chart_scene` | （源文件首行注释未写职责，待补） | [在浏览器里运行](editor.html?example=78_chart_scene) | [文本快照](gallery/78_chart_scene.txt) |
| `82_autoviz_csv` | AutoViz 一行出图：地狱级脏 CSV 全自动 | [在浏览器里运行](editor.html?example=82_autoviz_csv) | [文本快照](gallery/82_autoviz_csv.txt) |
| `83_encode_jpeg` | 自包含 baseline JPEG 编码器端到端演示 | [在浏览器里运行](editor.html?example=83_encode_jpeg) | [文本快照](gallery/83_encode_jpeg.txt) |
| `84_hevc_video` | 自写 HEVC (H.265) 视频导出端到端演示 | [在浏览器里运行](editor.html?example=84_hevc_video) | [文本快照](gallery/84_hevc_video.txt) |
| `85_webp_lossless` | 自包含 VP8L lossless WebP 编码器端到端演示 | [在浏览器里运行](editor.html?example=85_webp_lossless) | [文本快照](gallery/85_webp_lossless.txt) |
| `86_hevc_graph_animation` | 用自写 H.265(HEVC) 编码器导出一段"图的动画" | [在浏览器里运行](editor.html?example=86_hevc_graph_animation) | [文本快照](gallery/86_hevc_graph_animation.txt) |
| `87_hevc_annexb` | 自写 HEVC (H.265) 裸流（Annex-B）编码器直接用法演示 | [在浏览器里运行](editor.html?example=87_hevc_annexb) | [文本快照](gallery/87_hevc_annexb.txt) |
| `88_hevc_graph_animation` | 自写 H.265(HEVC)「图的动画」（自包含、零渲染器依赖） | [在浏览器里运行](editor.html?example=88_hevc_graph_animation) | [文本快照](gallery/88_hevc_graph_animation.txt) |
| `89_ui_runtime` | 阶段 10 UI 运行时一行走查 | [在浏览器里运行](editor.html?example=89_ui_runtime) | [文本快照](gallery/89_ui_runtime.txt) |
| `89` | Mermaid 架构流程图示例：文本 -> AST -> Graph -> 终端 | [在浏览器里运行](editor.html?example=89) | [文本快照](gallery/89.txt) |

