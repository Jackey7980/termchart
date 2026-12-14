# termchart 22 层单向 DAG 架构（源码实证版）

> 本文与根目录的 `多层扩容结构文档.md` **互为对照，不互相替代**：
> 那份是**扩容构想稿**（`L06_font` 字体解析、`L08_text_shaping` 字符整形、Rich 无感优化在 canvas/layout 的落点）；
> 本文记录**当前代码真实成立的 22 层结构**——层号来自 `cmake/TermchartModules.cmake`，依赖边由 `tools/check_layers.py` 执行，
> 头文件清单与计数全部实测。凡本文没有的东西，代码里就没有。

---

## 0. 一句话结论

22 层是**一个"递减编号即可依赖"的偏序集**：`dst_layer ≤ src_layer` 才合法；
在此之上额外挂了 **11 条禁止边 + 1 条收窄边 + 4 个伞形头豁免**，用来表达层号表达不了的语义禁令
（`backend` 不许认识 `chart`、`chart` 不许认识 `render` 这类）。

判定不是靠 review 靠人肉，是 `check_layers.py` 逐行扫 `#include` 后**编译前失败**。
所以"层"在这里是可执行约束，不是文档装饰。

---

## 1. 22 层地图

| 层 | 模块 | 头数 | 一句话职责 |
|---:|---|---:|---|
| L0 | `core` | 13 | `Cell` / `CellBuffer` / `Style` / `Rgb` / `Expected`——全库中枢，无任何依赖 |
| L1 | `util` | 18 | UTF-8、grapheme 分割、`wcwidth`（列宽终裁）、日志、几何 |
| L1 | `math` | 45 | 向量/矩阵/统计/信号/插值/网格，纯函数，不认识呈现类型 |
| L2 | `color` | 12 | 调色板 / colormap / **量化降级**（真彩→256→16） |
| L2 | `io` | 10 | 字节流 / 行读 / 解码，只做输入 |
| L3 | `ingest` | 24 | CSV/JSON/Excel/Parquet/SQL → `RawTable` |
| L3 | `scale` | 11 | 数据域 → 视觉域映射（线性/对数/时间/分箱） |
| L3 | `math3d` / `math4d` | 3 / 3 | 纯头，3D 向量与 4D 齐次变换 |
| L4 | `scene` | 6 | 矢量 IR：`Scene` + `FillOp`/`StrokeOp`/`TextOp`（**状态指令**） |
| L4 | `data` | 50 | `DataArray<T,R>` / `DataFrame` / ufunc / rolling / ohlc |
| L5 | `media` | 24 | 图像编解码（PNG/JPEG/WebP/GIF/HEVC/MP4）、TTF 解析、GPA |
| L6 | `raster` | 9 | 像素后端注册表：Scene → `Bitmap` |
| L7 | `term` | 14 | 终端状态唯一持有者、能力探测、posix/win32 隔离 |
| L7 | `network` | 5 | HTTP 取数（代理/超时） |
| L8 | `document` | 4 | 结构化 IR：标题/段落/表格/列表 |
| L9 | `protocol` | 7 | sixel / kitty / iterm2 / halfblock 内联图字节 |
| L10 | `canvas` | 8 | 字符格画布：落格、裁剪、`scene_renderer`（braille/halfblock） |
| L11 | `layout` | 14 | 轴/网格/图例/标题 + **`Sink` 落笔抽象** |
| L12 | `chart` | 83 | 图种 9 子族 + 绘制上下文 + 注册表 + 命中区域 |
| L12 | `chart3d` / `chart4d` | 4 / 2 | 3D 曲面/4D 切片，挂在 `Chart` 下 |
| L13 | `graph` | 46 | 图可视化：布局 / 路由 / 形状 / 端到端图表族 |
| L14 | `render` | 5 | `Renderer`（PIMPL）+ **唯一 SGR 单点** + diff/damage |
| L15 | `interaction` | 22 | 输入解析 → 命中测试 → 分发 → 焦点链 |
| L16 | `backend` | 16 | 三物种导出：snapshot / vector / structured |
| L17 | `dsl` | 15 | mermaid / dot / d2 / plantuml → `Graph`/`Chart`/`Document` |
| L18 | `widget` | 29 | 终端控件树 + 布局 + 反应式绑定 |
| L19 | `plugin` | 4 | `Plugin` + `PluginRegistry` + `DynamicLibrary` |
| L20 | `app` | 9 | 事件循环 / worker / headless / test_pilot |
| L21 | `api` | 6 | **一行出图** `quick::plot/scatter/bar`、`print`、`export_image` |
| L21 | `autoviz` | 10 | 特征/语义/候选/打分/路由，自动选图 |
| L22 | `gui` | 4 | 平行栈桥头：`font` / `scene_renderer` / `cells` / `hover_chart` |

同层模块**互不依赖也不禁止依赖**（`chart → chart3d`、`api → autoviz` 都合法），
层号只回答"能不能往上"，不回答"该不该耦合"。

`include/termchart/detail/`（9 个生成表头）是**横切**：层号 -1，任何层可 include。

---

## 2. 规模与目录形态（实测）

