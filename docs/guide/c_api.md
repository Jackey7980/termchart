# C ABI 与 Python 桥（termchart_capi）

`termchart_capi` 是 termchart 的**稳定 C ABI 适配层**：用不透明句柄 + POD 结构体 + `tc_value`
通用值载体，把 C++ 高层 API 暴露给 C，再让语言绑定（Python / Java / Rust 三套均已落地）包壳。
暴露面不只是「一行出图」那一层：文本与样式、图表 71 个图种、AutoViz、容错数据读取、图像与
多帧编码、终端内联协议、关系图与时序图、文档块、终端控制、自绘画布与增量渲染、输入解析与
命中测试、更多导出物种、3D/4D，全部收成同一套「句柄 + 属性通道 + 两段式缓冲」范式。它不抛
C++ 异常过边界、不跨 ABI 传 `std::string`——详见 [FFI / 语言桥方案](../design/ffi_plan.md) §1。

设计约束决定了一条铁律：**C 头骨架与函数签名只增不改，新增配置项 = 加枚举值 + 一个 switch**，
已编译的调用方与语言绑定不受影响。

## 1. 构建与链接

`termchart_capi` 提供两个目标：共享库 `termchart_capi` 与静态库 `termchart_capi_static`，
两者都连带核心 `termchart` 一起编出：

```sh
cmake --preset ninja
cmake --build --preset ninja --target termchart_capi_static   # 静态链接
cmake --build --preset ninja --target termchart_capi          # 动态链接
```

产物（路径因平台/生成器而异）：

- 头：`libs/capi/include/termchart_capi.h`
- 静态库：`<build>/libs/capi/libtermchart_capi_static.a`（MinGW）/ `termchart_capi_static.lib`（MSVC）
- 共享库：`<build>/libs/capi/libtermchart_capi.dll`（MinGW）
- 依赖：须同时链接核心库 `termchart`

C 侧使用（静态链接）：

```c
#include "termchart_capi.h"
/* 编译： -I libs/capi/include  -L <build>/libs/capi  -ltermchart_capi_static -ltermchart */
```

## 2. C 快速上手

```c
#include "termchart_capi.h"
#include <stdio.h>

int main(void) {
    tc_init();                                   /* 幂等初始化（可重复调用） */

    static const double x[] = {1,2,3,4,5};
    static const double y[] = {5,3,4,2,6};

    tc_error_handle err = NULL;
    tc_chart_handle c = tc_chart_create("line", &err);
    tc_chart_add_points(c, x, y, 5);

    tc_plot_opts opts = {0};                     /* 全部 0 = 取库默认 */
    opts.width = 60; opts.height = 16; opts.title = "demo"; opts.show_legend = 1;

    char* ansi = NULL;
    if (tc_chart_render_ansi(c, &opts, &ansi, &err) != TC_OK) {
        char msg[256]; tc_error_message(err, msg, sizeof msg);
        fprintf(stderr, "render failed: %s\n", msg);
        tc_error_free(err);
    } else {
        printf("%s", ansi);                       /* UTF-8 + 真彩 SGR */
        tc_free_string(ansi);
    }
    tc_chart_free(c);
    return 0;
}
```

`tc_plot_opts` 里的 `width/height/title/show_legend/depth` 属于「展示」属性，按次传；
只有「模型」属性（域、刻度、零线、轴标签）走下面 §4 的属性通道。

## 3. 图表创建与数据形状

### 3.1 通用创建入口

图种不是「一个图种一个工厂函数」——C 面用**一条通用入口**覆盖全部已登记图种：

```c
tc_error_handle err = NULL;
tc_chart_handle c = tc_chart_create("hist", &err);   /* kind 字符串；未知名返回 NULL */
```

`tc_chart_kinds` 用两段式枚举当前可用 kind（空格分隔、字典序），绑定/CLI 据此发现能力，
不硬编码列表：

```c
uint64_t need = 0;
tc_chart_kinds(NULL, 0, &need, &err);                /* 问长度 */
char* names = malloc(need);
tc_chart_kinds(names, need, &need, &err);            /* 取全部 */
/* names = "line scatter streamgraph ... corr pca parallel" */
```

建图只有 `tc_chart_create` 一条路，没有 per-kind 工厂函数。

### 3.2 七种数据形状（全部 71 图种）

每个图种属于且仅属于一种数据形状，决定用哪个入口灌数据；形状不匹配显式报
`TC_ERR_UNSUPPORTED`，不静默丢弃。**只有 7 个数据入口，函数数不随图种增长**：

| 形状 | 数据入口 | 图种 |
| --- | --- | --- |
| **Series**（多系列） | `tc_chart_add_series` | `line` `scatter` `streamgraph` `stream` |
| **Points**（单条 `(x,y)`） | `tc_chart_add_points` | `area` `step` `heatmap` `regression` `polar_line` `polar_heat` |
| **Values**（值 + 标签） | `tc_chart_set_values` / `add_bar` | `bar` `pie` `donut` `rose` `radar` `polar_bar` `hist` `sparkline` `autocorr` `distribution` `ecdf` `seasonal` `qq` `wordcloud` `tag_cloud` `progress` `drawdown` `kagi` `point_figure` `renko` |
| **Records**（行式 double，按列语义解释） | `tc_chart_set_matrix` | `contour` `corr` `mosaic` `violin` `pca` `parallel` `candlestick` `bubble` `errorbar` `boxplot` `bullet` `dumbbell` `gantt` `waterfall` `forest` `funnel` `yield_curve` `bland_altman` `roc` `survival` `volume` `depth` `tile_grid` `hexbin` `ridgeline` |
| **Scalar**（单值） | `tc_chart_set_scalar` | `gauge` `progress_ring` `star_rating` `thermometer` `status_light` |
| **Tree**（扁平 parent/name/value） | `tc_chart_set_tree` | `treemap` `sunburst` `icicle` `dendrogram` `pack` `tree_view` |
| **Text**（字符串矩阵 / GeoJSON / 区域） | `tc_chart_set_text` / `tc_chart_set_regions` | `table` `gauge_kpi` `choropleth` `dot_density` `geo_map` |

