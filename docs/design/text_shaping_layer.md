# L08_text_shaping：字符整形的结构落点

本文是 `docs/design/planning/多层扩容结构文档.md` 第 4.1 / 5.1 / 5.2 / 5.5 节与
`docs/design/planning/termchart-22层DAG架构技术整理.md` L08 段落的**落地对照表**。层号 `text_shaping=8`，
与 `document` 同层；零第三方依赖，以源码为准。

## 1. 边界与链路

```
UTF-32 文本 → script_analyzer（run/方向） → shaper_registry 选 ITextShaper
            → shape_run（查缓存 + 整形） → ShapeOutput（UPEM 字形） → 排版 / 画布
```

- L08 **不解析字体**（归 L06 `font/parse/`），**不选字体**（`FontSet::resolve()`），
  **不算像素**（输出为整数 UPEM），**不换行**（归 L11 排版）。越过任一条，整形层就开始
  依赖字号或字体实现细节。
- `ShapeInput::fonts` 是 `const font::FontSet*`（不持所有权）；每个 `GlyphInfo::font`
  记录产出它的 `FontFace::identity()`，回退字体混合时可区分来源。
- 失败走 `Result<ShapeOutput>`，不把整形失败退化成空字形。

## 2. 结构点 → 真实文件

| 结构点 | 真实落点 | 职责 |
| --- | --- | --- |
| `types.hpp` | `include/termchart/text_shaping/types.hpp` | `Direction` / `Script`（≤64 项）/ `GlyphInfo` / `ShapeInput` / `ShapeOutput` 与 `kGlyph*` 标记 |
| `core/script.hpp` | `core/script.hpp` | Script 枚举与 `script_bit` / 覆盖位图原语 |
| `core/script_analyzer.hpp` + `.cpp` | `core/script_analyzer.hpp`、`src/text_shaping/core/script_analyzer.cpp` | 简化 Bidi + run 切分；产 `TextRun{begin,end,script,direction}` |
| `i_text_shaper.hpp` + `.cpp` | `i_text_shaper.hpp`、`src/text_shaping/i_text_shaper.cpp` | 插件契约：`name()` / `coverage()`（uint64 脚本位图）/ `shape()` / `supports()` |
| `builtin/basic_shaper.hpp` + `.cpp` | `builtin/basic_shaper.hpp`、`src/text_shaping/builtin/basic_shaper.cpp` | 兜底 shaper：逐字形 + UPEM 度量；按注册顺序永远最后 |
| `shaper_registry.hpp` + `.cpp` | `shaper_registry.hpp`、`src/text_shaping/shaper_registry.cpp` | 注册顺序即优先级（取第一个覆盖者），`freeze()` / `ensure_basic()` |
| `glyph_allocator.hpp` + `.cpp` | `glyph_allocator.hpp`、`src/text_shaping/glyph_allocator.cpp` | **不引入虚基类**：`GlyphResource = std::pmr::memory_resource`，`FrameArena` 是可复用实现 |
| `core/shape_cache.hpp` + `.cpp` | `core/shape_cache.hpp`、`src/text_shaping/core/shape_cache.cpp` | LRU 缓存；键 = `FontSet::fingerprint()` × script × direction × features × 码点序列；`purge_font()` 只是加速回收 |
| `pipeline/shape_pipeline.hpp` + `.cpp` | `pipeline/shape_pipeline.hpp`、`src/text_shaping/pipeline/shape_pipeline.cpp` | 唯一执行入口：`shape_run` / `shape_text` / `total_advance_units` |

## 3. 从设计图收敛到源码的三处取舍

1. **度量用整数 UPEM，不是 float 像素**：整形与字号解耦，缓存可跨 DPI 复用；
   像素换算放在 L06 `FontFace::advance_px` / L11 排版。
2. **`void* font_handle` 换成 `const FontSet*`**：不透明指针无法发现"用了已销毁字体"；
   每个字形另记 `identity()`。
3. **分配器用 `std::pmr::memory_resource`**：原稿的 `GlyphAllocator` 虚基类没有必要，
   标准库抽象已够用（Arena 继承即可，测试可用栈上 pool）。

`shape_text` 的归并规则：`cluster` 统一抬成整段码点下标（run 内是局部下标，需加 `begin`）；
基础方向为 RTL 时倒序拼接 run；`missing_glyphs` 逐 run 累积。

## 4. 未落地（不要按已实现引用）

- HarfBuzz 级连写（阿拉伯文 / 印度语系）；当前 `basic_shaper` 只做逐字形。
- CJK 直立变体、竖排（竖排属于 L11 段落属性，不进整形接口）。
- `features` 位已定义（`kFeatureKerning` / `kFeatureLigatures`），`basic_shaper` 忽略。

## 5. 测试落点

`tests/unit/text_shaping/`：`test_script_analyzer.cpp`（run / 方向 / Common 归属）、
`test_shaping.cpp`（`ITextShaper` 契约与 basic shaper 输出）、
`test_shape_pipeline.cpp`（整段归并：cluster 偏移、RTL 顺序、缓存命中）。

## 6. 相邻层

- 字体来源：[font_layer.md](font_layer.md)（L06）。
- 分层规则：[layering.md](layering.md)；总览：[../architecture.md](../architecture.md)。