| 项 | 数量 |
|---|---:|
| 一级模块目录 | 32（+ 横切 `detail/`） |
| `include/termchart/**` 头文件 | 544 |
| `src/**` 同名 `.cpp` | 377 |
| 纯头（登记于 `cmake/header_only.txt`） | 167 |
| 顶层伞形/工具头 | 7：`data` `export` `fwd` `math` `termchart` `termchart_full` `version` |
| 并列独立库 `include/termchart_gui/` | 37 头，header-only，不并入上表 |

头文件组织有两层约定：

1. **一级目录 = 模块 = 层**。根目录只有伞形头，没有散装 `chart.hpp`。
2. **模块内部按"族"再分子目录**（`chart/cartesian`、`graph/route`、`data/ops`…），
   但子目录**不参与分层判定**——判定的粒度是模块，或（路径级边时）到文件。

---

## 3. 硬约束：依赖边不是建议，是编译前拦截

### 3.1 禁止边（11 条，优先级最高）

| 边 | 为什么禁止 |
|---|---|
| `backend > chart` | backend 只走 Document IR；认识 chart 类型，IR 抽象就废了 |
| `chart > render` | chart 不碰渲染管线，保住 `to_document()` / `to_scene()` 通路 |
| `render > interaction` | 刻意单向：interaction 可以 include render，反之不许 |
| `ingest > data` | 摄取层只产 `RawTable`，不碰 `DataArray` / `DataFrame` / 数值计算 |
| `ingest > math` | 类型推断自有状态机，不借 math 的向量与统计 |
| `ingest > scale` | 刻度映射属于渲染侧，摄取层不许有"视觉"概念 |
| `gui > canvas` | GUI 平行栈不得碰终端字符格（`Cell` / `CellBuffer` 是终端专属） |
| `gui > term` | 同上：SGR / tty 是终端专属 |
| `gui > app` | GUI 事件循环自己写（`native_loop`），不借终端 loop |
| `media/encoder > media/image` | encoder 是纯内核，业务层可 include 它，反向禁止（**路径级**边） |
| `media/encoder > media/video` | 同上（**路径级**边） |

**为什么 `backend > chart` 必须显式登记**：`backend`(16) 层号高于 `chart`(12)，层号规则本身**允许**它 include chart。
层号只能表达"高低"，表达不了"该不该看见"，所以语义禁令必须单列一张表。

### 3.2 收窄边（1 条）：模块对降级为文件对白名单

| 边 | 白名单 |
|---|---|
| `backend > render` | 仅放行 `backend/snapshot/ansi_backend > render/sgr` |

导出路径必须复用**唯一**的 SGR 原语（否则 snapshot 与实时渲染各拼一套转义序列，迟早不一致），
但 backend 整体不该依赖渲染管线，于是把模块对收窄成**文件对**白名单，其余全部关闭。

### 3.3 路径例外 `TERMCHART_PATH_EXCEPTIONS`

为路径级禁止边开类型级口子：`media/encoder` 的接口需要 `Bitmap` / `EncodeOptions` 这类**共享值类型**——
它们是内核与业务层共同的数据契约，不是业务实现，因此显式放行。

---

## 4. 判定引擎：`tools/check_layers.py`

### 4.1 判定顺序（固定，不可调换）

对 `include/termchart/**` 每一行的 `#include "termchart/..."`：

```
1. 禁止边  ── 路径级（含 "/" 的条目，前缀匹配）优先；其次模块级。命中即报错，不再往下判
2. 收窄边  ── 该模块对已被收窄 → 只有白名单里的「文件对」能过
3. 层号    ── dst_layer > src_layer 才违规
```

### 4.2 层号函数

```text
detail/ 下的头                      → -1    # 横切，任何层可 include
version / export / deprecate / fwd  →  0    # 顶层工具头视为 core
其余必须命中 LAYER 表；未登记即 KeyError（新增模块忘登记会立刻炸）
```

> 注：`deprecate.hpp` 当前工作树中并不存在（实测顶层只有 7 个头），规则里保留它属于预留位。

### 4.3 三个必须知道的真实细节

1. **同层互指是允许的**。判定为 `dst > src` 才违规，`dst == src` 放行。
   所以 `chart → chart3d`、`api → autoviz` 不会报错。防的是"向上依赖"，不是"同层耦合"。
2. **四个伞形头豁免**：`EXEMPT_FILES = {termchart.hpp, termchart_full.hpp, math.hpp, data.hpp}`。
3. **引号与尖括号都会被解析**，但**单头生成器只识别引号形式**。
   因此库内统一写 `#include "termchart/..."`；写成 `<>` 会让 `single_include` 无法内联，
   最终表现为"单头与真头重复定义"（`examples/42_single_header_usage.cpp` 会先炸）。

### 4.4 报错长相

```text
分层校验失败：
  include/termchart/chart/xxx.hpp:42: 禁止边 chart>render
  include/termchart/backend/yyy.hpp:18: 模块对 backend>render 已收窄，只允许白名单文件对，拒绝 backend/vector/yyy>render/diff
  include/termchart/scale/zzz.hpp:9: 层号违规 scale(3) → chart(12)
```

---

## 5. 逐层职责（L0–L11）

每层给出 **职责 / 代表头 / 边界**，只列真实存在的文件。

