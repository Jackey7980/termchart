# 从 matplotlib 迁移

本页把 matplotlib 的常用写法逐一映到 termchart 的真实 API。
核心差异：

- **没有全局 rcParams / pyplot 状态机**：每个入口的参数用 `Opts` / `PlotOpts` 等值类型显式传入，
  同一份输入在终端、CI 与导出文件里产出一致字节。
- **画布是字符格网格，不是像素画布**：坐标精度由子像素栅格器决定（盲文 2×4、半块 1×2 等），
  不需要手动 grid / legend 定位。
- **终端就是窗口**：没有弹窗；交互（缩放/平移/悬停/选框）在终端内由 `interaction/` 处理，
  真正的 GUI 窗口走可选的 `plugins/gui_*` 原生后端。

## 对照表

| matplotlib | termchart | 说明 |
| --- | --- | --- |
| `plt.plot(x, y)` | `api::plot(x, y, PlotOpts{.title = "..."})` | 一行出折线；`render_plot` 只返回字符串不写 stdout |
| `plt.scatter(x, y)` | `api::scatter(x, y, opts)` / `render_scatter` | 散点 |
| `plt.bar(x, h)` | `api::bar(x, h, opts)` / `render_bar` | 柱状 |
| `plt.title("…")` | `PlotOpts{.title = "…"}` 或 `Chart::set_title` | |
| `plt.xlabel` / `plt.ylabel` | `Dataset::set_x_label` / `set_y_label`（配合 `Chart`） | |
| `plt.legend()` | `PlotOpts{.show_legend = true}` / 图表开关 | |
| `plt.figure(figsize=…)` | `PlotOpts{.width = 80, .height = 24}` 或 `Opts::width/height` | 单位是字符格，不是英寸 |
| `plt.subplots(2, 1)` | 多个 `api::render_*` 依次输出，或各自画到独立 `Canvas` | 无隐式子图状态 |
| 多系列折线 | `chart::Dataset` + `chart::LineChart` | 见 [first_chart.md](first_chart.md) |
| 热力图 / 等高线 | `Chart` 家族 + raster 子像素栅格 | 见 [choosing_chart.md](choosing_chart.md) |
| `xlim / ylim` | 图表坐标轴范围配置（`Chart`） | |
| `plt.savefig("a.png")` | 位图编码导出（PNG） | 见 [images.md](images.md) |
| `plt.savefig("a.svg")` | `Scene → backend/vector/svg_backend` | 见 [exporting.md](exporting.md) |
| `plt.show()` | `api::print_*` 写 stdout；`api::render_*` 取字节 | `write_stdout()` 在 Windows 下切二进制模式 |
| `cmap` / 颜色 | `Color` / `ColorDepth` / `Style` | 见 [theming.md](theming.md) |
| `ginput` / 工具栏缩放 | `termchart::interaction`（终端内交互） | 见 [interaction.md](interaction.md) |

## 最小对比

matplotlib：

```python
import matplotlib.pyplot as plt
import numpy as np

x = np.linspace(0, 2 * np.pi, 80)
plt.figure(figsize=(10, 5))
plt.plot(x, np.sin(x), label="sin")
plt.title("sine")
plt.legend()
plt.savefig("sine.png")
plt.show()
```

termchart（C++）：

```cpp
#include "termchart/api/quick.hpp"

#include <cmath>
#include <vector>

int main() {
    std::vector<double> x, y;
    for (int i = 0; i <= 80; ++i) {
        x.push_back(i / 8.0);
        y.push_back(std::sin(i / 8.0));
    }

    termchart::api::PlotOpts opts;
    opts.width = 80;
    opts.height = 24;
    opts.title = "sine";
    opts.show_legend = true;

    termchart::api::plot(x, y, opts);   // 渲染并写 stdout（一行出图）
    // 不写 stdout：auto bytes = termchart::api::render_plot(x, y, opts);
}
```

termchart（Python 绑定）：

```python
import math
import termchart_capi as tc

xs = [i / 8.0 for i in range(81)]
ys = [math.sin(v) for v in xs]
print(tc.plot(xs, ys, title="sine"))   # 或 tc.print_chart(...)
```

> 绑定是薄包装，参数名/能力以 C ABI 为唯一真源；需要高度定制时用 `tc.Chart`（多系列、属性通道，
> 可导出 ANSI / SVG / PNG / 终端协议）。完整清单见 `bindings/python/termchart_capi/__init__.py`
> 与 [c_api.md](c_api.md)。

## 迁移检查清单

1. 把 `plt.*` 全局状态改成显式参数对象（`Opts` / `PlotOpts` / `Chart`）。
2. 把 `figsize` 换成字符格 `width/height`；需要自适应终端时用 `term::query_size()`（高取 `rows - 1`）。
3. 把 `savefig` 拆成两条路：要矢量走 `Scene → SVG`，要位图走位图编码 PNG。
4. 需要逐块/逐系列精细控制时，从一行出图 API 升级到 `chart::Dataset` + 具体 Chart 类型。
5. 不再需要的事件循环/窗口管理去掉：输出全是字节流，测试里可直接断言字符串。
