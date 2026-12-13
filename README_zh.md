<div align="center">

# termchart

**把漂亮的图表画进终端里。**

折线、柱状、散点、热力图、等高线、流程图、状态机、思维导图、地铁图——用盲文与半块
子像素真正画出来，而不是拿字符拼形状。需要文件时，同一张图还能导出 PNG 或 SVG。

[English](README.md) · [简体中文](README_zh.md)

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)](https://en.cppreference.com/w/cpp/20)
[![header-only](https://img.shields.io/badge/header--only-yes-brightgreen)](single_include/termchart.hpp)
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

## 为什么你会喜欢它

- **一行就出第一张图。** 不用选后端、不用找字体、不用自己接渲染器。`plot(x, y)`
  一行，图就在屏幕上。
- **好看。** 盲文给每个字符格 2×4 个子像素，曲线又细又密，不是一格一格的方块。
- **零依赖。** 不需要 zlib、FreeType、Cairo。PNG 编码、SVG 输出、整套渲染管线都在
  库里面。
- **哪都能跑。** 终端支持真彩就用真彩，只有 256 色或 16 色就自动降级，重定向到文件
  就输出纯文本——你不需要自己写兼容代码。
- **同一份数据，三种出口。** 终端里实时画、导出矢量（SVG / HTML / Mermaid）、或者
  写成位图（PNG / GIF / WebP / JPEG）。
- **不只是图表。** 贴一段 Mermaid 或 Graphviz 定义，直接得到流程图、状态机、思维导图、
  组织架构图或依赖图。
- **C++、Python、Rust、Java 都能用。** 底层共用一套 C 接口，各语言绑定不会掉队。

## 快速开始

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

### 单头文件（最快）

把 [`single_include/termchart.hpp`](single_include/termchart.hpp) 拷进你的工程，
`#include` 即可，不用装任何东西。

### CMake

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

### Python

```bash
pip install ./bindings/python
```

## 更多示例

`examples/` 就是一个能跑的示例画廊，每个文件都是独立程序：

| 你想… | 从这里看 |
| --- | --- |
| 画折线 / 柱状 / 散点 | `examples/03`、[`examples/59`](examples/59_quick_plot.cpp) |
| 画流程图 / 思维导图 / 组织架构图 | `examples/14`、`examples/16` |
| 画热力图、等高线、分形 | `examples/` 画廊 |
| 在终端里显示图片（sixel / kitty / 半块） | `examples/38` |
| 导出 PNG / SVG / HTML / Markdown / JSON | `examples/34`–`examples/36` |
| 做交互式仪表盘 | `examples/30`、`examples/33` |
| 从 Python / Rust / Java 调用 | `bindings/` |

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
- [API 参考](https://jackey7980.github.io/termchart/reference/api.html)
- [头文件 API（Doxygen）](https://jackey7980.github.io/termchart/api/index.html)

## 许可证

MIT，见 [LICENSE](LICENSE)。