### L0 `core`（13 头 / 7 源）

`cell.hpp`、`buffer.hpp`、`style.hpp`、`color_depth.hpp`、`rgb.hpp`、`point.hpp`、`rect.hpp`、
`grapheme.hpp`、`expected.hpp`、`error.hpp`、`arena.hpp`、`attr.hpp`、`span_utils.hpp`

- `Cell` 只存**单个主码点** `char32_t` + `Style`；`cp == kContinuationCp` 表示宽字符右半格。
  **续接格必须由写 buffer 的生产者自己填**，渲染器只负责跳过不写字节。
- `CellBuffer` = 连续 `vector<Cell>` 网格 + **稀疏侧面表**（`unordered_map<index, array<char32_t,N>>`）
  承载组合序列。持堆资源，**禁止进 `Arena`**；对外 `std::span<Cell>` 不得跨 `resize` 保存。
- `Rgb` 恒为 3 字节（r,g,b），无 alpha、无色相字段——颜色语义一律推给 `math` / `color`。
- `Result<T> = Expected<T, ErrorCode>`、`Status = ErrorCode`，**不抛异常**；`value()` 越界是调用方 bug。
- 边界：不 include 任何模块；不出现平台 `#ifdef`。

### L1 `util`（18 / 13）与 `math`（45 / 3）

- `util`：`utf8`、`grapheme`（**真正的 grapheme 分割在这里**，`core/grapheme` 只定义结构）、
  `wcwidth`（CJK 宽 2 列，一切列宽的最终裁判）、`bits`、`logging`、`scheduler`、`task`、`timer`、
  `format`、`geom`、`base64`、`random`、`assert`、`geo/{geojson,projection}`
- `math`：`vec/`（含 `Unit<N,Sc>`）、`matrix/`、`geom/`、`stats/`、`signal/`、`interpolate/`、
  `mesh/`、`scalar/`、`random/`——纯函数、`constexpr` 优先，**不认识任何呈现类型**。
- 边界：这两层都不许 include `color` 及以上的任何东西（颜色转换放在 `math/color_space`，返回 `Rgb` 由上层组合）。

### L2 `color`（12 / 5）与 `io`（10 / 6）

- `color`：`palette`、`colormap`、`gradient`、`named_colors`、`resolve`、**`quantize`**、
  `rgba`、`theme{,_dark,_light,_mono,_palette}`。
  **颜色降级算法只有这一份**：真彩 → 256 → 16 → 无色。
- `io`：`stream_base`、`file_stream`、`memory_stream`、`stdin_stream`、`line_reader`、
  `binary_reader`、`text_decode`、`buffer_pool`、`char_predicate`、`diagnostic`。
  只做字节/行输入，**解析器已迁出**（见 L3 `ingest`）。
- 边界：`color` 不认识 `term`；`io` 不认识 `data`。

### L3 `ingest`（24 / 14）、`scale`（11 / 6）、`math3d`（3）、`math4d`（3）

- `ingest`：`adapters/`（csv / json / excel / parquet / sql / stream）、`parsers/`（csv_lexer / csv / json_lexer / json）、
  `pipeline/`、`schema/`（builder / spec / validate）、`type_infer/`（dtype_infer / datetime_parser / missing_detect）、
  `model/`（raw_table / raw_column）、`utils/`。产物只有 `RawTable`。
- `scale`：线性 / 对数 / 时间 / 分箱映射，是"数据域 → 视觉域"的唯一换算处。
- `math3d` / `math4d`：纯头，向量与齐次变换。
- 边界：`ingest` 有三条禁止边（→ data / math / scale），这是全库唯一"层号允许但语义禁止"的成组约束。

### L4 `scene`（6 / 5）与 `data`（50 / 12）

- `scene`：`Scene` + `FillOp` / `StrokeOp` / `TextOp`。
  **它们是状态指令，只作用于其后出现的图元**（与 SVG 同构）——所有 vector 后端必须保持同构，否则着色错位。
- `data`：12 个子目录 —— `core/`（data_array / dtype / mask / shape_stride / storage / array_iterator）、
  `creation/`、`indexing/`、`ops/`（binary / unary / reduce / compare / logic / where / clip / nan_ops / outer / accumulate）、
  `reshape/`、`sort_search/`、`transform/`、`conversion/`、`frame/`（dataframe / dataframe_json / column_profile）、
  `series/`（rolling / fill_missing / aggregate / resample / ohlc）、`parse/`（scalar_parse）、`utils/`。
  数值语义：`DataArray<T,Rank>` 非拥有视图 + 步长，ufunc 标量路径无失败可能返回裸数组、数组路径返回 `Result`。
- 边界：`scene` 不认识 chart；`data` 不认识 chart / scale（映射在 chart 侧调 scale）。

### L5 `media`（24 / 15）

`media/image/`（bitmap / png / png_encode / jpeg_encode / webp_encode / webp_decode / gif_encode /
hevc_encode / h264_encode / mp4 / bmp / convert / decoder / encode / field）、
`media/encoder/`（`i_encoder` + `gpa/bit_ops` + `gpa/metrics`）、`media/io/`（i_byte_sink / file_sink / memory_sink）、
`media/video/muxer/i_video_muxer`。字体解析不在 `media`：统一在 **L06** `font/parse/`（`ttf_font` 已落地）。