**Records 的列语义**（各图种按列数解释，超出列忽略、不足补 0）：
`candlestick` `[open,high,low,close]`、`bubble` `[x,y,r]`、`errorbar` `[x,y,y_lo,y_hi,x_lo,x_hi]`、
`boxplot` `[lo,q1,med,q3,hi,outliers...]`、`bullet` `[value,target,b1,b2,b3]`+label、
`dumbbell`/`gantt` `[a,b]`+label、`waterfall` `[value,is_total]`+label、
`forest` `[estimate,lower,upper]`+label、`funnel` `[value]`+label、
`yield_curve`/`bland_altman`/`roc`/`survival`/`volume` 各 2 列、`depth` `[bid_p,bid_q,ask_p,ask_q]`、
`tile_grid` `[col,row,value]`+label、`hexbin` `[x,y]`、`ridgeline` 每行一组变长 values。

> `heatmap` 虽有 "map"，输入是散点 `(x,y)`；真正的二维场是 `contour`。图种可能随版本增加，
> 以 `tc_chart_kinds` 的输出为准。

**多系列**（Series 形状）：`tc_chart_add_series` 一次传 `count` 条、点集一次性构造，不经逐点
setter；每条可带 `name`（图例）与 `color`（`tc_color`，`kind=TC_COLOR_NONE` 走默认色）：

```c
tc_series s[2] = {
    { .name="sq",  .x=x, .y=y1, .n=5 },
    { .name="lin", .x=x, .y=y2, .n=5 },
};
tc_chart_add_series(c, s, 2, &err);              /* append 语义，批量非法则整批回滚 */
```

**矩阵**（Matrix 形状）：行指针数组 + 行列数，标签可选：

```c
const double* rows[] = {row0, row1, row2};        /* 每行为 col_count 个 double */
const char* rlab[] = {"a", "b", "c"};
tc_chart_handle corr = tc_chart_create("corr", NULL);
tc_chart_set_matrix(corr, rows, 3, 3, rlab, 3, NULL, 0, &err);
```

### 3.3 可扩展架构（维护成本）

C 面的图种与编码格式字符串都走**注册表**：`media::EncoderRegistry` / `MuxerRegistry` 是名字的
唯一真源，`image_name_from_registry` 据此校验格式名，未知名字显式报错。内置编码器通过
`register_all_builtin_codecs()` 显式登记（规避静态链接死链），新增格式只需加一个薄适配器并登记，
C 头签名不动。

图表侧的能力集中在 `kind → {工厂, 数据灌入器, 数据形状, 能力位, 图例方式}` 表：
同形状图种共享 applier 模板，新图种通常**只加一行表项**——C 头、渲染层、属性通道都不动。
专属 C++ 结构（K 线 `Ohlc`、箱线 `BoxStats`、层次树 `HierNode`、地理 `GeoRegion` 等）也已通过
7 种通用数据形状覆盖；新增图种同样只需在表里加行，无需新增 C 入口函数。

## 4. 模型属性通道

配置项不再「一个配置一个函数」（那会让函数数 = 图种 × 配置项，且每加一项都要改头、改实现、
改每个语言绑定），而是收成一条通道：

```c
tc_value v = {0};                                 /* 零初始化 = 未设置 */
v.kind = TC_VAL_DOUBLE_ARRAY; v.p = (const double[]) {0, 18}; v.n = 2;
tc_chart_set_prop(c, TC_PROP_Y_DOMAIN, &v, &err); /* 折线/柱状：固定纵轴域 */
```

`tc_value` 的取值（`kind`）：

| kind | 字段 | 说明 |
| --- | --- | --- |
| `TC_VAL_NONE` | — | 清除该属性（恢复默认） |
| `TC_VAL_BOOL` | `i` | 0 / 非 0 |
| `TC_VAL_INT` | `i` | |
| `TC_VAL_DOUBLE` | `d` | |
| `TC_VAL_STRING` | `s`, `n` | UTF-8；`n=0` 时按 `strlen(s)` |
| `TC_VAL_DOUBLE_ARRAY` | `p`, `n` | 数组首地址 + 元素个数 |

属性表（**只增不改**；不支持该属性的图种返回 `TC_ERR_UNSUPPORTED`）：

| 属性 | kind | 适用图种 / 语义 |
| --- | --- | --- |
| `TC_PROP_Y_DOMAIN = 1` | DOUBLE_ARRAY(2) | 折线/柱状：`{lo, hi}`，要求有限且 `hi>lo`；柱状须自行把 0 并进域 |
| `TC_PROP_AUTO_DOMAIN = 2` | BOOL | 折线/散点（柱状恒自动域 → Unsupported） |
| `TC_PROP_INCLUDE_ZERO = 3` | BOOL | 折线/散点，仅 AUTO_DOMAIN 开启时生效 |
| `TC_PROP_EMPHASIZE_ZERO = 4` | BOOL | 仅折线：强调零线 |
| `TC_PROP_SHADE_NEGATIVE = 5` | BOOL | 仅折线：负区阴影 |
| `TC_PROP_X_TICKS = 6` | DOUBLE_ARRAY | 折线：显式 x 刻度（时间轴）；空数组恢复自动 |
| `TC_PROP_X_LABEL = 7` | STRING | **X 轴标签**（见 §5） |
| `TC_PROP_Y_LABEL = 8` | STRING | **Y 轴标签**（见 §5） |

