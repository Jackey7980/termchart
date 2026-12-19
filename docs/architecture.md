# 架构总览

## 分层

模块 = `include/termchart/` 下的一级目录，赋予层号 L0–L22（机器强制，规则唯一真源在
`cmake/TermchartModules.cmake`，由 `tools/check_layers.py` 执行）。同层模块互不依赖：

```
core(0) util(1) math(1) color(2) io(2) ingest(3) scale(3)
scene(4) data(4) media(5) raster(6) font(6) term(7) network(7)
document(8) text_shaping(8) protocol(9) canvas(10) layout(11)
chart(12) graph(13) render(14) interaction(15)
backend(16) dsl(17) widget(18) plugin(19) app(20) api(21) autoviz(21) gui(22)
```

现为 **31 个模块目录**（规格 22 + 后续扩展 + GUI 平行栈桥头）；`image` 已收进 `media/image`，
`math3d`/`math4d`/`chart3d`/`chart4d` 已按"一个轴一个子模块"收进 `math/spatial3d`、
`math/spatial4d`、`chart/spatial3d`、`chart/spatial4d`，不再作为一级模块（见
[design/math_layer.md](design/math_layer.md)）。规格外扩展：`network`（TCP/HTTP/TLS）、
`media`（图像/视频编解码，字体已迁出到 `font`）、
`ingest`/`data`（数据管线，见 [guide/data_pipeline.md](guide/data_pipeline.md)）、
`font`/`text_shaping`（字体与整形，见下节）、`autoviz`（自动选图，与 `api` 同层）。
逐层职责见 `docs/design/planning/termchart-22层DAG架构技术整理.md`（源码实证版）。

- 层号低 → 只能被高层依赖；`api`（L21）是唯一能碰所有模块的顶层。
- 例外：`detail/` 层号 -1（任何层可 include）；顶层 `version/export/deprecate/fwd` 视为 core。
- 关键禁止边：`backend > chart`、`chart > render`、`render > interaction`、`gui > canvas/term/app`
  （细节见 [design/layering.md](design/layering.md) 与 [design/modularity.md](design/modularity.md)）。

## 中枢与三条渲染路径

`core::CellBuffer`（字符格网格）是全库中枢。三条下游路径在数据表示处分野：

| 路径 | 数据表示 | 走向 |
| --- | --- | --- |
| 终端实时 | `CellBuffer` | → `render::Renderer`（持 prev + diff）→ 增量字节流 → 调用方写 stdout |
| snapshot 导出 | `CellBuffer` | → `backend/snapshot/*`（ansi / text / html_pre / json），一次性无 diff |
| vector 导出 | `scene::Scene` | → `backend/vector/*`（svg；规格还含 TikZ） |
| structured 导出 | `document::Document` | → `backend/structured/*`（html / markdown） |

矢量 IR 的上游：`Scene`（非完备图形 IR，scene/command.hpp 定义指令集）由图表经 `Chart::to_scene`
产出（`draw(DrawContext)` 仍作为 Canvas 直绘回退并存），再由 `canvas/scene_renderer` 收口进 `Canvas`，
再 `to_buffer()` 进 `CellBuffer`。

## 关键不变量

- `render/sgr.hpp` 是唯一 SGR 序列生成点（实时路径与 snapshot 后端共用）。
- 宽字符占两格，生产者负责给右半格填 `kContinuationCp`；渲染器负责跳过它。
- 图表字符化不依赖颜色可辨：饼图等给每个系列/扇区专属填充字符（█▓▒░■●▲◆○ 循环），
  单色终端仍可读。
- 错误处理：不抛异常；`core/expected.hpp` 提供 `Expected<T,E>`（语义对齐 `std::expected`）、
  `Result<T>` 与 `Status`。只回报成败返回 `Status`，需带值用 `Result<T>`。
- 平台隔离：公开头无 `#ifdef`，平台分支全在 `src/term/*_posix.cpp` / `*_win32.cpp`。

## 图可视化子树

`graph/`：语义层 `Graph`（节点/边）→ 布局（`graph/layout`：分层/力导向/树/环形/径向/地铁）→
路由（`graph/route`：正交/直线/弧线/样条/障碍绕行/聚束）→ 形状（`graph/shape`）→
端到端图（`graph/diagrams`：flowchart / state_machine / mindmap / orgchart / sankey /
uml_* / er_diagram / metro_map / petri_net / circuit / chord / arc / adjacency_matrix /
social_network / knowledge_graph / dependency / dag / syntax_tree）。

## GUI 复用边界

GUI 栈只复用 L0–L4（`scene` 及以下，含 `scene`/`style`/`dataset`/`color` 等语义类型）；`layout`/`widget`/`interaction`/`app` 由 GUI 自行重写（`include/termchart_gui/`）。
语义类型（`Scene`/`Style`/`Dataset`/`color::resolve`）是两边共享面，字符格与 SGR 不进 GUI。
详见 [design/gui_stack.md](design/gui_stack.md)。

## 数据管线与字体/整形层

`docs/design/planning/` 中的几份设计图给出规划结构；下列 `docs/design/` 文档把它们逐一映射到真实文件，
并明确哪些规划项尚未落地（以源码为准）：

| 层 | 设计图（`docs/design/planning/`） | 落地对照表 |
| --- | --- | --- |
| L01 `io` | `L01_io输入输出层结构文档（修订版）.md` | [design/io_layer.md](design/io_layer.md) |
| L02 `ingest` | `L02_ingest数据摄取层结构文档.md` | [design/ingest_layer.md](design/ingest_layer.md) |
| L03 `math` | `L03_math数学库层结构文档（修订版）.md`、`L03_math_Vec泛化方案（策略A）（修订版）(1).md` | [design/math_layer.md](design/math_layer.md) |
| L04 `data` | `L04_data数据层结构文档（修订版）.md` | [design/data_layer.md](design/data_layer.md) |
| L03 `math` 的 `spatial3d` / `spatial4d`、L12 `chart` 的 `spatial3d` / `spatial4d` | `math层_合并与扩充(3).md`、`chart层_合并与扩充(3).md` | [design/three_d_and_4d.md](design/three_d_and_4d.md) |
| L06 `font` | `多层扩容结构文档.md`（字体解析归口） | [design/font_layer.md](design/font_layer.md) |
| L08 `text_shaping` | `多层扩容结构文档.md`（§4.1 / §5.x） | [design/text_shaping_layer.md](design/text_shaping_layer.md) |
| L21 `autoviz` | `termchart-22层DAG架构技术整理.md`（L21） | [reference/capability_matrix.md](reference/capability_matrix.md) |

按链路读：`io`（字节）→ `ingest`（RawTable）→ `data`（数组/容错表）→ `math`（数值原语）；
`font`（UPEM 度量与字体链）→ `text_shaping`（字形序列）→ 排版/画布。层号与禁止边仍以
`cmake/TermchartModules.cmake` 为准，设计图不替代机器规则。

## 文档与真值

- 进度：`ROADMAP.md`（唯一口径）；能力差距：`docs/reference/capability_matrix.md`（手写）。
- 生成物（勿手改）：`docs/reference/module_matrix.md`、`docs/structure.md` 附一/附四、
  `include/termchart/detail/*.hpp`、`single_include/`、`tests/golden/`。