- 编解码**全部零依赖自研**（含完整 inflate；PNG 不支持 Adam7、16 位取高字节、CRC 必须全对）。
- `encoder` 是纯内核：业务层可 include 它，它不得反向 include `image` / `video`（路径级禁止边）。

### L6 `raster`（9 / 9）

像素后端注册表：把 Scene/图元光栅化成 `Bitmap`。与 `backend` 的分工是**输入不同**（Bitmap vs 字节流）。

### L7 `term`（14 / 14）与 `network`（5 / 5）

- `term`：`terminal`（构造不动任何东西，`enter()` 逐项启用并记录已生效项，析构按相反顺序精确回滚）、
  `caps`、`color_fallback`（**降级实现只有一份**，在 `color/quantize`；这里只是 `TerminalCaps → ColorDepth` 的桥）、
  `daemon_safe`、waker 等。
- 平台差异**全部落在** `src/term/terminal_posix.cpp` / `terminal_win32.cpp` / `waker_win32.cpp`，
  公开头里**零 `#ifdef`**。

### L8 `document`（4 / 2）

`Document` 结构化 IR：标题/段落/表格/列表等语义节点。它是 `backend/structured`（HTML / Markdown）的唯一输入。

### L9 `protocol`（7 / 7）

`sixel` / `kitty` / `iterm2` 内联图、`halfblock`、`detect`（能力探测）、`fallback`。
只生成协议字节，不碰渲染管线。

### L10 `canvas`（8 / 8）

字符格画布：坐标（负坐标**裁剪**而非折回）、`put` / `draw_text` / `draw_line` 落格、`scene_renderer`。
`scene_renderer` 自 R12 起：**描边累积进 braille 2×4 子像素场、填充累积进 halfblock 1×2 子像素场**，
按当前 `StrokeOp` / `FillOp` 颜色光栅化后只覆盖非空格。
**注意盲文空白是 `U+2800` 不是空格**，判空必须两者都跳，否则每次收口会铺满空白擦掉已有内容。

### L11 `layout`（14 / 13）

`margin` / `axis` / `grid` / `legend` / `title` / `layout`（公共类型与 `format_tick`）/
**`sink`（布局落笔的抽象出口）**。

`sink` 是这一层最关键的设计：轴、网格、图例、标题的**布局决策只应有一份**，
但落笔目标有两种——`canvas::Canvas`（字符格）与 `Scene`（矢量 IR）。
`Sink` 用语义接口消掉分叉（下面是**示意**，精确签名见 `include/termchart/layout/sink.hpp`；
两个实现分别在 `layout/canvas_sink.hpp` 与 `chart/scene_sink.hpp`）：

```cpp
class Sink {
    virtual void put(...);   // 单格字符：角、刻度钩
    virtual void text(...);  // 一段文本，起点左上格
    virtual void line(...);  // 语义线：实线/虚线
};
// 线画成 ─ 还是盲文点，由 sink 决定，不由布局决定
```

> 若没有 `Sink`，"同一个刻度在 canvas 与 Scene 里算出不同列"是迟早的事——
> `canvas/scene_renderer.hpp` 开头就记着这条教训。

---

## 6. 逐层职责（L12–L22）

### L12 `chart`（83 / 81）、`chart3d`（4 / 1）、`chart4d`（2 / 1）

- `chart/` 根头：`chart`（基类）、`context`（绘制上下文）、`dataset`、`series`、`registry`（**图种注册表**）、
  `hit_region`、`sparkline`、`scene_sink`、`scene_animation`、`animation`。
- 9 个子图族：`cartesian` / `financial` / `flow` / `geo` / `hierarchical` / `indicator` / `polar` / `statistical` / `text`。
- `text/table.hpp`：`Table : Chart`，把表头/单元格排成文本，`to_scene()` 只产出 `TextOp`——
  **表格不是独立层，它就是 chart 的一个图种**。
- 边界：
  - **禁止 include `render`**（登记边）。要让图表上屏，走两条合法路径：
    `chart → canvas_sink → canvas::Canvas`（终端字符格）或 `chart → scene_sink → Scene`（矢量）。
  - chart 可以用 `scale`、`data`、`layout`、`scene`，因为都在 L11 及以下。

### L13 `graph`（46 / 44）

根头：`graph`、`node`、`edge`、`attributes`、`port`、`arrow`、`label_place`、`crossing`、`wiregrid`。
子目录：`shape/`（轮廓）、`layout/`（网格与分层布局，含 sugiyama）、`route/`（直线 / 正交）、
`diagrams/`（flowchart / state_machine / mindmap / orgchart 等端到端渲染）。

- 边界：不认识 chart（同级，靠 `graph` 独立渲染），也不认识 backend。
- 两条实战硬约束（源于真实 bug）：正交路由方向必须由**两框相对位置**决定，不能按锚点距离；
  节点框必须**先登记进 `WireGrid` 当障碍**再路由，否则折线穿框。

### L14 `render`（5 / 5）

`renderer`（PIMPL，持 prev 状态 + `diff` + `damage`）、`sgr`、`diff`、`damage`、`compositor`。