## 5. 坐标轴标签

轴标签属 **Dataset 语义**，不在 C++ 核心 `Chart` 的渲染契约里——所以这一能力在 **C-ABI 层
后置绘制**，不污染 C++ 核心基类，ABI 也不变（只是多了两个 `tc_chart_prop` 枚举值）。

两条渲染路径各用各的方式把标签贴进「预留边距」，不与图本身重叠：

- **Canvas 路径（ANSI / PNG）**：用 `render::Compositor` 把「图」与「轴标签」分层合成到
  预留的上下/左右边距里，互不覆盖。
- **SVG 路径**：在矢量 `Scene` 里追加 `TextOp` 画标签；因为 `Scene::bounds()` 不统计 `Text`
  （autofit 的 `viewBox` 据此定），用**零长 `LineTo` 的极值角撑开包围盒**，标签就落进框内、
  不被裁。

> **已知约定**：Y 轴标题在 SVG 中逐字符**纵向排布**（SVG 无文本旋转）；Canvas（终端/位图）
> 中也是纵向堆叠。X 轴标签横向居中置于图下方。

C 示例：

```c
tc_value v = {0};
v.kind = TC_VAL_STRING; v.s = "Time";
tc_chart_set_prop(c, TC_PROP_X_LABEL, &v, &err);
v.s = "Value";
tc_chart_set_prop(c, TC_PROP_Y_LABEL, &v, &err);
```

Python 示例（见 §7）：

```python
c.set_prop("x_label", "Time")
c.set_prop("y_label", "Value")
```

清除标签：`set_prop` 传 `TC_VAL_NONE` 即可。

## 6. 导出 SVG / PNG

大对象导出走**两段式缓冲**——库不分配内存、不跨 ABI 传 `std::string`：

1. 先传 `cap=0`（buf 可为 `NULL`）→ `*out_len` 回写所需字节数；
2. 再按 `*out_len` 分配缓冲重新调用 → 写入并再次回写实际长度。

```c
tc_plot_opts opts = {0}; opts.width = 80; opts.height = 24;

uint64_t len = 0;
tc_chart_to_svg(c, &opts, NULL, 0, &len, &err);   /* 问长度 */
char* buf = malloc(len);
tc_chart_to_svg(c, &opts, buf, len, &len, &err);   /* 写 */
/* buf 现在是完整 SVG 文本（UTF-8） */
free(buf);
```

`tc_chart_to_png` 同款两段式，返回 PNG 字节流（链路全在核心内：
`Canvas → CellBuffer → gui::render_cells_to_bitmap → termchart::media::image::encode(Png)`，不牵任何 GUI
窗口后端）。`opts->width/height` 在 PNG 路径里表示**格数**（默认 80×24），每格像素与底色取
`gui::CellBitmapOptions` 默认（9×16、深色底）。

> **ANSI 返回串的字节约定**：`tc_chart_render_ansi` / `tc_graph_render_ansi` / `tc_seq_render`
> 给出的字节流行尾是 CRLF，**末尾也带一个 CRLF**，可连续调用并直接拼接；早期版本末行
> 无行尾，两张图会并到同一物理行。绑定层写 stdout 必须按字节写：Windows 文本模式会把
> `\n` 再翻成 CRLF，落盘得 CR CR LF，编辑器里表现为「空格行 + 空行」交替。C 侧用
> `tc_chart_print` 或 `api::write_stdout`，Python 侧用 `sys.stdout.write()` 且
> `sys.stdout.reconfigure(encoding="utf-8", newline="")`。网格中间的空格是固定列宽
> 画布的留白（竖线只画在刻度列），标题覆盖在网格上也会盖掉几格，均属正常布局。

## 7. Python 绑定（`termchart_capi` 包）

基于本 C ABI 的纯 ctypes 封装，**无需编译扩展**（只要构建好 C 库、运行时能被加载即可）。
它的 API 与 C 一一对应：

```python
from termchart_capi import Chart, kinds

print(kinds())   # 发现当前 C 库登记的全部图种（元组，随版本增长）

with Chart("line") as c:
    c.add_series([1, 2, 3, 4, 5], [5, 3, 4, 2, 6], name="a", color=(255, 140, 0))
    c.add_series([1, 2, 3, 4, 5], [2, 3, 5, 7], name="lin", color=6)  # 6 = ANSI16 cyan
    c.set_prop("y_domain", (0, 18))          # 模型属性（元组 → DOUBLE_ARRAY）
    c.set_prop("x_label", "Time")            # 字符串属性
    c.set_prop("y_label", "Value")

    print(c.ansi(width=60, height=16, title="demo", show_legend=True))
    open("out.svg", "w").write(c.to_svg(width=60, height=16))
    png: bytes = c.to_png(width=60, height=16)   # 返回 PNG 字节；传 path= 可直接落盘

with Chart("corr") as c:                      # 矩阵形状图种
    c.set_matrix([[1, .8], [.8, 1]], row_labels=["a", "b"])
    print(c.ansi(width=40, height=12))
```

要点：

- `Chart(kind)` 的 `kind` 是图种字符串（见 `kinds()` 或 C 侧 `tc_chart_kinds`），经 C 通用入口
  创建；未知名抛 `TermchartError`。当前支持全部 **71 个**图种，见 §3.2 的表。
- `add_series(x, y, name=None, color=None)`：**Series** 形状。`add_points(x, y)` 是单条无名系列
  的简写（兼用于 Points 形状）。`color` 可为 RGB 三元组 `(r,g,b)` 或 ANSI16/256 索引整数；
  `None` 走默认色。
