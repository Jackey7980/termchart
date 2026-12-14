<div align="center">

# termchart

**把漂亮的图表画进终端里。**

折线、柱状、散点、热力图、等高线、流程图、状态机、思维导图、地铁图——全部在**像素
栅格**上渲染，而不是拿字符拼形状：曲线、填充和坐标轴先栅格化成像素，再映射到每个
字符格的盲文（2×4）与半块（1×2）子像素。需要文件时，同一张图还能导出 PNG 或 SVG。

[English](README.md) · [简体中文](README_zh.md)

[![CI](https://github.com/Jackey7980/termchart/actions/workflows/ci.yml/badge.svg)](https://github.com/Jackey7980/termchart/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)](https://en.cppreference.com/w/cpp/20)
[![零依赖](https://img.shields.io/badge/dependencies-none-success)](CMakeLists.txt)
[![MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

</div>

<p align="center">
  <img src="docs/images/term_dashboard.png" width="49%" alt="终端仪表盘：折线 + 柱状 + 热力">
  <img src="docs/images/term_contour.png" width="49%" alt="终端里的等高线图">
</p>
<p align="center">
  <img src="docs/images/term_showcase.png" width="49%" alt="盲文与半块双栅格">
  <img src="docs/images/term_metro_map.png" width="49%" alt="终端里的城市轨道交通图">
</p>
<p align="center">
  <img src="docs/images/sugiyama_dense.png" width="72%" alt="分层布局：70 节点 / 98 边">
</p>

<p align="center"><sub>以上全部是本库的真实输出，没有一张是示意图。</sub></p>

### 看看像素栅格

[`examples/59_quick_plot.cpp`](examples/59_quick_plot.cpp) 的真实输出（去掉 ANSI
颜色、字形未做任何修改）：

```text
                       y = x^2 (quick::plot)
     60 ┤         ┆         ┆         ┆         ┆
     50 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄●┄┄┄┄┄
        │         ┆         ┆         ┆         ┆   ⣠⠞⠓
     40 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆⢀⡴⠛⠉┄┄┄┄┄┄┄
        │         ┆         ┆         ┆        ⣀●
     30 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄⣀⣴⠾⠉┆┄┄┄┄┄┄┄┄┄┄┄
  y  20 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄⣀⣤●┄┄┄┆┄┄┄┄┄┄┄┄┄┄┄
        │         ┆         ┆        ⣀●⠛⠉      ┆
     10 ┤┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄●⣴⠾⠉⠉┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┄┄
        │         ┆       ⣀⣀●⠶⠾⠛⠉⠉   ┆         ┆
      0 ┤┄┄┄┄┄┄┄┄┄●⠶⠶⠶●⠛⠉⠉⠉┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┆┄┄┄┄┄┄┄┄┄┄┄
        │         ┆         ┆         ┆         ┆
    -10 └─────────┴─────────┴─────────┴─────────┴──────────┴
        -2        0         2         4         6          8
                                 x
```

每个盲文字符是一个 2×4 子像素网格，每个 `█` 是 1×2 半块子像素网格。平滑的抛物线
来自把折线栅格化进这张网格，而不是按位置挑选字符。

## 一眼看规模

下面这些数字由 `tools/gen_stats.py` 从源码树自动统计；CI 会用 `--check` 校验，
保证与代码不脱节。

<!-- stats:start -->
| 指标 | 数值 |
| --- | ---: |
| 源码模块 | 31 |
| 公开头文件 | 801 |
| 库源码文件（`include/` + `src/`） | 1,312 |
| 示例程序 | 88 |
| 测试源文件 | 256 |
| 测试检查 / 断言调用点 | 10,570 |
<!-- stats:end -->

## 为什么你会喜欢它

- **一行就出第一张图。** 不用选后端、不用找字体、不用自己接渲染器。`plot(x, y)`
  一行，图就在屏幕上。
- **是真正的渲染器，不是摆字符。** 图表在像素栅格上栅格化；盲文每格 2×4 子像素、
  半块每格 1×2 子像素，所以曲线顺滑、柱体实心。
- **零依赖。** 不需要 zlib、FreeType、Cairo。PNG 编码、SVG 输出、整套渲染管线都在
  库里面。
- **哪都能跑。** 默认用盲文渲染，只有重定向到文件时才输出纯文本。终端支持真彩就用
  真彩，只有 256 色或 16 色就自动降级——你不需要自己写兼容代码。
- **同一份数据，三种出口。** 终端里实时画、导出矢量（SVG）或结构化 HTML / JSON /
  Markdown / LaTeX、或者写成位图（PNG / GIF / WebP / JPEG）。
- **不只是图表。** 贴一段 Mermaid（flowchart / state / class / sequence）或 Graphviz
  DOT 定义，由布局引擎自动排好并画进终端；也可以直接用 C++ 构建流程图、状态机、
  思维导图、组织架构图、地铁图与依赖图。
- **C++、Python、Rust、Java 都能用。** 底层共用一套 C 接口，各语言绑定不会掉队。

## 快速开始

一条命令：克隆、只构建一个演示示例并直接看到渲染（Linux / macOS / PowerShell 7）。
首次 `cmake --preset ninja` 会配置整棵库，可能需要一两分钟；之后示例目标本身几秒就能编好。

```bash
git clone https://github.com/Jackey7980/termchart.git && cd termchart && cmake --preset ninja && cmake --build --preset ninja --target 59_quick_plot && ./build/ninja/examples/59_quick_plot
```

或者写自己的第一张图：

```cpp
#include <vector>
#include "termchart/api/quick.hpp"

int main() {
    std::vector<double> x{0, 1, 2, 3, 4, 5};
    std::vector<double> y{1, 4, 2, 8, 5, 9};

    termchart::api::plot(x, y, {.title = "我的第一张图"});
}
```

就这样。`plot` 会自己读终端尺寸、自己选色深和字符集。`scatter`、`bar` 用法一模一样。

想要文件而不是屏幕？把同一帧终端画面转成位图：

```cpp
#include <fstream>
#include "termchart/media/image/png_encode.hpp"
#include "termchart/gui/cells.hpp"            // render_cells_to_bitmap

auto bmp = termchart::gui::render_cells_to_bitmap(
    canvas.to_buffer(), {.cell_w = 6.0, .cell_h = 10.0});
std::ofstream("chart.png", std::ios::binary)
    << termchart::media::image::encode_png(bmp);
```

SVG 走矢量后端，写法见
[`examples/34_export_svg.cpp`](examples/34_export_svg.cpp)。

### Python

```python
import termchart as tc

print(tc.plot([0, 1, 2, 3], [1, 4, 2, 8]))          # 直接显示在终端
tc.save_png([0, 1, 2, 3], [1, 4, 2, 8], "out.png")  # 或者写成文件
```

### 用文本画图

```cpp
#include "termchart/dsl/mermaid.hpp"
#include "termchart/graph/diagrams/flowchart.hpp"

// 文本 → 语法树 → 图 → 终端，布局算法不用自己写。
auto ast   = termchart::dsl::parse_mermaid(R"(
flowchart LR
    A[开始] --> B{准备好了吗}
    B -->|是| C[发布]
    B -->|否| A
)");
auto graph = termchart::dsl::to_graph(*ast);
termchart::graph::render_flowchart(*graph, canvas, {});
```

完整程序见 [`examples/33_mermaid_flowchart.cpp`](examples/33_mermaid_flowchart.cpp)。

## 安装

### CMake（推荐）

```cmake
include(FetchContent)
FetchContent_Declare(termchart
  GIT_REPOSITORY https://github.com/Jackey7980/termchart.git
  GIT_TAG master)
FetchContent_MakeAvailable(termchart)

target_link_libraries(my_app PRIVATE termchart::termchart)
```

或者从源码构建：

```bash
cmake --preset ninja
cmake --build --preset ninja
ctest --preset ninja
```

### 单头文件捆绑

[`single_include/termchart.hpp`](single_include/termchart.hpp) 由 `include/` 下全部
公开头自动聚合生成（见 `tools/gen_single_header.py`），版本与 `include/` 同步。
它是"单头捆绑"，不是 header-only 库：实现仍在 `src/` 下，使用时仍需链接 `termchart`
静态/动态库（或自行编译 `src/` 下对应实现文件），和整棵头文件树完全一样。想按模块
裁剪或看源码结构，直接用上面的 CMake 方式。

### Python

```bash
pip install ./bindings/python
```

### Rust / Java

- Rust 绑定：[`bindings/rust`](bindings/rust/README.md)，两个 crate（`termchart-sys` +
  `termchart`）；先 `cmake -DTERMCHART_BUILD_CAPI=ON --target termchart_capi` 编出
  本地 C ABI 库，再设 `TERMCHART_CAPI_DIR` 指向它，执行
  `cargo build --manifest-path bindings/rust/Cargo.toml`。
- Java 绑定：[`bindings/java`](bindings/java)，JNI 桥；有 JDK 时 CMake 自动构建。

## 更多示例

`examples/` 就是一个能跑的示例画廊，每个文件都是独立程序；全部编号索引见
[`examples/README.md`](examples/README.md)：

| 你想… | 从这里看 |
| --- | --- |
| 画折线 / 柱状 / 散点 | [03](examples/03_line_chart.cpp)、[04](examples/04_bar_chart.cpp)、[59](examples/59_quick_plot.cpp) |
| 画流程图 / 状态机 / 思维导图 | [14](examples/14_flowchart.cpp)、[15](examples/15_state_machine.cpp)、[16](examples/16_mindmap.cpp) |
| 画热力图、等高线、分形 | [04](examples/04_heatmap.cpp)、[43](examples/43_contour.cpp)、[07](examples/07_fractal.cpp) |
| 在终端里显示图片（sixel / kitty / 半块） | [38](examples/38_image_sixel.cpp) |
| 导出 SVG / HTML / JSON / LaTeX / PNG / PDF | [34](examples/34_export_svg.cpp)、[35](examples/35_export_html.cpp)、[36](examples/36_export_json.cpp)、[37](examples/37_export_latex.cpp)、[55](examples/55_gui_scene_png.cpp)、[70](examples/70_export_pdf.cpp) |
| 做交互式仪表盘 | [06](examples/06_dashboard.cpp)、[23](examples/23_multi_chart_dashboard.cpp)、[41](examples/41_reactive_dashboard.cpp) |
| 从 Python / Rust / Java 调用 | [`bindings/python`](bindings/python)、[`bindings/rust`](bindings/rust/README.md)、[`bindings/java`](bindings/java) |

构建完成后随便跑一个：

```bash
./build/ninja/examples/59_quick_plot
```

## 文档

- **[30 秒上手](docs/guide/quickstart_30s.md)**
- [怎么选图](docs/guide/choosing_chart.md)
- [主题与配色](docs/guide/theming.md)
- [导出到文件](docs/guide/exporting.md)
- [完整文档站](https://jackey7980.github.io/termchart/)
- [API 指南](https://jackey7980.github.io/termchart/reference/api.html) — 手写指南：讲**怎么用**
- [头文件 API（Doxygen）](https://jackey7980.github.io/termchart/api/index.html) — Doxygen 自动生成的符号级参考：讲**有什么**

两个 API 入口的区别：`reference/api.html` 是整理过的用法指南，先看它；
`api/index.html` 是头文件符号参考，查签名和默认值时查它。

深入阅读：[架构总览](https://jackey7980.github.io/termchart/architecture.html) ·
[3D / 4D 图表](https://jackey7980.github.io/termchart/guide/three_d.html)

## 许可证

MIT，见 [LICENSE](LICENSE)。