- **`render/sgr.hpp` 是全库唯一 SGR 生成点**：实时路径与 snapshot 后端都调它。
  `append_style`（完整序列：未设的前景/背景会发 `39`/`49`）与 `append_style_delta`（只发变化部分）决定每帧字节量。
  **任何地方不许再拼一套 SGR。**
- 三条下游路径在此分野（写后端前必须先确定输入是哪一种）：

| 路径 | 输入 | 模块 | 特性 |
|---|---|---|---|
| 终端实时 | `CellBuffer` | `render/renderer`（diff + damage） | 增量字节流，只生成不写 stdout |
| snapshot 导出 | `CellBuffer` | `backend/snapshot` | 一次性、无 diff、无 prev |
| vector 导出 | `Scene` | `backend/vector` | SVG |
| structured 导出 | `Document` | `backend/structured` | HTML / Markdown |

- 边界：**禁止 include `interaction`**（登记边，保持单向）。

### L15 `interaction`（22 / 18）

`input`、`input_parser`、`key`、`mouse`、`event`、`hit_test`、`dispatcher`、`focus`、`route`、
`spatial_index`、`selection`、`select`、`highlight`、`zoom`、`pan`、`brush`、`crosshair`、`tooltip`、
`legend_toggle`、`immediate` + `detail/`。

- 解析 ANSI / UTF-8 / SGR / 鼠标字节流 → 语义事件 → 命中测试 → 分发到焦点链。
- 边界：可以 include `render`，但 `render` 不许回头依赖它。

### L16 `backend`（16 / 15）

`backend.hpp`（统一 `Backend` 接口：`begin` / `end` / `bytes`）+ 三个子物种：
`snapshot/`（ansi / text / html_pre / json）、`vector/`（svg）、`structured/`（html / markdown）。

- **三物种按输入类型钉死**：CellBuffer 只能进 snapshot，Scene 只能进 vector，Document 只能进 structured。
  想"换输出格式"不是换后端实现，而是换 IR。
- 边界：**禁止 include `chart`**（登记边）；`backend > render` 被收窄为 `snapshot/ansi_backend > render/sgr` 一个文件对。

### L17 `dsl`（15 / 15）

`lexer`、`parser_base`、`ast`、`dsl_registry`、`mermaid{,_flow,_class,_state,_sequence}`、
`graphviz_dot`、`d2`、`plantuml`、`table_markdown`、`css`、`csv_sniff`。

- 文本图语言 → `Graph` / `Chart` / `Document`。可扩展性靠 `dsl_registry`：新增语言 = 注册一个 parser，核心零改动。

### L18 `widget`（29 / 22）

`widget`（基类）、`container`、`panel`、`screen`、`dock`、`vbox`、`hbox`、`grid_layout`、
`scroll`、`border`、`controls`、`progress_bar`、`text_area`、`log_view`、`tree`、`select`、
`data_table`、`markdown`、`sparkline`、`toast`、`immediate_widget`、
`reactive`、`binding`、`style_sheet`、`styles`、`theme{,_dark,_light,_mono}`。

- 终端控件树 + 布局 + 反应式绑定；`data_table` / `log_view` 直接吃 `chart` / `data` 的结果。

### L19 `plugin`（4 / 4）

`plugin`（`Plugin` 基类 + **`PluginRegistry`**）、`manifest`、`loader`、`dynamic`（`DynamicLibrary`）。

- 注册模型：`instance()` 一律 **function-local static**；注册的唯一安全时机是 **`App` 构造之前**，
  `App` 构造时冻结浅拷贝快照。运行期注册 = 未定义行为。
- 取向是 **fail-loud**：显式请求的插件/后端缺失则报错，不静默降级（仅"可选扩展"适用，核心终端栈永不失败）。

### L20 `app`（9 / 9）

`app`、`config`、`loop`、`post`（跨线程投递）、`worker`、`headless`、`immediate_app`、`test_pilot`、`animation`。

- 事件循环 + 线程编排 + 无头测试驾驶（`test_pilot` 让交互流程可在 CI 里跑）。

### L21 `api`（6 / 6）与 `autoviz`（10 / 8）

- `api`：`quick`（**一行出图** `plot` / `scatter` / `bar`）、`chart`、`opts`、`print`、`export_image`、`autoviz_plot`。
  `init_core()` 用 `std::call_once` 做一次全局初始化。
  一行出图的真实链路：`DataFrame/Series → Canvas（先量尺寸出 scene/canvas）→ chart → Renderer → stdout`。
- `autoviz`：`features` / `semantic` / `domain` / `time_parse` / `candidate` / `score` / `router` / `engine`。
  与 `api` **同层**（L21），所以 `api/autoviz_plot.hpp` 可以合法调用它（同层放行）。

### L22 `gui`（4 / 4）——平行栈的桥头堡

`font`、`scene_renderer`、`cells`、`hover_chart`。

- `font`：TTF 优先（L06 `font/parse/ttf_font` 提供解析，经 `font_face` 门面），失败回落内置 **5×7 点阵**；无 hinting、
  无 CFF/可变字体；**advance 恒等于 cell_w**（GUI 与终端共用同一套度量语义）。