- `add_values(values, labels=None)`：**Values** 形状（bar/pie/hist/wordcloud/renko …）。
- `set_matrix(rows, row_labels=None, col_labels=None)`：**Records** 形状（矩阵与 19 个专属结构
  图种）；`rows` 为行优先二维序列，列语义见 §3.2。
- `set_scalar(value)`：**Scalar** 形状（gauge/progress_ring/star_rating/thermometer/status_light）。
- `set_tree(nodes)`：**Tree** 形状；`nodes` 为 `(parent_index, name, value)` 序列，parent=-1 为根。
- `set_text(rows, blob=None)`：**Text** 形状（table/gauge_kpi/geo_map）；`blob` 为 GeoJSON 文本。
- `set_regions(regions)`：**Region** 形状（choropleth/dot_density/geo_map）；`regions` 为
  `(name, value, [(x,y),...])` 序列。
- `set_prop(prop, value)`：
  - 模型属性（`y_domain` 等）传**元组/列表** → `TC_VAL_DOUBLE_ARRAY`；
  - 布尔属性（`auto_domain` 等）传 Python `bool` → `TC_VAL_BOOL`；
  - **字符串属性**（`x_label` / `y_label`）传 `str` → `TC_VAL_STRING`（非字符串会显式报错）。
  - 传 `None` → `TC_VAL_NONE`（清除）。
- 输出：`ansi(...)`（返回字符串）、`print(...)`（写 stdout）、`to_svg(...)`、`to_png(...)`
  （均可带 `path=` 直接落盘，否则返回内容/字节）。`width/height/title/show_legend` 为展示
  属性；`ansi/print` 另支持 `depth`（默认 `"truecolor"`）。
- 句柄式：用 `with` 或显式 `close()` 释放；同一对象可反复渲染。

### 7.1 一行出图与 AutoViz

模块级函数与 C 的 `tc_quick_*` / `tc_auto_plot*` / `tc_render_line` 一一对应，也就是 C++ `api::plot / scatter / bar / auto_plot` 的投影：

```python
from termchart_capi import plot, scatter, bar, print_chart, auto_plot, auto_plot_text

print(plot(x, y, title="demo", width=60, height=16))   # 返回 ANSI 字符串
print(scatter(x, y))
print(bar([3, 7, 5], labels=["a", "b", "c"]))
print_chart(x, y, kind="line")       # 直接写 stdout
auto_plot("data.csv")                # CSV / JSONL → AutoViz 选图 → stdout
auto_plot_text("a,b\n1,2\n3,4\n")    # 同引擎，输入改为内存文本
```

`plot / scatter / bar` 返回字符串（UTF-8 + 真彩 SGR），`auto_plot* / print_chart / print_line / hello` 写 stdout。**绑定层不自己拼 `Chart`**：系列名、配色、图例默认值必须与 C++ 逐字节一致，另拼一套会漂移。

### 7.2 容错数据读取 `DataFrame`

```python
from termchart_capi import DataFrame

df = DataFrame.parse('name,value\nA,"1,234"\nb,2\n')   # delimiter=0 自动嗅探，comment="#" 默认
df.shape                # (2, 2)
df.header(1)            # 'value'
df.cell_raw(0, 1)       # '1,234'（原文，不丢格式）
df.cell(0, 1)           # 1234.0（数值格给 float，其余给原文，不静默 NaN）
df.cell_kind(1, 1)      # 'numeric' / 'text' / 'empty' / 'invalid'
df.cell_flags(0, 1)     # ('comma',)，位名与 data::CellFlag 一一对应
```

数据面是 **fail-safe** 的：脏值保留原文并打标，整表不报错（与 `io/csv` 的 fail-fast 刻意不同）。

### 7.3 图像 `Image` 与多帧编码

```python
from termchart_capi import Image, encode_frames, detect_protocol

im = Image.load("logo.png")      # 文件；Image.decode(bytes) 解码内存字节；Image.create(w, h, ch) 新建
im.width, im.height, im.channels # 3 或 4
im.pixels()                      # 行紧致的 bytes（w*h*ch）
im.fill_rect(0, 0, 8, 8, 255, 0, 0, 255)
im.blit_over(src, dx, dy)        # source-over 叠加（src 需带 alpha）
im.scaled_to(w, h); im.with_alpha(128); im.without_alpha()
im.encode("png", quality=90)     # bytes（两段式缓冲）
im.save("out.webp", quality=90)  # 省略 format 时按路径后缀推断
im.to_protocol("kitty")          # 终端协议字节（不含光标定位）

encode_frames([im, im], format="gif", fps=25)   # 也支持 mp4 / av1（别名 ivf / avif）
detect_protocol()                # "kitty" / "iterm2" / "sixel" / "halfblock" / "none"
```

`Image` 背后就是 `termchart::media::image::Bitmap`，像素操作一一对应 C++ 同名成员。解码格式受构建开关限制：PNG / BMP 零依赖，JPEG / GIF / WebP 需 `TERMCHART_ENABLE_STB_IMAGE`，否则抛 `TermchartError(UNSUPPORTED)`。

### 7.4 关系图 `Graph` 与时序图 `SequenceDiagram`

```python
from termchart_capi import Graph, graph_from_text, sequence_from_text

with Graph("flowchart") as g:
    a = g.add_node("parse"); b = g.add_node("render")
    g.add_edge(a, b, "emit")
    g.set_prop("shape", "rounded"); g.set_prop("route", "orthogonal")
    print(g.ansi(width=60))

g = graph_from_text("graph TD; A-->B; B-->C", format="mermaid")  # format=None 时逐方言尝试
g.to_png("flow.png")

seq = sequence_from_text("sequenceDiagram\nA->>B: hi\nB-->>A: ok")
seq.render("ansi", width=60, height=20)
```

