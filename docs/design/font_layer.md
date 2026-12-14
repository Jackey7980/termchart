# L06_font：字体门面与格式解析归口

本文是 `docs/design/planning/多层扩容结构文档.md` 第 4.3/5.2 节与 `docs/design/planning/termchart-22层DAG架构技术整理.md`
L06 段落的**落地对照表**。层号 `font=6`，与 `raster` 同层；所有字体格式解析统一归
`font/parse/`，上层只通过 `FontFace` / `FontSet` 取字体。以源码为准。

## 1. 边界

- **不重复解析**：`font/parse/ttf_font` 负责 sfnt 容器 / cmap / loca / glyf / hmtx；
  `FontFace` 只是包装，不建第二份解析器。
- **不参与整形**：整形层只拿 UPEM 级裸度量（`glyph_index` / `advance_units` /
  `units_per_em`）和稳定的 `identity()`；字号换算与像素度量留给排版层。
- **不选字体**：码点 → 哪个字体由 `FontSet::resolve()` 决定，整形层拿的是已定字体链。
- **不静默降级**：字体缺失返回 `IoError` / `ParseError`，不"随便挑一个"。

`ttf()` 暴露给需要轮廓/位图的渲染侧（`raster`、`termchart_gui` 平行栈）与矢量后端；
整形层不得调用（见 `font_face.hpp` 注释）。

## 2. 结构点 → 真实文件

| 结构点 | 真实落点 | 职责 |
| --- | --- | --- |
| `font/font_face.hpp` + `.cpp` | `include/termchart/font/font_face.hpp`、`src/font/font_face.cpp` | 不可变字体句柄：`from_memory` / `load_file`、`identity()`、UPEM 度量、`advance_px` / `metrics_px` |
| `font/font_set.hpp` + `.cpp` | `font/font_set.hpp`、`src/font/font_set.cpp` | 主字体 + 后备链（顺序即优先级）；`resolve` / `resolve_or_primary`、`fingerprint()` 供字形缓存做键 |
| `font/font_database.hpp` + `.cpp` | `font/font_database.hpp`、`src/font/font_database.cpp` | 搜索目录、路径级解析缓存、`find_family`（文件名主干匹配）、`default_font` |
| `font/parse/ttf_font.hpp` + `.cpp` | `font/parse/ttf_font.hpp`、`src/font/parse/ttf_font.cpp` | **唯一字体解析归口**：`TtfFont` / `TtfMetrics` / `TtfGlyph` / `GlyphOutline` |
| 原 `media/image/ttf_font.*` | 已迁入 `font/parse/ttf_font.*` | `media` 只管图像/视频编解码，不再认识字体 |
| `L06_font/`（规划稿中的 FreeType / HarfBuzz 子模块） | **未采用** | 自研 TTF 解析 + 上层门面；零第三方依赖；无 hinting |
| 内置点阵回退 | `termchart_gui` 平行栈（`docs/design/gui_stack.md`） | TTF 不可用时 5×7 点阵，不进核心 `font` 模块 |

## 3. 关键约定

1. `identity()` 进程内唯一（每次成功加载递增，空字体为 0）。`FontSet::fingerprint()` 是
   identity 序列的 FNV-1a；字体换了键就变，旧字形缓存自然失效，不依赖"通知失效"。
2. `FontFace` 构造完成后全部查询只读，可跨线程并发；默认构造的"空字体"合法，
   查询返回 0/false，不是错误。
3. `FontDatabase` 单例，同一路径只解析一次；家族名匹配只做文件名级（零依赖解析
   `name` 表收益低）。
4. 错误策略：表缺失 / 越界 → `ParseError`，参数非法 → `InvalidArgument`，
   文件打不开 → `IoError`。

## 4. 测试落点

`tests/unit/font/`：`test_font_face.cpp`、`test_font_set.cpp`、
`test_ttf_font.cpp`、`test_ttf_font_outline.cpp` 与夹具 `synthetic_font.hpp`。

## 5. 相邻层

- 下游整形：[text_shaping_layer.md](text_shaping_layer.md)（L08）。
- GUI 侧字体使用：[gui_stack.md](gui_stack.md)；分层规则：[layering.md](layering.md)。