- 并列顶层库 `include/termchart_gui/`（37 头，header-only）：`layout` / `widget_tree` / `native_loop` /
  `backend_tk` / `render` 等自有一份——**这是刻意的重复**，因为 GUI 的 `layout` / `widget` 语义与终端不同，
  强行共用会把终端字符格语义泄漏进 GUI。
- 六种原生后端在 `plugins/gui_{win32,tk,qt,x11,cocoa,jni}`，均为完整实现，默认 OFF 只因外部运行时依赖。
- 边界：**禁止 include `canvas` / `term` / `app`**（登记边）。要位图就走 `color::resolve` + `media/image/convert`。

---

## 7. 中枢机制：跨层协作的六条主线

### 7.1 CellBuffer 是中枢，不是"某个后端的缓冲"

`core::CellBuffer` 被三条路径同时消费（实时渲染、snapshot、命中测试），因此它必须只依赖 `core`。
它持堆资源 → **禁止进 `Arena` 帧分配器**；`span<Cell>` 一旦 `resize` 即失效。

### 7.2 SGR 单点 + 增量协议

`render/sgr.hpp` 唯一生成；`Renderer` 保存 prev 状态并只输出 `append_style_delta` 的差量。
好处不是省字节，而是**减少终端解析转义序列的抖动**（TTY 上闪烁与吞吐的主因）。

### 7.3 布局决策单点：`layout::Sink`

见 L11。轴/网格/图例/标题的几何只算一次，落笔目标由 sink 决定。
新写后端时若发现"要重算刻度位置"，说明接错了层——应该实现一个 `Sink`，而不是复制布局代码。

### 7.4 错误模型：`Result` / `Status`，不抛异常

- 只回报成败 → `Status`（= `ErrorCode`）；需要带值 → `Result<T>`。
- `value()` 在错误态是**调用方 bug**，实现里抛异常（放在 `.cpp`，避免头文件膨胀与 `<stdexcept>` 传染）。
- 解析器（`ingest` / `dsl`）一律"诊断列表 + 最佳努力返回"，不因一行坏数据丢弃整表。

### 7.5 平台隔离：公开头零 `#ifdef`

`term/terminal.hpp` 是终端状态唯一持有者，构造不动任何东西；`enter()` 按选项逐项启用并记录已生效项，
析构（含异常展开）按相反顺序精确回滚。所有平台差异落在 `src/term/*_posix.cpp` / `*_win32.cpp`，
路径通过 `src/term/platform_internal.hpp`（以 `src/...` include，构建时把仓库根加入 PRIVATE include）。

### 7.6 注册表统一模式

`chart/registry`、`scale/registry`、`raster/registry`、`dsl/dsl_registry`、`plugin/PluginRegistry`
共用同一套语义：**静态注册函数 + function-local static 单例 + 构造期冻结**。
好处是"新增图种/刻度/光栅后端/DSL/插件"都不改核心；代价是注册必须发生在编排开始之前（`App` 构造前）。

---

## 8. 数据链路：从字节到像素的一条完整竖切

```
io / ingest          data               scale          chart           layout      canvas / scene      render / backend
─────────────▶  ─────────────▶  ──────────▶  ─────────▶  ────────▶  ──────────────▶  ──────────────▶
csv/json/...    DataFrame/      数据域→视觉域  图种+数据集   轴/网格/图例/标题   CellBuffer/Scene   SGR 字节 / SVG / HTML
excel/parquet   DataArray<T,R>  线性/对数/时间   (to_scene)    (经 Sink 落笔)      (braille/halfb)    (唯一 SGR 出口)
```

每一个箭头都是**向下**的（层号递减或持平），因此这条链路可以被任意一层截断复用：

- 只想要数值统计 → 到 `data` 为止（L4）。
- 只想要矢量图 → 到 `scene` 为止（L4）再交给 `backend/vector`（L16）。
- 只想要终端图 → 到 `render`（L14）把字节流交给调用方。
- 只想在终端里显示一张 PNG/WebP → `media`(L5) → `protocol`(L9) → 终端。

---

## 9. 物理布局与生成物治理

### 9.1 同路径同名

`include/termchart/**` 与 `src/**` **严格同路径同名**，一个头一个 `.cpp`（基类也要有 cpp 放虚表锚点）。
例外只有 `cmake/header_only.txt` 列出的纯头——**该清单是唯一真源**，当前 377 头有同名 cpp、其余走纯头清单。

新增头必须同步做全套：CMake 引用、`src/` 同名实现（或登记 header_only）、单元测试、自洽性校验。

### 9.2 生成物禁手改

| 生成物 | 生成器 |
|---|---|
| `include/termchart/detail/{unicode,grapheme,braille,turbo}_*.hpp` | `gen_unicode_tables` / `gen_grapheme_tables` / `gen_braille_table` / `gen_turbo_dat` + `gen_turbo_table` |
| `结构.md` 附一 / 附四、`docs/reference/module_matrix.md` | `gen_module_graph`（从 `TermchartModules.cmake` 读） |
| `single_include/termchart.hpp` | `gen_single_header` |
| `include/termchart/termchart_full.hpp` | `gen_full_header` |
| `tests/golden/**` | `gen_golden`（置 `TERMCHART_UPDATE_GOLDEN=1` 由 `golden_runner.cpp` 写） |
| `docs/.../gallery`、`docs/api` | `gen_gallery`（需已构建二进制，**刻意不进 `check_generated`**）/ `gen_api_docs` |

