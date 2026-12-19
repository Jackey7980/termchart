# termchart 文档首页

零强制依赖的 C++20 终端图表库：把数据画进终端字符格，也能导出 SVG / HTML / Markdown / JSON。

## 文档地图

| 目录 | 内容 |
| --- | --- |
| [getting_started.md](getting_started.md) | 从零到第一张图 |
| [installation.md](installation.md) | 各平台构建与集成 |
| [architecture.md](architecture.md) | 模块分层与三条渲染路径 |
| [guide/](guide/) | 使用指南：入门、选型、自定义图表/光栅器/后端、导出、性能 |
| [charts/](charts/) | 图族参考：直角坐标 / 极坐标 / 统计 / 层次 / 金融 / 流向 / 地理 / 文本 / 指标 |
| [graph/](graph/) | 图可视化：流程图、状态机、思维导图、UML、DAG、网络关系、布局算法 |
| [reference/](reference/) | 速查：ANSI 序列、制表符、能力矩阵、模块矩阵、后端对比、文档覆盖率、FAQ |
| [troubleshooting.md](troubleshooting.md) | 按症状排查：构建护栏、渲染异常、终端兼容 |
| [abi_policy.md](abi_policy.md) | ABI 稳定边界与 PIMPL 门面承诺（渲染自根目录 ABI_POLICY.md） |
| [changelog.md](changelog.md) | 版本更新日志（渲染自根目录 CHANGELOG.md） |
| [limits.md](limits.md) | 不可信输入的边界：位置式数组、百分比混列、epoch 数字串、时间格式族 |
| [structure.md](structure.md) | 中文设计规格：模块/文件清单与依赖规则 |

## 30 秒预览

```cpp
#include "termchart/api/quick.hpp"
#include <vector>

int main() {
    termchart::api::init_core();          // 幂等初始化
    std::vector<double> x{0, 1, 2, 3, 4}, y{0, 1, 4, 9, 16};
    termchart::api::plot(x, y);           // 零配置一行出图（examples/59_quick_plot.cpp）
}
```

## 快速判断该看哪篇

| 你想… | 看 |
| --- | --- |
| 画折线/柱状/散点 | guide/first_chart.md、charts/cartesian.md |
| 画流程图/思维导图/UML | graph/overview.md |
| 导出 SVG / HTML / JSON | guide/exporting.md、reference/backend_comparison.md |
| 在终端里显示位图 | guide/images.md |
| 解析 Mermaid / PlantUML / DOT | guide/dsl_reference.md |
| 自定义图表 / 光栅器 / 后端 | guide/custom_*.md |
| 用 C / Python 调 termchart（含坐标轴标签） | guide/c_api.md |
| 画 3D 散点/曲面、4D 线框（`math`、`chart` 的 spatial 子模块） | guide/three_d.md |
| 从 matplotlib 迁移过来 | guide/from_matplotlib.md |
| 把 termchart 移植到新平台 / 语言 / GUI 宿主 | guide/porting.md |
| 终端不支持真彩 / Kitty / Sixel 时怎么降级 | guide/degradation.md |
| 遇到显示异常 | troubleshooting.md、reference/faq.md |

## 当前能力口径

以 `docs/reference/capability_matrix.md`（手写）与 `ROADMAP.md`（唯一进度口径）为准；
模块依赖矩阵见 `docs/reference/module_matrix.md`（脚本生成，勿手改）。