`Graph` 覆盖 12 个 `{Graph&, Canvas&, opts}` 图种（flowchart / state_machine / mindmap / orgchart / dag / dependency / er_diagram / knowledge_graph / social_network / uml_activity / uml_class / uml_usecase），刻意不含只画不布局的 `node_link` 与非「节点+边」模型（chord / sankey 等）。

### 7.5 文档 `Document`

```python
from termchart_capi import document

with document() as d:
    d.add_heading("报告", 1)
    d.add_paragraph("正文")
    d.add_code("int main() {}", "cpp")
    d.add_table(["k", "v"], [["a", "b"], ["1", "2"]])
    d.add_chart(c, width=60, height=16)  # 依赖 api::chart_to_scene；未迁移图种抛 UNSUPPORTED
    html = d.export("html", title="报告")
    d.save("report.md", "markdown")
```

HTML / Markdown 由 `backend::structured` 生成，与 C++ `examples/36` 逐字节相同。

### 7.6 终端 / 画布 / 增量渲染 / 输入

```python
from termchart_capi import Terminal, Canvas, Renderer, InputParser, Regions

with Terminal(raw_mode=True, alt_screen=True, mouse=True):
    pass                                   # 退出时精确回滚

cv = Canvas(80, 24)
cv.text(0, 0, "hello"); cv.line(0, 2, 79, 2, "*")
cv.polyline([(2, 4), (20, 4), (20, 10)])   # 拐角自动用 ┐，交叉自动用 ┼
r = Renderer("truecolor")
out = r.frame(cv)                          # 与上一帧比较，只发差量

p = InputParser()
for ev in p.feed(b"\x1b[<0;10;5M"):
    pass                                   # dict: kind / key / button / x,y / mods

regs = Regions()
regs.add_rect(0, 0, 10, 5, payload=1)
regs.hit(3, 3)                             # 按登记顺序自下而上返回 payload
```

模块级还有 `term_size() / term_size_from_env() / term_caps() / stdout_is_tty() / stdin_is_tty() / clipboard_set() / hyperlink() / hyperlink_close() / set_mouse()`。

### 7.7 3D / 4D 与更多导出

```python
from termchart_capi import Scene3D, chart_export, chart_to_image

s = Scene3D("scatter3d")                 # scatter3d / surface3d / wire4d
s.set_points([(x, y, z), ...]); s.set_view(30, 20, 45)
open("s.png", "wb").write(s.render("png"))

open("c.pdf", "wb").write(chart_export(c, "pdf"))   # 也支持 eps / latex / svg / png / html_pre / json
img = chart_to_image(c, width=60, height=16)        # 任意 Image 编码格式随即可用
```

PDF / EPS / LaTeX 依赖该图种已迁移到 `Scene`，否则 C 侧返回 `UNSUPPORTED`（不静默出空图）。

> 运行时依赖：加载 `termchart_capi` 共享库（Windows 上 `libtermchart_capi.dll` 须在
> `PATH` 或包旁；其它平台为 `libtermchart_capi.so/.dylib`）。

## 8. 错误处理

失败一律走 `tc_error_handle` + `tc_status`（非 0 = 出错类别），**不从函数直接抛错**：

```c
tc_error_handle err = NULL;
tc_status st = tc_chart_to_png(c, &opts, buf, cap, &len, &err);
if (st != TC_OK) {
    char msg[256]; tc_error_message(err, msg, sizeof msg);
    /* 处理 msg */
    tc_error_free(err);
}
```

状态码（`tc_status_code`，**只增不改**）：

| 码 | 含义 |
| --- | --- |
| `TC_OK = 0` | 成功 |
| `TC_ERR_INVALID_HANDLE` | 句柄为空或已释放 |
| `TC_ERR_INVALID_ARG` | 参数非法（长度不符、域退化、字符串属性传错类型 …） |
| `TC_ERR_RENDER` | 数据 / 渲染阶段失败 |
| `TC_ERR_NOMEM` | 内存不足 |
| `TC_ERR_IO` | 写 stdout / 文件失败 |
| `TC_ERR_BUFFER_TOO_SMALL` | 调用方缓冲不足：`*out_len` 回写所需长度 |
| `TC_ERR_UNSUPPORTED` | 该图种 / 该属性不支持：显式报错，不静默降级 |

## 9. 文本、样式与输出原语

C 面同时暴露"新手层"的文本入口，便于绑定层在没建 `Chart` 时也能一次性写彩色文本：

```c
tc_style st = tc_style_default();
st.fg.kind = TC_COLOR_RGB; st.fg.r = 255; st.fg.g = 140; st.fg.b = 0;
st.attrs = 1;                                  /* 1=Bold 2=Dim 4=Italic 8=Underline 16=Reverse */

tc_api_opts o = tc_api_opts_default();         /* unicode/newline/reset_at_end 默认 1 */
char* ansi = NULL;
tc_render_line("hello", &st, &o, &ansi, &err); /* C 侧堆串 → tc_free_string */
tc_free_string(ansi);

tc_print_line("hello", &st, NULL, &err);       /* 直接写 stdout */
tc_hello(&o, &err);
```

- `tc_style` / `tc_color` 严格对齐 `core::Style` / `core::Color`：`kind=TC_COLOR_NONE` 表示沿用终端默认色。
- `tc_color_depth` 与 `core::ColorDepth` 同值域（None=0 / Ansi16=1 / Ansi256=2 / TrueColor=3）。
- 输出原语：`tc_write_stdout` / `tc_write_stderr` / `tc_flush_stdout`（对齐 `api::write_stdout` 等）。
- `tc_version_string`、`tc_init`（幂等）、`tc_core_initialized`。

