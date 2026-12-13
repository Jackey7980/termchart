# 导出：SVG / HTML / JSON / Markdown

## 三物种对照

| 想要什么 | 物种 | 后端 |
| --- | --- | --- |
| ANSI 彩色文本快照 | snapshot | `backend/snapshot/ansi_backend.hpp` |
| 纯文本 | snapshot | `backend/snapshot/text_backend.hpp` |
| HTML `<pre>`（终端外观） | snapshot | `backend/snapshot/html_pre_backend.hpp` |
| JSON（格数据） | snapshot | `backend/snapshot/json_backend.hpp` |
| SVG（矢量） | vector | `backend/vector/svg_backend.hpp` |
| HTML（语义文档） | structured | `backend/structured/html_backend.hpp` |
| Markdown | structured | `backend/structured/markdown_backend.hpp` |

## 用法（vector 物种为例）

```cpp
#include "termchart/scene/scene.hpp"
#include "termchart/backend/vector/svg_backend.hpp"

termchart::backend::vector::SvgBackend svg;
termchart::backend::vector::VectorOptions opt;   // scale=12, autofit=true
opt.autofit = true;                              // 用 Scene::bounds() 定 viewBox
svg.set_options(opt);
auto out = termchart::backend::vector::render_vector(svg, scene); // begin+render+end
```

snapshot / structured 同构：`render_snapshot(backend, buffer)`、
`render_structured(backend, doc)`。

## 选项

- `SnapshotOptions{depth=真彩, trim_trailing_blank=true}`：depth 只影响 ansi 后端；
- `VectorOptions{scale=12.0, autofit=true, width=640, height=480}`：
  autofit=false 时用给定画布尺寸；
- `StructuredOptions{title, css_class="termchart"}`。

## 完整链路

- 图表 → 导出：chart 经 `to_scene` 产出 `Scene` IR，统一两条下游——
  `canvas/scene_renderer` 收口进 `Canvas` → `to_buffer()` → snapshot 后端（ansi/text/html_pre/json）；
  或 `Scene` 直接喂 `backend/vector`（svg / pdf / tikz）；
- `draw(DrawContext)` 是这条链路的薄封装（建 Scene → `to_scene` → 动画 → 落格），图种只需实现 `to_scene`；
- 文档 → 导出：`Document`（段落/表格/图表块）→ structured 后端；
- 契约保证：后端只消费 IR，不认识图表类型（`backend > chart` 禁止边）——
  新图表类型零改动导出。

## 示例

examples/34_export_svg、35_export_html、36_export_json、37_export_latex、70_export_pdf。
C 面统一入口：`tc_chart_export`（`TC_OUT_*` 十种）/ `tc_chart_to_image`；见 [C ABI 与 Python 桥](c_api.md) §11。

## 现状与未做

- vector 物种已含 **SVG / PDF / TikZ / EPS**：`latex_backend.hpp` 输出 `tikzpicture`，
  `pdf_backend.hpp` 输出极简 PDF 1.4（线/填充/文本可用），`eps_backend.hpp` 输出 EPSF-1.2；
  `png_screenshot` 已落地（`backend/snapshot/png_screenshot.hpp`，CellBuffer → PNG 截图；
  每格填色块而非字形光栅化，要真字形走 protocol/ 的 sixel/kitty 路径）。
- 未做：PDF 的 `ArcOp` 仍以边界矩形近似、位图嵌入未做；PDF 字体仅 Helvetica 不嵌入；
  EPS 无独立示例（与 PDF/SVG 共用 Scene 通路）。
