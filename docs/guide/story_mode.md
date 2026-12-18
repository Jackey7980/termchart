# 故事模式（story / demo）

termchart 把"能跑的示例"当成一等文档：每个故事都有真实源码、文本快照与
浏览器编辑器入口，文档站与仓库同源，不另造一份伪代码。

## 一行出图

```cpp
#include "termchart/quick/quick.hpp"
int main() { termchart::quick::plot({1, 3, 2}); }
```

对应 `examples/59_quick_plot.cpp`，快照 `docs/gallery/59_quick_plot.txt`，
编辑器入口 `editor.html?example=59_quick_plot`。

## 故事清单

| 故事 | 源码 | 快照 | 看点 |
| --- | --- | --- | --- |
| 零配置文本 | `examples/32_quick_text.cpp` | `docs/gallery/32_quick_text.txt` | 一行出图的最低门槛 |
| 一行出图 | `examples/59_quick_plot.cpp` | `docs/gallery/59_quick_plot.txt` | matplotlib 式默认路径 |
| 交互仪表盘 | `examples/06_dashboard.cpp` | `docs/gallery/06_dashboard.txt` | line · bar · heatmap |
| 10 万行虚拟化 | `examples/60_dense_sugiyama.cpp` | `docs/gallery/60_dense_sugiyama.txt` | 分块索引 + 差分重绘 |
| GUI 中文标题 | `examples/75_gui_cjk_4d.cpp` | `docs/gallery/75_gui_cjk_4d.txt` | TTF → PNG 两次运行同哈希 |

## 浏览器里的 demo

文档站由 `tools/gen_docs_site.py` 产出 `editor.html` + `playground/`（内置 Emception），
打开后从 `examples/` 动态取源码编译运行；改代码不改仓库也能试。

## 新增故事的纪律

1. 源码进 `examples/` 并登记 `examples/CMakeLists.txt`；
2. 文本快照由 `tools/gen_gallery.py` 生成，不手改；
3. 本表与 `docs/gallery.md` 同源；`gen_gallery.py --check` 守索引闭合；
4. 示例必须调用库 API，禁止在示例里手写替代算法。