## 10. 一行出图与数据门面

三组入口，覆盖「一行出图」的两个来源（坐标数组 / 文件或文本）：

```c
/* 坐标数组：与 api::render_plot / render_scatter 同源 */
tc_quick_xy(TC_QUICK_LINE, x, y, n, &opts, buf, cap, &len, &err);
tc_quick_xy(TC_QUICK_SCATTER, x, y, n, &opts, buf, cap, &len, &err);
/* 值 + 标签：与 api::render_bar 同源 */
tc_quick_bar(values, labels, n, &opts, buf, cap, &len, &err);

/* 文件 / 文本：AutoViz 自选图种后直接写 stdout */
tc_auto_plot("data.csv", &err);
tc_auto_plot_text("a,b\n1,2\n3,4\n", &err);
```

- `tc_auto_plot` / `tc_auto_plot_text` 读首个非空白字符：`{` 走 JSONL，否则 CSV；**只有表头没有数据 → 非 0**。
- `tc_quick_*` 是 C++ 新手向 API 的**投影**，不是另写一套——否则系列名、配色、图例会与 C++ 漂移（实测就差了图例和配色）。

容错数据读取（`data::DataFrame` 的 C 面，与文件版对称，不必先落盘）：

```c
tc_data_csv_opts dopt = {0};        /* delimiter=0 自动嗅探；has_header=0 合成 col0..；comment=0 关闭注释行识别 */
tc_data_handle df = tc_data_parse_csv(text, &dopt, &err);

uint64_t rows = tc_data_row_count(df), cols = tc_data_col_count(df);
tc_data_header(df, 0, buf, cap, &len, &err);         /* 两段式：cap=0 先问长度 */
tc_data_cell_raw(df, 1, 0, buf, cap, &len, &err);     /* 原文，不丢格式 */
double v; tc_data_cell_number(df, 1, 1, &v, &err);    /* 非数值 → UNSUPPORTED，不给 NaN */
tc_cell_kind kind; uint8_t flags;
tc_data_cell_info(df, 1, 1, &kind, &flags, &err);     /* flags 与 data::CellFlag 一一对应 */
tc_data_free(df);
```

`DataFrame` 是 **fail-safe** 读取器：脏值保留原文并打标，整表绝不报错——与 `io/csv` 的 fail-fast 是两套刻意并存的契约。

## 11. 图像、编码与终端内联协议

```c
tc_image_handle im = tc_image_load("logo.png", &err);   /* 或 tc_image_create / tc_image_decode */
uint32_t w = tc_image_width(im), h = tc_image_height(im);
uint8_t ch = tc_image_channels(im);                     /* 3 或 4 */

tc_image_pixels(im, buf, cap, &len, &err);             /* 两段式，行紧致 w*h*ch */
tc_image_handle half = tc_image_scaled(im, w / 2, h / 2, &err);
tc_image_fill_rect(im, 0, 0, 8, 8, 255, 0, 0, 255);
tc_image_blit_over(dst, src, dx, dy);                   /* source-over；src 无 alpha 时无操作 */

tc_image_encode(im, "png", 90, buf, cap, &len, &err);  /* png / jpeg / gif / webp */
tc_image_save(im, "out.webp", NULL, 90, &err);         /* format=NULL 按后缀推断 */
```

- 句柄背后就是 `termchart::media::image::Bitmap`，所有像素操作与 C++ 同名成员逐项对应，绑定层不重算像素。
- **解码格式由构建开关决定**：PNG / BMP 原生零依赖；JPEG / GIF / WebP 需 `TERMCHART_ENABLE_STB_IMAGE`，否则返回 `TC_ERR_UNSUPPORTED`（不猜着解）。

终端内联（`protocol/`：sixel / kitty / iTerm2 / 半块）：

```c
tc_protocol_opts po = {0};                     /* cell_width/height 0 = 10×20；rle 非 0 = 开压缩 */
tc_image_to_protocol(im, TC_PROTO_AUTO, &po, buf, cap, &len, &err);
tc_chart_to_protocol(chart, TC_PROTO_KITTY, &opts, &po, buf, cap, &len, &err);  /* 省掉 PNG 中转 */
tc_protocol_detect(buf, 32, &len, &err);       /* "kitty"/"iterm2"/"sixel"/"halfblock"/"none" */
```

`TC_PROTO_AUTO` 走 `protocol::detect_protocol_caps() + pick_protocol()`（Kitty > iTerm2 > Sixel > 半块），全部不可用时报 `UNSUPPORTED` 而不是给空串；显式指定 kind 则一律照做（便于落文件/转发）。编码结果**不含光标定位**，也不写 stdout。

多帧与更多导出物种：

```c
tc_image_encode_frames(frames, n, "gif", 90, 25, buf, cap, &len, &err);   /* gif / mp4 / av1(ivf/avif) */
/* AV1：各帧尺寸一致、宽高取 64 的倍数且至少一维为 64，编码为 KEY 帧序列 */

tc_chart_export(chart, &out_opts, &plot_opts, buf, cap, &len, &err);      /* TC_OUT_* 十种 */
tc_image_handle png = tc_chart_to_image(chart, &opts, &err);              /* 再走任意图像编码 */
```

`tc_output_format`：`ANSI / TEXT / HTML_PRE / JSON / PNG / SVG / PROTOCOL / PDF / EPS / LATEX`。PDF / EPS / LaTeX 需要该图种已迁移到 `Scene`，否则 `UNSUPPORTED`。