`--check` 返回非零 = 生成物与生成器不一致，**只能重跑生成器**，不得手改产物。

### 9.3 三个护栏 + 一个一致性检查

```powershell
cmake --build --preset ninja --target check_all      # 分层 + 纯头清单 + 生成物
cmake --build --preset ninja --target check_headers  # 每个头单独编译（防隐含依赖）
python tools/check_layers.py                         # 单独跑分层
python tools/check_header_only.py                    # 单独跑纯头清单自洽
```

| 护栏 | 抓什么 | 实测 |
|---|---|---|
| `check_layers` | 11 条禁止边 / 1 条收窄边 / 层号倒挂 | 通过 |
| `check_header_only` | "没有同名 cpp 的头"是否都已登记 | 377 有源 + 其余纯头，通过 |
| `check_headers` | 每个头能否**单独**编译（隐含依赖） | 544 头全过 |
| `check_generated` | single_include / 结构.md / detail 表是否与生成器一致 | 通过 |

`check_headers` 是这三者里最有价值的：它抓的是"靠别的头间接包含才编译通过"的隐性依赖。
本轮实测就抓出两例——`sort.hpp` 用了 `reduce.hpp` 私有的 `detail::axis_shape`、`clip/where` 用了 `binary.hpp` 的 `detail::norm_scalar`，
两者都因缺少 include 而在独立编译时失败。**共享的 detail 工具必须下沉到 `data/utils/data_algo_aux.hpp` 这类公共头**。

---

## 10. 常见违规与踩坑（DAG 视角）

1. **在 `chart/` 里 include `render/`** —— 两条登记禁止边之一。要上屏走 `canvas_sink` 或 `scene_sink`。
2. **`backend/*` 里出现具体 chart 类型** —— 导出只认 IR。需要新格式 = 新 IR 消费者，不是给 chart 加 `save_*`。
3. **给 snapshot 后端重写 SGR** —— 统一走 `render/sgr.hpp`（收窄边只为此开了 `ansi_backend > sgr` 一个口子）。
4. **在公开头里加平台 `#ifdef`** —— 走 `src/term/*_posix.cpp` / `*_win32.cpp`。
5. **以为同层不能互相 include** —— 实际判定是 `dst > src` 才违规，同层放行（`chart → chart3d`、`api → autoviz` 都合法）。
6. **写 `#include <termchart/...>`（尖括号）** —— 分层校验能过，但**单头生成器不内联**，
   后果是 `single_include` 与真头重复定义（`examples/42` 直接炸）。库内一律用引号。
7. **新增模块忘记登记 `TERMCHART_MODULE_LAYERS`** —— `check_layers.py` 立刻 `KeyError`。
8. **新增纯头忘记登记 `cmake/header_only.txt`** —— `check_header_only` 报"多出/缺失"。
9. **头之间靠间接包含** —— `check_headers` 会红；共享工具下沉到公共辅助头，别放在某个功能头里。
10. **改了公开头没重生成 `single_include`** —— `check_generated` 红。
11. **在 `App` 运行期注册插件/scale** —— 注册表构造期冻结，运行期注册是未定义行为。
12. **在 `CellBuffer` 里漏填续接格** —— 渲染器不会替你推断，宽字形右半边会被补空格覆盖。

---

## 11. 新增一个层/模块的标准动作（SOP）

```text
1. cmake/TermchartModules.cmake
   ├─ TERMCHART_MODULE_LAYERS  加 "<name>=<layer>"
   └─ 需要的话加禁止边 / 收窄边 / 路径例外
2. mkdir include/termchart/<name>  src/<name>
3. 每个头写 src/<name>/<同名>.cpp（有实现的）；纯头登记 cmake/header_only.txt
4. 写 tests/unit/<name>/… 并在 tests/CMakeLists.txt 注册
5. python tools/check_layers.py         # 层号/边合法
   python tools/check_header_only.py    # 纯头清单自洽
   cmake --build --preset ninja --target check_headers   # 每头独立编译
6. cmake --build --preset ninja --target generate_all    # 重生成 single_include / 结构.md / 图
7. ctest --preset ninja                                  # 全量回归
8. single_include 与公开头改动必须**同一笔提交**，否则护栏在 CI 上红
```

---

## 12. 与《多层扩容结构文档.md》的勘误对照

那份扩容稿是**设计意图**（其中目录树是示意性的），本节把它逐条落到真实实现上——
左列是稿中写法，右列是代码现状；标"未采用"的表示该设计从未进入代码。