## 12. 关系图与时序图

切法与图表完全一致：**一个句柄 + 一条属性通道**，没有 per-图种工厂。

```c
tc_graph_handle g = tc_graph_create("flowchart", &err);   /* NULL/"" = flowchart */
uint64_t a = tc_graph_add_node(g, "parse");
uint64_t b = tc_graph_add_node(g, "render");
tc_graph_add_edge(g, a, b, "emit", &err);

tc_graph_set_node_attr(g, a, "kind", "initial", &err);     /* 图种专属标记走属性袋 */
tc_value v = {0}; v.kind = TC_VAL_INT; v.i = TC_SHAPE_ROUNDED;
tc_graph_set_prop(g, TC_GRAPH_PROP_SHAPE, &v, &err);
v.kind = TC_VAL_INT; v.i = TC_ROUTE_ORTHOGONAL;
tc_graph_set_prop(g, TC_GRAPH_PROP_ROUTE, &v, &err);

tc_graph_render_ansi(g, &opts, buf, cap, &len, &err);      /* width/height=0 → 包围盒自适应，上限 200×100 */
tc_graph_to_png(g, &opts, buf, cap, &len, &err);
tc_graph_free(g);
```

- `tc_graph_from_text(text, format, kind)`：`format` 取 `"mermaid"`（flowchart / classDiagram / stateDiagram 自动识别）/ `"dot"` / `"d2"` / `"plantuml"` / dsl 注册表其余名字；传 `NULL` 则逐方言尝试。解析失败返回 `NULL` + err。
- 登记的 12 个 kind：`flowchart / state_machine / mindmap / orgchart / dag / dependency / er_diagram / knowledge_graph / social_network / uml_activity / uml_class / uml_usecase`。刻意不登记只画不布局的 `node_link`，以及 chord / sankey / metro_map / syntax_tree / petri_net（不是「节点+边」模型，硬塞会逼出私货 API）。
- 属性枚举 `TC_GRAPH_PROP_*`：SHAPE / ROUTE / EDGE_LABELS / ARROWS / NODE_BORDER / MIN_WIDTH / MIN_HEIGHT / H_GAP / V_GAP / MARK_CYCLES；图种不支持时 `UNSUPPORTED`（fail-loud）。

时序图是**平行通道**（输入是 mermaid `sequenceDiagram` 文本，不是节点/边模型）：

```c
tc_seq_handle s = tc_seq_from_text("sequenceDiagram\nA->>B: hi\nB-->>A: ok", &err);
tc_seq_participant_count(s); tc_seq_message_count(s);
tc_seq_render(s, &out_opts, buf, cap, &len, &err);
```

## 13. 文档块

`document/` + `backend/structured` 的块序列模型：标题 / 段落 / 富文本段落 / 代码 / 表格 / 图表，排版与转义全在 C++ 同一份实现里。

```c
tc_doc_handle d = tc_doc_create(&err);
tc_doc_add_heading(d, "报告", 1, &err);
tc_doc_add_paragraph(d, "正文", &err);
tc_span spans[2] = {{"重点", style}, {"其余", plain}};
tc_doc_add_rich_paragraph(d, spans, 2, &err);
tc_doc_add_code(d, "int main() {}", "cpp", &err);
tc_doc_add_table(d, header, 2, rows, 2, &err);
tc_doc_add_chart(d, chart, 60, 16, &err);       /* 走 api::chart_to_scene；未迁移图种 UNSUPPORTED */

tc_doc_export(d, "html", "报告", "report", buf, cap, &len, &err);  /* html / markdown / plain */
tc_doc_save(d, "report.md", "markdown", "报告", NULL, &err);       /* 扩展名不参与推断 */
tc_doc_free(d);
```

## 14. 终端控制

C 面把 `Terminal` 的 RAII 变成显式 handle：`tc_term_create` 构造并 `enter`（失败返回 `NULL`），`tc_term_free` 负责 `leave`。进程崩溃 / abort 不走 `free`，需要可靠恢复请用 C++ 侧 `Terminal` 或注册 `atexit`。

```c
tc_term_opts to = tc_term_opts_default();       /* raw_mode / alt_screen / hide_cursor / mouse */
tc_term_handle t = tc_term_create(&to, &err);
tc_term_free(t);

tc_term_size sz; tc_term_size_query(&sz, &err);        /* 从 stdout 查询 */
tc_term_size env = tc_term_size_from_env();            /* 只读 COLUMNS/LINES，缺省 80×24，永不失败 */
tc_term_caps caps; tc_term_caps_detect(&caps, 1);      /* force_tty=1；unicode / color_depth / mouse / alt_screen / title */
tc_term_stdout_is_tty(); tc_term_stdin_is_tty();
```

直接写 stdout 的四条：`tc_term_clipboard_set`（OSC 52 `c`）、`tc_term_clipboard_set_primary`（`p`）、`tc_term_hyperlink(uri, id, text)` / `tc_term_hyperlink_close`（OSC 8）、`tc_term_mouse(enable, mode, encoding)`（mode 0/9/1000/1002/1003，encoding 0/1005/1006/1015）。

## 15. 画布、增量渲染与统一导出