| 稿中写法 | 真实 |
|---|---|
| `L06_font/`（FreeType + HB 子模块） | **已落地** `font`(L6)：`font/parse/ttf_font` 负责解析，`font_face` / `font_set` / `font_database` 负责门面、回退链与发现；**未采用** FreeType/HarfBuzz 依赖（HarfBuzz 计划作可选插件，见 `plugin/shaper_plugin`） |
| `L08_text_shaping/`（`ITextShaper` / `InlineBox` / `Hiragana`/`CJK`/`Korean` shaper） | **已落地基本形态**：`ITextShaper` 契约 + `script_analyzer`（run/基础方向）+ `basic_shaper`（逐字形 + UPEM 度量）+ `shape_pipeline`（归并）+ `shape_cache`（LRU）；仍无连写、无 hinting、无 CFF/可变字体，`InlineBox`/`TextFlow` 未落地 |
| `L10_canvas/`（`LazyCanvas` / `CanvasGrid` / `composite`） | `canvas`(L10) 存在，但无 `LazyCanvas`；真实是 `canvas/{canvas,clip,fill,layer,path,primitives,scene_renderer,transform}` |
| `L11_controller/`（`layout_box.hpp` / `layout_flow.hpp` / `table_solver.hpp` / `layout_adapter.hpp`） | `layout`(L11) 存在，14 头：`margin/axis/grid/legend/title/box/facet/annotation/label/label_avoid/auto_margin/reference/layout/sink`。`table_solver` 不存在（表格排版在 chart 内），"两种落笔目标"的真实解法是 **`layout::Sink`** |
| `L12_compression_engine/`（gpa 并入） | 真实在 **L5** `media/encoder/gpa`（bit_ops + metrics），且被路径级禁止边保护（`media/encoder` 不许反向依赖 image/video） |
| `L13_table/`（`TableChart::draw_table`） | 不存在独立层。真实是 `chart/text/table.hpp` 的 `Table : Chart`，`to_scene()` 只产 `TextOp` |
| `L14_ansi_serializer/`（`AnsiSerializer` / `AnsiStyle` OOP） | 真实是 **L14** `render/sgr.hpp` 的纯函数 `append_style` / `append_style_delta`，没有 serializer 类层次 |
| `L15_diff_renderer/`（`DiffRenderer` 独立层） | 与上一条**同层同模块**：`render/{renderer,diff,damage,compositor}`。序列化与增量不是两层 |
| `L17_scene_document/` | 严格错误：`scene` = **L4**、`document` = **L8**。它们远低于 chart，是 chart 的下游可依赖项，不是 chart 之后的产物层 |
| `L18_widget_dsl/` | 拆成两个模块：`dsl` = **L17**、`widget` = **L18** |
| `L19_application/` | `app` = **L20** |
| `L20_plugin_driver/` | `plugin` = **L19**；`gui` = **L22** |
| `L09_io_backend/`（bundled `AnsiBackend` 等） | `io` = **L2**（只做输入）；`backend` = **L16**（三物种，按 IR 钉死）；字节落盘在 `media/io` |
| `L04_scale_math/` + `data_ingest` | 四个模块：`math` = **L1**、`ingest` = **L3**、`scale` = **L3**、`data` = **L4** |
| `L05_canvas_grid/` | **不存在**。网格由三处分担：`canvas`（格坐标/裁剪）、`layout/grid`（刻度字符）、`raster`（像素） |
| `structure/` 目录 + `check_layers()` 脚本函数 | 真实是 `cmake/TermchartModules.cmake`（数据）+ `tools/check_layers.py`（判定，走 CMake target `check_layers`） |
| "Rich 无感优化"表 | 部分成立，但真实机制不同：增量渲染 = `sgr` delta + `diff`/`damage`；稀疏存储 = `CellBuffer` 侧面表；脏重绘 = `damage` 区域；逻辑/物理格分离 = `wcwidth` + 续接格 |
| 插件平权 / fail-loud | 成立，落点为 `plugin/PluginRegistry` + 各模块 `registry`，构造期冻结、缺失显式报错 |

---

## 13. 尚未闭合的缺口（诚实清单）

本文只描述**已经存在**的结构。以下为已知缺口，不要从本文反推"已实现"：

- **文本整形（shaping）**：`text_shaping`(L8) 已开工——run 切分/基础方向、`ITextShaper` 契约、`basic_shaper`（逐字形 + UPEM 度量）、LRU 缓存已落地；仍无 HarfBuzz 级连写（阿拉伯文/印度语系），CJK 直立变体未做。
- **独立字体层**：已存在（L6 `font`）。所有字体格式解析统一进 `font/parse/`（当前只有 `ttf_font`），上层入口是 `FontFace` / `FontSet`。
- **PDF 导出**：已落地 `backend/vector/pdf_backend`（PDF 1.4，真彩 `rg`/`RG`；文本默认走标准 Helvetica 不嵌字体，可选 `text_outline` 把 TTF 字形转矢量路径做到自包含；单页，ArcOp 折线逼近、位图嵌入未做）。
- **文档真值与代码同步**：`ROADMAP.md` 的「项目现状」节长期滞后；以本文与源码为准。
- **`chart` 内的老旧重复实现**：`chart` 分族演进过快，个别坐标换算在 `cartesian` 与 `context` 各留了一份，
  收敛方向是统一走 `scale`——尚未完成。

---

*本文档所有数字与路径可用以下命令复验：*

```powershell
python tools/check_layers.py
cmake --build --preset ninja --target check_headers
cmake --build --preset ninja --target check_generated
```