```c
tc_canvas_handle cv = tc_canvas_create(80, 24, &err);
tc_canvas_resize(cv, 100, 30);                  /* 保留左上角；返回 -1 = 尺寸非法 */
tc_canvas_put(cv, 0, 0, (uint32_t)'*', NULL);   /* 返回 1 落格 / 0 被裁剪 */
tc_canvas_text(cv, 0, 1, "hello", &style);
tc_canvas_line(cv, 0, 2, 79, 2, (uint32_t)'*', NULL);
/* 轴对齐折线：拐角/交叉自动合成 ┌┐└┘├┤┬┴┼，非轴对齐段回退 diagonal_cp */
const double xy[] = {0, 5, 20, 5, 20, 12};
tc_canvas_polyline(cv, xy, 3, TC_BOX_LIGHT, (uint32_t)'*', NULL, &err);
tc_canvas_fill_rect(cv, 0, 3, 10, 2, (uint32_t)'#', NULL);

tc_output_opts oo = tc_output_opts_default();
oo.format = TC_OUT_SVG; oo.color_depth = TC_DEPTH_TRUECOLOR;
tc_canvas_render(cv, &oo, buf, cap, &len, &err);   /* 画布 / 时序图 / 3D 共用这一条导出 */
```

- 负坐标是**裁剪**，极大值 / NaN 被饱和或丢弃，任何落格路径都不越界写。
- `tc_canvas_polyline` 的 `xy` 是扁平 `(x,y)` 数组；`weight` 取 `TC_BOX_LIGHT/HEAVY/DOUBLE/ROUND`；
  同一格被多次调用命中时方向累积，交点自动升级为 `┼`。
- 一个 `tc_output_opts` 描述格式 + 色彩深度 + 协议 + 目标尺寸，避免"每种格式一对函数"。

增量渲染与画布分开——一个 Renderer 可服务多个画布：

```c
tc_renderer_handle r = tc_renderer_create(TC_DEPTH_TRUECOLOR, &err);
tc_renderer_frame(r, cv, buf, cap, &len, &err);   /* 首帧 / 尺寸变化自动全量，其余只发差量 */
tc_renderer_reset(r);
```

## 16. 输入解析与命中测试

```c
tc_input_handle in = tc_input_create(&err);
tc_event ev[16]; uint64_t n = 0;
tc_input_feed(in, bytes, len, ev, 16, &n, &err);   /* cap=0 只查询事件数 */
```

- 解析器持有跨 feed 状态（UTF-8 半包、转义序列半包），所以是句柄；`tc_input_reset` 清状态。
- `tc_event`：`kind`（KEY / MOUSE / RESIZE / FOCUS / PASTE / UNKNOWN）、`key`（含 F1–F12、方向/编辑键）、`button` / `action`（MOVE / PRESS / RELEASE / SCROLL_UP / SCROLL_DOWN）、`mods`（shift=1 / alt=2 / ctrl=4）、`x,y`（1-based 终端坐标）。
- `text` 指向 parser 句柄内部，下次 `feed` / `free` 前有效。

命中区域（核心 `Chart` 不自动发布 HitRegion，调用方按坐标系自己登记）：

```c
tc_regions_handle regs = tc_regions_create(&err);
tc_regions_add_rect(regs, 0, 0, 10, 5, 1);            /* 返回 payload */
tc_regions_add_circle(regs, 20, 10, 5.0, 2);
int32_t xy[] = {0, 0, 10, 0, 5, 10};
tc_regions_add_polygon(regs, xy, 3, 3, &err);
uint32_t hits[8]; uint64_t nh = 0;
tc_regions_hit(regs, 3.5, 2.5, hits, 8, &nh);         /* 按登记顺序自下而上 */
```

## 17. 3D / 4D

```c
tc_scene3d_handle s = tc_scene3d_create("scatter3d", &err);  /* scatter3d / surface3d / wire4d */
tc_scene3d_set_points(s, coords, n, &err);                   /* scatter3d 3 元组；wire4d 4 元组 */
tc_scene3d_set_grid(s, z, cols, rows, &err);                 /* surface3d 的 z 网格 */
tc_scene3d_set_range(s, 0, x0, x1, &err);                    /* axis 0=x 1=y，仅 surface3d；lo>=hi 报错 */
tc_scene3d_set_edges(s, pairs, m, &err);                     /* wire4d 缺省按 i→i+1 自动连线 */
tc_scene3d_set_view(s, 30, 20, 45);                          /* 方位角 / 仰角 / fov */
tc_scene3d_set_rotation4d(s, 20, 15);                        /* 4D 旋转平面角度，缺省 20/15 */
tc_scene3d_render(s, &out_opts, buf, cap, &len, &err);       /* 复用统一导出，默认 72×28 */
```

## 18. 设计取舍

- **属性通道而非逐函数**：C 没有重载 / 可选参数 / 变体，逐函数会让函数数 = 图种 × 配置项，
  且每加一项都要改头文件、改实现、改每个语言绑定——这正是「牵一发而动全身」。
  属性通道把「加配置项」收敛成「加一个枚举值 + 一个 case」。
- **轴标签在 C-ABI 后置绘制**：核心 `Chart` 的渲染契约不应为胶水层便利而膨胀；轴标签语义
  本就属 Dataset，放在 C-ABI 层用 Canvas/Scene 既有能力补齐，核心零改动。
- **两段式缓冲**：大对象（SVG/PNG 字节）由调用方分配、库只写入，避免跨 ABI 传 `std::string`
  与库侧内存管理。
- **ABI 稳定性承诺**：状态码、属性枚举只增不改；结构体字段顺序固定；已编译调用方按数值判断
  仍然成立。
- **手写面精简、全量面生成**：`termchart_capi.h` 是受控门面，不追公开声明的全覆盖；要
  "每个声明都有入口"（自动生成语言绑定、按 `TC_ERR_UNSUPPORTED` 探测能力）时用
  `tools/gen_capi.py` 产出的 `tc_gen_*` 生成面（默认不构建，纯 C 入口、语义同构）。
  映射规则与取舍见 [FFI 方案 §1.1](../design/ffi_plan.md)。
