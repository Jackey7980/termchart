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
| `font/transform/` 写侧（2026-12-30） | `include/termchart/font/transform/{sfnt_writer,woff_writer,subset,font_validate}.hpp`、`src/font/transform/*` | 纯字节进纯字节出：TTF/OTF/TTC/OTC 打包、WOFF/WOFF2 写出、子集化、结构校验（不参与渲染主链路） |
| `font/transform/` 文件操作（P6，2027-01-01） | `include/termchart/font/transform/{ttx,instance,font_merge,table_edit}.hpp`、`src/font/transform/*` | TTX 式 XML 往返（dump/compile）、可变字体静态实例固化（glyf + CFF2）、glyf 字体合并、表集合读写与 `name` 表家族改名 |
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

`tests/unit/font/`：`test_font_face.cpp`、`test_font_set.cpp`、`test_ttf_font.cpp`、
`test_ttf_font_outline.cpp`、`test_glyph_rasterizer.cpp`、`test_font_backend_p0.cpp`、
`test_font_cff.cpp`、`test_font_cff2.cpp`、`test_font_woff.cpp`、`test_font_woff2.cpp`、
`test_font_variable.cpp`、`test_font_color.cpp`、`test_font_bdf.cpp`、`test_font_pcf.cpp`、
`test_font_fnt.cpp`、`test_font_type1.cpp`、`test_font_pfr.cpp`、`test_font_dfont.cpp`、
`test_font_ufo.cpp`、写侧 `test_sfnt_writer_transform.cpp`、`test_woff_writer_transform.cpp`、
`test_font_validate_transform.cpp`、`test_subset_transform.cpp`、
`test_ttx_transform.cpp`、`test_instance_transform.cpp`、`test_font_merge_transform.cpp`、
`test_table_edit_transform.cpp`，夹具 `synthetic_font.hpp`、
`transform_fixture.hpp`、`woff2_fixtures.hpp`、`zlib_fixtures.hpp`；
公共 XML 解析器测试在 `tests/unit/io/test_xml.cpp`。字体层 fuzz 目标在
`tests/fuzz/fuzz_font_{parse,write,ttx,ufo}.cpp`（共享种子 `tests/fuzz/font_fuzz_seeds.hpp`）；
WOFF2 fontTools 对拍脚本在 `tools/verify_woff2_parity.py`（解码）与
`tools/verify_woff2_encode_parity.py`（编码）。

## 5. 相邻层

- 下游整形：[text_shaping_layer.md](text_shaping_layer.md)（L08）。
- GUI 侧字体使用：[gui_stack.md](gui_stack.md)；分层规则：[layering.md](layering.md)。
- 全格式扩容计划（P0–P6 已落地，含 WOFF2 变换版编码与复合点匹配）：见本文 §6。

## 6. 扩容计划：全格式覆盖（对标 FreeType + FontTools 能力面）

> 状态（2027-01-01）：**P0–P4 已落地，P5 写侧已落地 `sfnt_writer` / `woff_writer`（含 WOFF2 编码与 glyf/loca 变换版编码）/ `subset`（含 SVG 表子集化）/ `font_validate` / `font_convert`（含 sfnt/TTC/WOFF/WOFF2→UFO 写回），并新增保留曲线通道 `glyph_curve`（`TtfFont::glyph_curve_by_id`、`CffBackend::outline_curve`、`UfoBackend::outline_curve`）；P6 文件操作（`ttx` / `instance` / `font_merge` / `table_edit`）与复合分量点匹配落地，字体层 fuzz 目标与 WOFF2 编解码 fontTools 对拍脚本入册**（PFR 提前随 P4 完成；仅剩 METAFONT 宏语言未做，现状口径以 §2、§6.2、§6.4 与源码为准）。本计划的目标是
> 把字体层从"只用 TTF-glyf"扩到"FreeType 能力面的解析/渲染支撑 + FontTools 能力面的
> 文件操作"，**全部落进既有 `font/` 架构**，不改变 `FontFace` 对上层的最小契约。

### 6.1 定位、原则与非目标

FreeType（C，FTL/GPLv2 双许可，约 20 万行）是**渲染引擎能力上限参考**：20+ driver 把各类
容器/轮廓/位图栅格化成像素；FontTools（Python，MIT，几万行）是**字体文件操作库参考**：
改结构、转格式、做子集、校验，不出像素。本层把两者能力面**全部**纳入规划，但只是
**能力对标**——一律依据公开规范自研 C++ 实现，**不搬运 FreeType 源码**（避免 FTL/GPL 传染）、
不引入 FontTools/HarfBuzz 运行时本体。

所有扩容遵守以下既有原则：

- **唯一归口**：所有字体格式解析只进 `font/parse/<format>_font.hpp` + `.cpp`（成对，头实现同路径同名），
  不散落 `media/`、`gui/`、`raster/`；位图/图像载荷解码复用 `media` 既有零依赖解码器。
- **门面不变**：上层（整形/排版/渲染）只认 `FontFace` / `FontSet` 门面与 UPEM 度量，感知不到格式差异。
- **零第三方依赖不变**：zlib、brotli、Type1 eexec、BDF/PCF/UFO 解析**均自研**（可参考仓库
  `media/image/png.cpp` 的 inflate 思路，但实现归 `font/` 或抽公共，不引外部库）。
- **fail-loud 不变**：格式不支持或表缺失返回 `Unsupported` / `ParseError`，不静默回退；
  空字体（默认构造）仍是合法值。
- **不做 hinting**：TrueType 字节码、CFF hint 算子、PDF/AFM 度量照旧**不执行**（非本计划目标）；
  有 hint 指令的字节正确跳过即可。
- **三个出口不变**：UPEM 度量、矢量轮廓（`GlyphOutline`，折线轮廓）、位图（`TtfGlyph` 语义）。
  颜色字形只额外增加"真彩 RGBA 位图"这一种表达能力（见 §6.5.4）。
- **读写分域**：`font/parse/` 只读解析（并供渲染），`font/transform/` 负责写出/转换/子集/校验；
  写侧不是渲染主链路依赖，不反向依赖更高层。
- **可渐进验收**：每个新格式独立成文件、独立测试；`FontFace::ttf()` 旁路保留，旧路径行为与测试零变化。

**明确非目标**（详见 §6.11）：METAFONT 宏语言源文件、hinting 执行、字形整形（GSUB/GPOS/kerning，
属 L08 `text_shaping`）、引入 FreeType/FontTools/HarfBuzz 本体、内嵌 SVG 的完整浏览器级渲染。

### 6.2 现状基线（2026-12-15 源码核对）

| 项 | 现状 | 源码依据 |
| --- | --- | --- |
| 公开面 | `font_face`（唯一句柄 + UPEM/像素度量 + `ttf()`）、`font_set`（覆盖优先回退链 + `fingerprint()`）、`font_database`（搜索路径 + 路径缓存 + 文件名主干家族匹配） | `include/termchart/font/*.hpp` |
| 唯一解析器 | `parse/ttf_font`：sfnt 版本 `0x00010000` 与 `'true'`；`'ttcf'` 只取**第一个**字体；cmap format 4（BMP）与 12（全 Unicode）；glyf 简单+复合轮廓（深度上限 8、循环防护）；loca 短/长；hhea/hmtx；二次贝塞尔自适应展平 → 非零环绕扫描线 → 4x4 超采样 → alpha；glyph cache（码点 + 0.25px 量化尺寸） | `src/font/parse/ttf_font.cpp` |
| 数据结构 | `TtfMetrics`（ascent/descent/line_gap + `line_height()`）；`TtfGlyph`（RGBA 位图，RGB 恒 255、A 为覆盖率；left/top/advance_x）；`GlyphOutline`（扁平多边形轮廓 + advance_x/left/top） | `include/termchart/font/parse/ttf_font.hpp` |
| 失败语义 | `ParseError`（表缺失/越界）、`Unsupported`（只有 `'CFF '` 无 `'glyf'`）、`OutOfRange`（复合过深/长度溢出）、`InvalidArgument`、`IoError`；`ErrorCode` 枚举见 `core/error.hpp` | 同上 + `include/termchart/core/error.hpp` |
| 已落地解析后端（2026-12-30） | `sfnt_reader`（表目录/校验和）、`cff_font`（CFF/CFF2）、`woff_font`（自研 inflate）、`woff2_font`（自研 brotli + glyf/loca/hmtx 还原）、`variation_font`（fvar/avar/gvar/HVAR）、`color_font`（COLR v0/v1+CPAL、SVG、sbix、CBDT/CBLC、EBDT/EBLC）、`bdf_font`、`pcf_font`、`fnt_font`（FNT/FON）、`type1_font`（PFA/PFB、CID-keyed、Type 42）、`pfr_font`（PFR0）、`dfont_font`（资源叉）、`ufo_font`（复用 `io/xml` 解析 plist/glif）；`load_font` 统一嗅探分发 | `src/font/parse/*.hpp`、`include/termchart/io/xml.hpp` |
| 已落地写侧（2026-12-31） | `font/transform/`：`sfnt_writer`（TTF/OTF/TTC/OTC 打包、表对齐/校验和、DSIG 默认丢弃、`read_tables`/`normalize_sfnt`）、`woff_writer`（WOFF 1.0 zlib、WOFF2 自研 brotli 与 glyf/loca 变换版编码、`ttcf` 集合写出）、`subset`（glyf/CFF 子集闭包与表重建、SVG 表子集化）、`font_validate`（sfnt/TTC/WOFF/WOFF2 结构校验诊断，只报告不改写）、`font_convert`（TTF↔OTF 曲线互转、CFF2→CFF1 默认实例重建、WOFF/WOFF2/TTC 解包直通、UFO→sfnt 与 sfnt/TTC/WOFF/WOFF2→UFO 写回）；保留曲线通道 `glyph_curve.hpp` + 三后端 `outline_curve`/`glyph_curve_by_id` | `include/termchart/font/transform/*.hpp`、`src/font/transform/*`、`include/termchart/font/parse/glyph_curve.hpp` |
| 已落地 P6 文件操作（2027-01-01） | `ttx`（TTX 式 XML dump/compile 往返：结构化 head/hhea/maxp/hmtx/cmap/name/post/loca/glyf，其余表 raw hex 原样回写）、`instance`（可变字体静态实例固化：glyf 走保留曲线通道重建 glyf/loca/hmtx，CFF2 按 coords blend 后重建 CFF1）、`font_merge`（glyf 字体合并：字形拼接、复合分量重定基、cmap 碰撞策略、度量表重建）、`table_edit`（表集合 load/save、replace/remove、rename_family） | `include/termchart/font/transform/{ttx,instance,font_merge,table_edit}.hpp`、`src/font/transform/*`、内部共享构建件 `src/font/transform/sfnt_builders.*` |
| 未支持（本计划对象） | METAFONT 宏语言源码 | `docs/design/font_layer.md` §6.4 |
| Type 1 侧（2026-12-28 落地） | `type1_font`：PFA（十六进制 eexec）/ PFB 分段容器、eexec 与 CharString 流密码（lenIV，-1 明文）、Private/Subrs/CharStrings、解释器（hsbw/rlineto/hlineto/vlineto/rrcurveto/hvcurveto/vhcurveto/rmoveto/hmoveto/vmoveto/callsubr/seac/setcurrentpoint 等）、自适应编码数组、CID-keyed（FDArray/FDSelect/`cidNNNNN`）、Type 42（`/sfnts` 十六进制数组与字面字符串 → 内嵌 sfnt 递归加载）；`callothersubr`（flex）显式 `Unsupported` | `src/font/parse/type1_font.cpp`、`tests/unit/font/test_font_type1.cpp` |
| 测试 | `tests/unit/font/`：`test_font_face`、`test_font_set`、`test_ttf_font`、`test_ttf_font_outline`、夹具 `synthetic_font.hpp`（程序合成确定字节流） | `tests/unit/font/` |

### 6.3 目录与文件蓝图

`font/` 仍为一级模块（L06），不新增模块、不动层号与 `cmake/TermchartModules.cmake`。规划落点：

```
include/termchart/font/
  font_face.hpp / font_set.hpp / font_database.hpp   # 既有门面（仅扩充，不换契约）
  parse/                                             # 唯一解析归口
    ttf_font.hpp          # 已有：sfnt/glyf + 二次光栅化 + cache
    glyph_rasterizer.hpp  # 新增：二次/三次展平 + 扫描线 + 4x4 超采样（共享光栅器）
    sfnt_reader.hpp       # 新增：sfnt 目录/表访问/集合面索引/校验（内部共享底座；TTC/OTC 面索引并入此文件）
    font_backend.hpp      # 公开缝：FontBackend 抽象接口 + LoadOptions + VariationCoords（入 single_include）
    cff_font.hpp          # 新增：OTF-CFF / CFF2（Type2 CharString、CID）
    woff_font.hpp         # 新增：WOFF 解包（zlib inflate）
    woff2_font.hpp        # 新增：WOFF2 解包（brotli + glyf/loca/hmtx 变换还原）
    variation_font.hpp    # 新增：fvar/avar/gvar/HVAR 共享引擎
    color_font.hpp        # 新增：COLR/CPAL、SVG、sbix、CBDT/CBLC、EBDT/EBLC
    bdf_font.hpp          # 新增：BDF 文本点阵
    pcf_font.hpp          # 新增：PCF 二进制点阵
    fnt_font.hpp          # 新增：Windows FNT / FON(NE)
    type1_font.hpp        # 新增：Type1 PFA/PFB、CID-keyed、Type42
    pfr_font.hpp          # 新增：Bitstream PFR（最低优先）
    dfont_font.hpp        # 新增：Mac dfont（资源叉容器）
    ufo_font.hpp          # 新增：UFO v1/v2/v3（目录形态，读写）
  transform/                                          # 新增：FontTools 对照写侧
    sfnt_writer.hpp       # 容器重建/表对齐/校验和
    woff_writer.hpp       # WOFF/WOFF2 写出
    subset.hpp            # 子集化
    font_convert.hpp      # 格式转换
    font_validate.hpp     # 结构校验
src/font/
  font_face.cpp / font_set.cpp / font_database.cpp   # 既有
  parse/<format>_font.cpp # 与公开头一一对应；各格式后端实现类在此私有头
  parse/font_backend.cpp  # FontBackend 虚表锚点（接口声明在公开头 font_backend.hpp）
  transform/<name>.cpp
tests/unit/font/
  synthetic_font.hpp      # 已有 TTF 合成夹具
  test_<format>_font.cpp  # 每格式至少一个（见 §6.10）
```

约定：公开头只暴露值类型与门面（格式无关抽象缝 `FontBackend` 与 `LoadOptions`/`VariationCoords`
声明在公开头 `include/termchart/font/parse/font_backend.hpp`），各格式后端实现类（`CffBackend` /
`UfoBackend` 等）放 `src/font/parse/` 私有头；
公开头不得出现平台 `#ifdef`；所有 `.cpp` 编译为相同 C++ 标准、无异常抛出（`noexcept` 接口）、
不引入 RTTI 依赖。新增公开头必须带文档注释并过文档覆盖棘轮（§6.10）。

### 6.4 解析器落点总表（一项不漏）

| 能力/格式 | FontTools | FreeType driver | 本层落点（`font/parse/`） | 关键依赖/难点 | 现状 |
| --- | --- | --- | --- | --- | --- |
| sfnt 容器 TTF | ✅ 读写 | TrueType | `ttf_font` + 新增 `sfnt_reader` | 表目录/校验和/tag 解析公共底座 | ✅ 已有（glyf 路径） |
| sfnt 容器 OTF | ✅ 读写 | CFF / Type1 | `cff_font`（同 sfnt 容器，换轮廓源） | CFF 'CFF ' 表 → Type2 CharString | ✅ 已落地（含 CID-keyed，`test_font_cff*`） |
| sfnt 集合 TTC | ✅ 读写 | TrueType 集合 | `sfnt_reader`（`SfntReader::open(face_index)` 面索引；无独立 collection_font 文件） | 按 `face_index` 枚举 | ✅ 已落地（`SfntReader` 按 face 取表） |
| 集合 OTC | ✅ 读写 | CFF 集合 | `sfnt_reader` + `cff_font` | `ttcf` + CFF 表共享子表 | ✅ 已落地（face 二次嗅探走 CFF 后端） |
| Web WOFF | ✅ 读写（zlib） | WOFF | `woff_font`（容器解包后委托 sfnt） | 自带 inflate | ✅ 已落地（`test_font_woff.cpp`） |
| Web WOFF2 | ✅ 读写（brotli） | WOFF2 | `woff2_font`（容器解包 + glyf/loca 变换还原） | **自研 brotli 解压** + 变换表（glyf/loca/hmtx 重建） | ✅ 已落地（`test_font_woff2.cpp`） |
| 轮廓 glyf | ✅ | TrueType driver | `ttf_font`（`glyf`+`loca`） | 已支持简单/复合轮廓、二次贝塞尔 | ✅ 已有 |
| 轮廓 CFF（Type2 CharString，含 CID-keyed） | ✅ | CFF driver | `cff_font` | 立方贝塞尔、CharString 解释器、FDArray/FDSelect、CID | ✅ 已落地 |
| 轮廓 CFF2（可变） | ✅ | CFF2 driver | `cff_font`（CFF2 表变异路径） | CFF2 去名称/key 表，依赖 `variation` 轴插值 | ✅ 已落地（CFF2 blend） |
| 可变字体 fvar | ✅ varLib | `fvar` 表 | `variation_font`（轴定义/命名实例） | 轴范围的归一化 | ✅ 已落地 |
| 可变字体 gvar | ✅ varLib | `gvar` 表 | `variation_font`（glyf 增量） | 逐字形 tuple/共享元组、IUP 插值 | ✅ 已落地 |
| 可变字体 HVAR | ✅ varLib | `HVAR` 表 | `variation_font`（水平度量增量） | 度量映射表 | ✅ 已落地 |
| 可变字体 avar | ✅ varLib | `avar` 表 | `variation_font`（轴映射分段线性） | 归一化修正表 | ✅ 已落地 |
| 彩色 COLR / CPAL（含 v0/v1） | ✅ | COLR v0/v1 | `color_font`（`COLR`+`CPAL` 分层） | 图层树/渐变/混合模式（v1）；输出真彩 RGBA | ✅ 已落地（`colr_v1`） |
| 彩色 SVG 表 | ✅ | SVG | `color_font`（`SVG ` 表） | 自持最小 SVG 解析子集（`svg_glyph`），不反向依赖 L16 | ✅ 已落地 |
| 彩色 sbix | ✅ | sbix | `color_font`（PNG/JPEG 载荷） | 载荷解码复用 `media/image/decoder` | ✅ 已落地 |
| 彩色 CBDT / CBLC | ✅ | CBDT | `color_font`（位图索引 + PNG 载荷） | `CBLC` 索引 + PNG 数据复用 `media/image/png` | ✅ 已落地 |
| 位图 BDF | ❌（不直接支持） | BDF | `bdf_font`（纯文本点阵） | 文本解析、ENCODING/BBX/BITMAP、属性 | ✅ 已落地（`test_font_bdf.cpp`） |
| 位图 PCF | ❌（不直接支持） | PCF | `pcf_font`（二进制点阵） | 目录/表/压缩度量与位图（trie 可选） | ✅ 已落地（`test_font_pcf.cpp`） |
| 位图 Windows FNT | ❌（不直接支持） | FNT | `fnt_font` | FNT 头 + 位图数组 | ✅ 已落地（`test_font_fnt.cpp`） |
| 位图 Windows FON（NE 资源） | ❌（不直接支持） | FON | `fnt_font`（NE 容器解包 → 多个 FNT） | NE 资源表解析 | ✅ 已落地 |
| 位图 EBDT/EBLC（含嵌入式） | ✅（底层表） | 内嵌 | `color_font` 或 `fnt_font` | 现有明确不解析，归此期补齐 | ✅ 已落地 |
| 其他容器 UFO v1/v2/v3 | ✅ | — | `ufo_font`（目录：`plist`+`glif`） | 复用公共 `io/xml` 解析器；只读，v1/v2/v3 三版本夹具 | ✅ 已落地（`test_font_ufo.cpp`） |
| 其他轮廓 Type 1（PFA/PFB） | ✅ | Type 1 driver | `type1_font` | eexec 加密解密、CharString、Subrs | ✅ 已落地（`callothersubr` flex 显式 `Unsupported`） |
| Type 1 CID-keyed | ✅ | Type 1 driver | `type1_font`（CID 路径） | CIDFontInfo/CMAP/子字体 | ✅ 已落地 |
| 其他 Type 42 | ✅ | Type 42 driver | `type1_font`（sfnt 内嵌 PostScript） | 同 Type1 + sfnt 表壳 | ✅ 已落地 |
| 其他 PFR | ❌ | PFR driver | `pfr_font` | Bitstream PFR0：simple/compound GPS、aux、字符表 | ✅ 已落地（2026-12-30，提前随 P4 完成） |
| 其他 Mac dfont | ✅ | Mac dfont | `dfont_font`（资源叉容器） | 把 `sfnt`/`CFF` 资源包装成多 face；含资源叉布局 | ✅ 已落地（`test_font_dfont.cpp`） |
| METAFONT | ❌（不直接支持；FreeType 亦无） | ❌ | 不落解析器 | 宏语言源文件非二进制字体格式；如需仅可支持编译产物 GF/PK（本期不做） | ⛔ 明确不支持 |

> 注 1：上表把 FreeType/FontTools 两边清单合并去重；`EBDT/EBLC` 是拆分"位图字形表"的配套表，
> 原生 TTF 位图与 `CBDT/CBLC` 共用位图索引结构，故与彩色位图同批补齐。
>
> 注 2："FontTools 读写"项在本计划中**读写两侧都有落点**：读/解析归 `font/parse/`（§6.4–§6.6），
> 写/转换/子集/校验归 `font/transform/`（§6.7）；"现状"列只描述今天的代码，不是目标能力上限。

### 6.5 公共底座与门面演进（格式无关化，不改上层用法）

现有 `FontFace` 只内嵌 `parse::TtfFont`；扩容必须让门面**与格式无关**，同时保持既有
UPEM 度量契约、线程契约与旧调用方（`raster`、`gui`、矢量后端对 `ttf()` 的使用）不回归。

#### 6.5.1 `parse/sfnt_reader`：唯一 sfnt 表访问底座

- **职责**：解析 sfnt offset table、表记录（`tag`/`checkSum`/`offset`/`length`）、按 tag 查表并
  返回**带越界检查的只读 span**；提供 `head`（`unitsPerEm`/`indexToLocFormat`/`bbox`）、`maxp`
  （`numGlyphs`）、`hhea`/`hmtx`（`numberOfHMetrics`，末尾步进值重复规则）、`cmap` 公共解析
  与 `ttcf` 面索引（`face_count`/按面取 offset table）。`ttf_font` 改为建在其上的薄封装，
  `cff_font`、`collection_font`、`variation_font`、`color_font` 共用同一底座，禁止各写一套表目录解析。
- **字节所有权**：沿用现有语义——`load()` 把输入复制进 `Impl`（`TtfFont::Impl::data`），
  `from_memory` 返回后调用方缓冲可释放，不存在悬垂 span；所有 span 生命周期 ≤ 字体对象。
- **校验分工**：读路径**强制**检查表目录、偏移/长度加法溢出、表体越界与必要字段合法性；
  **不因校验和不符拒绝加载**（存量字体校验和常陈旧，拒绝会伤兼容性）；校验和与
  `head.checkSumAdjustment` 的严格检查放在 `transform/font_validate`（§6.7）。
- **cmap 扩展**：现有 4/12 与平台子表选择序保持原样；增量支持 format 0/6（简单单字节/单区间
  映射，兼容旧字体）与 format 13（同图多码点）；format 14（Unicode Variation Sequences）列为
  可选增强，不影响主路径（缺省按基础码点解析）。每子表长度、`segCount` 奇偶、二分查找越界全部
  检查；`cmap` 缺失**保持 fail-loud**，按 `ParseError`（与现状一致），仅在 `transform/font_validate`
  里给更细的诊断。
- **集合（TTC/OTC）**：`'ttcf'` 目录给出各 face 的 offset table 位置；face 0 为默认（与现状
  "取第一个字体"兼容），新增 `LoadOptions::face_index` 供调用方显式选择，越界返回 `OutOfRange`。

#### 6.5.2 `FontBackend`（公开抽象缝，`include/termchart/font/parse/font_backend.hpp`）

- 抽象缝声明在公开头 `include/termchart/font/parse/font_backend.hpp`（入 `single_include` 与文档覆盖门禁）；
  各格式后端实现类（`CffBackend` / `UfoBackend` 等）放 `src/font/parse/` 私有头；公开的
  各格式 `XxxFont` 类保持与 `TtfFont` 一致的外观（`load` / `valid` / `metrics` / `glyph` /
  `advance` / `glyph_outline` / UPEM 查询 / `identity`），由 `FontFace` 按嗅探结果适配。
- 最小虚接口（全部 `noexcept`，错误用 `ErrorCode`/`Result`，不抛异常）：

  | 方法 | 语义 |
  | --- | --- |
  | `valid()` / `units_per_em()` / `glyph_count()` | 与现有 `FontFace` 同义；位图字体 `UPEM` 取最近 strike 的 `PIXEL_SIZE`（见 §6.6.7–§6.6.9） |
  | `glyph_index(char32_t)` | 码点 → 字形号；缺失返回 0（.notdef），不报错 |
  | `advance_units(uint16_t g)` | UPEM 级整数步进（含 hmtx/HVAR/CFF 宽度等，按字体已有信息） |
  | `outline_units(uint16_t g, GlyphPath&)` | 字体单位轮廓（二次/三次曲线段），格式私有实现；位图字体返回 `Unsupported` |
  | `bitmap(uint16_t g, double px, GlyphBitmap&)` | 像素级位图：矢量字体走共享光栅器，位图字体/彩色位图直接取表 |
  | `family_name()`（可选） | 从 `name` 表解码 UTF-16BE 家族名；缺省返回空，不报错 |

- **光栅化下沉为共享件**：把现有 `ttf_font.cpp` 里的二次贝塞尔展平 → 非零环绕扫描线 →
  4x4 超采样抽到 `parse/glyph_rasterizer.hpp/.cpp`（输入统一的 `GlyphPath`，含二次/三次段），
  `ttf_font`、`cff_font`、`type1_font` 共用；CFF/Type1 的三次贝塞尔用自适应细分（与现有二次
  同一像素误差阈值）接入同一扫描线。抽离前后 `ttf_font` 输出位图必须逐像素不变（回归测试锁死）。
- **格式嗅探**：`FontFace` 加载时按"结构嗅探优先、魔数兜底"识别，不要求调用方指定格式：

  | 顺序 | 判据 | 进入 |
  | --- | --- | --- |
  | 1 | 偏移 0 为 `0x00010000`、`'true'`、`'OTTO'`、`'typ1'` | `sfnt_reader`（按 `glyf`/`CFF `/`CFF2`/`typ1` 表选后端） |
  | 2 | `'ttcf'` | `collection_font` → 逐 face 走 sfnt |
  | 3 | `'wOFF'` / `'wOF2'` | `woff_font` / `woff2_font` 解包后委托 sfnt |
  | 4 | `%!PS-AdobeFont` / `%!FontType1` 或 PFB 头 `0x80 0x01` | `type1_font` |
  | 5 | 首行 `STARTFONT ` | `bdf_font`（gzip 魔数 `1f 8b` 且解包后为 BDF 亦接受） |
  | 6 | PCF 魔数（`01 66 63 70` 等） | `pcf_font`（gzip 包装可选，复用同一 inflate） |
  | 7 | MZ/NE 容器（`NE` 资源表内含 FNT 资源）或 FNT 头 | `fnt_font` |
  | 8 | Mac 资源叉（资源映射含 `'sfnt'`/`'CFF '` 资源） | `dfont_font` |
  | 9 | 目录路径（含 `metainfo.plist` + `glyphs/`） | `ufo_font`（仅目录加载路径） |
  | 10 | 其他 | `Unsupported`（不猜测扩展名） |

#### 6.5.3 `FontFace` / `FontSet` / `FontDatabase` 的增量契约

1. **入口扩展不改旧签名**：新增 `LoadOptions { std::uint32_t face_index = 0; VariationCoords variations{}; }`
   （`VariationCoords` 为轴 tag → 归一化值的小容器，默认空=默认实例）；`from_memory(data, size)`
   与 `load_file(path)` 保持原样等价于默认 `LoadOptions`。`FontDatabase::load(path)` 同理可带选项。
2. **identity**：仍为进程内单调递增唯一值；同一字节流以不同 `face_index` 或不同 `variations`
   加载得到**不同 identity**（缓存键自然区分）；默认实例与静态字体等价。`FontSet::fingerprint()`
   仍是 identity 序列的 FNV-1a，字体换/链序变即失效，不引入"通知失效"。
3. **`ttf()` 兼容旁路**：保留现有 `const parse::TtfFont& ttf()` 返回；glyf 字体行为不变。
   非 glyf（CFF/位图/Type1…）返回静态无效 `TtfFont`（`valid()==false`），旧调用方按 `valid()`
   判断；新代码迁移到 `FontFace` 的格式无关方法：新增 `glyph(codepoint, pixel_size)`、
   `glyph_outline(codepoint, pixel_size)`、`metrics(pixel_size)`、`advance(cp, px)`（返回/行为
   与现有 `ttf()` 转发一致），使 `raster`/`gui`/矢量后端无需感知格式。
4. **构造后不可变 + 可跨线程读**：UPEM 度量、轮廓解析、`outline_units` 无状态只读；
   `glyph()` 的位图 cache 保留"无锁、同一实例不并发写 cache"的既有文档约束（多线程时每线程
   独立实例，或只调无 cache 查询），不偷偷加锁拖慢热路径。
5. **错误语义不变**：表缺失/越界 → `ParseError`；格式不支持或某字形无该类资源（位图字体要
   `outline`、SVG 表需渲染而暂不支持）→ `Unsupported`；下标/递归越界 → `OutOfRange`；
   参数非法 → `InvalidArgument`；打开/读取失败 → `IoError`。空字体仍合法（查询 0/false）。

#### 6.5.4 轮廓与位图数据契约

- **矢量轮廓**：公开 `GlyphOutline` 仍是"像素空间、y 向下、已展平多边形轮廓"，不把曲线段
  暴露给旧调用方；内部 `GlyphPath` 保留二次/三次控制点，展平只在光栅化/轮廓出口发生。
  CFF/Type1/CFF2 的立方贝塞尔用自适应细分展成折线后，复用同一 `GlyphOutline` 结构。
- **位图与颜色**：沿用 `media::image::Bitmap`（RGBA 8-bit，**直通 alpha**，合成语义与
  `Bitmap::blit_over` 的 source-over 一致）。灰度/矢量字形维持现有约定（RGB=255、A=覆盖率），
  **完全不变**；彩色字形（COLR/CPAL、SVG、sbix、CBDT/CBLC）输出真彩 RGBA（A 为覆盖/透明度），
  调用方按同一 `TtfGlyph`/`GlyphBitmap` 结构消费。新增类型别名 `using GlyphBitmap = TtfGlyph;`
  （放在 `parse/ttf_font.hpp` 后向兼容，旧名不删）。
- **缓存键**：沿用 `(码点, 0.25px 量化尺寸)`；variation 实例已由 identity 隔离；位图字体若按
  "最近 strike"选择，缓存键仍以请求量化尺寸为准（选择结果对该字体实例是确定的）。颜色字形
  与灰度字形共用同一缓存。
- **坐标系不变量**：`left/top` 相对笔触原点（y 向下），`advance_x` 为像素步进；所有新后端
  必须先在字体单位产出轮廓/度量，再统一按 `pixel_size / units_per_em` 缩放，禁止各自换算出
  第二套像素度量。

### 6.6 逐格式技术规格与验收要点

> 每小节按"容器/表布局要点 → 本层读取与输出 → 边界与错误 → 验收"组织；规范以 OpenType /
> WOFF / WOFF2 / CFF / Type1 / BDF / PCF / FNT / UFO 公开文档为准，本文只锁定本层取舍。

#### 6.6.1 SFNT：TTF / OTF / TTC / OTC（P0–P1）

- **容器**：sfnt 版本 `0x00010000`（TrueType）与 `'true'`（Apple TrueType）走 `glyf`；`'OTTO'`
  走 `CFF ` 或 `CFF2`；`'typ1'` 归 Type 42（§6.6.10）。`ttcf` 集合（TTC/OTC）头含版本、`numFonts`
  与每 face 的 offset table 偏移；各 face 共享部分表体但目录独立。`face_index` 越界 → `OutOfRange`。
- **必需表**：按轮廓类型区分——`glyf` 需要 `head`/`maxp`/`hhea`/`hmtx`/`cmap`/`loca`/`glyf`；
  CFF 需要 `head`/`maxp`/`hhea`/`hmtx`/`cmap`/`CFF `（CFF2 为 `CFF2` + `fvar`）。缺任一必需表
  → `ParseError`（不猜测、不"尽力而为"）。
- **公共表要点**：`head.unitsPerEm ∈ [16, 16384]`、`indexToLocFormat ∈ {0,1}`；
  `numberOfHMetrics` 在 `[1, numGlyphs]`，末条步进重复覆盖剩余字形；`loca` 长度 ≥ `(numGlyphs+1)`
  项、偏移单调不降且 ≤ `glyf` 长度；`cmap` 按 §6.5.1 选择与扩展。`name` 可选解析用于
  `family_name()`（UTF-16BE 解码，遇到坏记录忽略该记录而非整字体失败）。
- **glyf 增量**：现有简单/复合轮廓保持；**复合分量点匹配已实现**（`ARGS_ARE_XY_VALUES=0`：先
  施加分量线性变换，再按父子字形原始存储点号求平移——`arg1` 为父字形此前已叠加分量的点集索引、
  `arg2` 为子字形原始点索引，父点与子变换后点对齐，与 fontTools `_getCoordinates` 语义一致；
  索引越界回退零偏移），`WE_HAVE_INSTRUCTIONS` 跳过指令区、复合深度/分量数上限沿用现有防护；
  `USE_MY_METRICS` 只影响度量读取，不引入 hinting。
- **TTC/OTC**：`SfntReader::open(face_index)` 枚举/选择 face（供 `FontDatabase` 展示与 `face_index`
  选择；未单列 `collection_font.hpp`），默认 face 0 与现状一致；OTC 的 CFF 共享表只解析一次、
  按 face 取 charstrings 集。
- **验收**：既有 `test_ttf_font*` 全绿且位图逐字节不变；新增 TTC 合成夹具（两个 face 不同
  cmap/UPEM）验证 `face_index` 0/1 与越界；OTF/CFF 合成夹具验证 `FontFace` 嗅探后走 CFF 后端。

#### 6.6.2 WOFF 1.0（P1）

- **容器（W3C REC 2012-12-13）**：固定块序 = 44 字节 header → `20 × numTables` 字节目录 →
  字体表 → 可选 Extended Metadata → 可选 Private Data；全 big-endian。header 字段：
  `signature('wOFF')`/`flavor`/`length`/`numTables`/`reserved(必须为 0)`/`totalSfntSize`/
  `majorVersion`/`minorVersion`/`metaOffset`/`metaLength`/`metaOrigLength`/`privOffset`/`privLength`。
  目录项（20B）：`tag`/`offset`/`compLength`/`origLength`/`origChecksum`，**按 tag 升序**；
  `compLength < origLength` 表=zlib（RFC 1950+1951）压缩，`compLength == origLength` 表=原样存储，
  `compLength > origLength` → 文件无效 `ParseError`。每表起始 4 字节对齐，末尾最多 3 个 null 字节
  padding；不允许其他多余字节或范围重叠/越界。
- **重建**：`totalSfntSize = 12 + 16 × numTables + Σ((origLength + 3) & ~3)`（必须为 4 的倍数，
  不符 → `ParseError`）；重建 sfnt 目录时重新计算 `searchRange`/`entrySelector`/`rangeShift`。
  `woff_font` 只做解包/重排（可仅建表视图而不整份重组，但不能绕过越界检查），再交给 `sfnt_reader`。
- **解压校验**：解压后字节数必须恰等于 `origLength`；zlib 头和 Adler-32 不符 → `ParseError`。
  `origChecksum` 与整体校验和在**读路径不重新验证**（与 WOFF 规范对 UA 的要求一致），留到
  `font_validate`；元数据无效（解压失败/XML 不合 schema）时**忽略该块**，不影响字体加载；
  Private Data 不透明、不解析、不影响加载。
- **自研 inflate**：`src/font/parse/zlib_inflate.{hpp,cpp}`（内部）：stored/固定/动态 Huffman、
  LZ77 窗口与距离校验、zlib 头与 Adler-32、可选 gzip 包装（服务 PCF.GZ），带**输出上限参数**
  （防解压炸弹：单表 ≤ `origLength`，总输出 ≤ 封顶预算）。
- **验收**：合成最小 WOFF（压缩/未压缩表各一）+ 合法 metadata/private 块，重建表逐字节一致；
  负例覆盖 `reserved != 0`、`totalSfntSize` 错误、tag 逆序、范围重叠/越界、多余字节、坏 Adler、
  解压长度不符、坏 metadata（应忽略而非失败）。

#### 6.6.3 WOFF2（P4 解码优先，P5 编码；W3C REC 2024-08-08）

- **容器**：48 字节头（`signature='wOF2'`/`flavor`/`length`/`numTables`/`reserved=0`/
  `totalSfntSize`/`totalCompressedSize`/版本/meta+priv 块）+ Table Directory + 可选 Collection
  Directory + 单条 **Brotli（RFC 7932）** 压缩流。目录项：`flags` 单字节（bits 0–5 = Known Table
  Tag 索引 0–62；**63 = 转义**，后跟 4 字节任意 tag；bits 6–7 = transformVersion 0–3）、
  `origLength: UIntBase128`、非 null transform 时另有 `transformLength: UIntBase128`。
  Known Table Tags 共 63 个具名 tag + 1 个转义槽；`hmtx=3`、`glyf=10`、`loca=11`。
- **transformVersion 精确规则**：`glyf`/`loca`：**0 = 变换版、3 = null transform**，二者必须
  同时变换或同时 null，且 `glyf` 变换时 `loca.transformLength` 必须为 0；`hmtx`：**0 = null、
  1 = 变换版**；其余表：**0 = null**。未知版本按规范**必须拒绝** → `ParseError`；规范合法但本层
  尚未实现的变换 → `Unsupported`（二者的区别要在诊断里说明）。
- **变换版 `glyf` 子流**（顺序固定）：header = `reserved(0)`/`optionFlags`/`numGlyphs`/
  `indexFormat` + 8 个 UInt32 尺寸字段；随后 `nContourStream` → `nPointsStream` → `flagStream` →
  `glyphStream` → `compositeStream` → `bboxBitmap` → `bboxStream` → `instructionStream` →
  可选 `overlapSimpleBitmap`（`optionFlags` bit 0 指示）。按这些流重建简单/复合字形与
  `loca`；`indexFormat=0` 时 `loca.origLength=(numGlyphs+1)×2`，否则 `×4`，逐字节自检。
- **集合**：`flavor == 'ttcf'` 时目录后紧跟 `CollectionHeader{version: UInt32, numFonts: 255UInt16}`
  与 `numFonts` 个 `CollectionFontEntry{numTables:255UInt16, flavor:UInt32, index[]:255UInt16}`；
  整个集合每种唯一表只出现一次、共享表不重复压缩，编码须保持字体顺序，解码须检查 `glyf`/`loca`
  配对正确；集合条目数/索引越界 → `ParseError`。
- **读取总流程**：解析头/目录/集合目录 → 校验字段与预算 → brotli 解压到边界预算 → 按
  transformVersion 还原表（null 直通）→ 交 `sfnt_reader`（或 `collection_font` 多 face）。
- **自研 Brotli 解码器**（`src/font/parse/brotli_decode.{hpp,cpp}` 内部，最大工程量）：位流读取、
  meta-block 头、简单/复杂 Huffman、context modeling、静态字典与 ring buffer 回溯、距离与
  变换；流式输出到预算上限即停（总量 ≤ `max(64 MiB, 16 × compressed)`，超限 `OutOfRange`）。
- **编码（P5/P6 落地）**：规范合法的 null transform（变换版不可用时回退）：`glyf`/`loca` 用 flags `0xCA`/`0xCB`
  （version 3），`hmtx` 用 `0x03`（version 0），其他已知表用 `(0<<6)|index`；自研 brotli 编码器
  （`src/font/transform/brotli_encode.*`）实现真压缩：LZ77 哈希链匹配（64 KiB 窗口、最短匹配
  4 字节、最长匹配受 64 KiB meta-block 边界约束）+ 规范 Huffman 前缀码（literal / insert&copy /
  distance 三棵树，复杂前缀码带零游程、单符号走简单前缀码），按 64 KiB meta-block 分块，
  逐块比较压缩与未压缩比特数择优（不可压缩块退回 uncompressed meta-block，保证不膨胀），
  整体再与全未压缩兜底取小；输出经外部 brotli 参考实现与自有解码器双向往返验证；
  支持独立字体与 `ttcf` 集合写出（集合要求同 tag 表内容一致可共享，异内容显式 `Unsupported`）。
  **变换版编码（2027-01-01 落地）**：`glyf`/`loca` 输出 transformVersion 0（glyf 变换流，loca
  `transformLength=0`；`loca` 紧跟在 `glyf` 之后入目录）：36 字节变换头 + 7 流（nContour /
  nPoints / flag / glyph / composite / bbox(bitmap+值) / instruction）+ 可选 overlapSimpleBitmap；
  简单字形按 §5.1 逐点三元组增量编码（1/2/3/4 字节全分支、`OVERLAP_SIMPLE` 进位图、指令长度进
  glyphStream、指令字节进 instructionStream、与点集一致的 bbox 省略由解码端重算），复合字形
  分量记录原样入 compositeStream（含 `WE_HAVE_INSTRUCTIONS` 分量指令长度入 glyphStream）、强制显式
  bbox；结构不可无损编码（坏 loca/坏字形头/非法点数/坐标超出可编码范围）时整份回退 null
  transform（version 3），不产出半成品坏表。编码产物由 `tools/verify_woff2_encode_parity.py`
  （fontTools 独立解压 + 目录/语义比对）与自有解码器双轨对拍。
- **验收**：用程序合成"null transform + 手写合法 brotli 流"夹具（含一个 `ttcf` 集合夹具）测主链；
  外部真实样本只做可选集成测试（不提交大二进制）。负例覆盖坏 prefix code、ring-buffer 越界、
  超长 UIntBase128、**未知 transformVersion**、集合索引错配、`glyf`/`loca` 变换状态不一致、
  `loca.transformLength != 0`、表缺失。

#### 6.6.4 CFF / CFF2：Type 2 CharString、CID-keyed（P1–P2）

- **表布局**：CFF 表 = 头 + Name INDEX + Top DICT INDEX + String INDEX + Global Subr INDEX +
  Private DICT/Local Subrs + CharStrings INDEX + charset/Encoding；CID 字体额外有 `ROS` 运算符、
  `FDArray`/`FDSelect`。**所有 INDEX 的 offSize、count、偏移单调性都要查**；DICT 操作数/运算符
  不匹配、`charstring` 越界 → `ParseError`。
- **解释器与产出**：`cff_font` 在 `src/font/parse/charstring_vm.hpp`（内部）实现 Type2 算术与
  控制流：`rmoveto/hmoveto/rlineto/hlineto/rrcurveto/hhcurveto/vvcurveto`、flex 族、
  `endchar`（含旧 `seac` 组合字形）、子程序调用（bias 计算）、操作数栈上限与**调用深度上限**。
  `hintmask/cntrmask` 与 stem 提示**只按操作数消耗字节、不执行**；`defaultWidthX/nominalWidthX`
  求步进宽并映射到 UPEM 度量。局部 subr 递归过深 → `OutOfRange`。
- **CID**：`FDSelect` 选 FDArray 的 Private DICT（不同 Subrs/宽度）；charset 格式 0/1/2 全支持；
  `seac` 与复合字形一样做闭包展开，带访问集合防环。
- **CFF2**：CFF2 表无 Name/charset/Encoding（用标准字符串），带 `FDSelect`、`VarStore`
  与 `blend` 运算符；配合 §6.6.5 的 `fvar` 坐标做插值。CFF2 字形先按归一化坐标解析再展平，
  同一实例 identity 隔离缓存。
- **输出**：三次贝塞尔按共享光栅器的误差阈值细分 → 复用 `GlyphOutline`/`TtfGlyph`；
  无 `glyf` 不再 `Unsupported`。**验收**：合成 CFF（非 CID）单字形、CID FDSelect、CFF2 blend
  夹具各一；与同形的 TTF 合成字体对照 `advance_units` 与轮廓外接框。

#### 6.6.5 可变字体：fvar / gvar / HVAR / avar（P2）

- **fvar**：读轴记录（`tag`/`minValue`/`defaultValue`/`maxValue`/`flags`）与命名实例；
  `LoadOptions.variations` 按键（轴 tag）给值，缺省取 default，越界值**钳制**到轴范围。
  字体单位归一化：`coord = (value - default) / (value < default ? default - min : max - default)`，
  钳到 `[-1, 1]`。
- **avar**：分段线性修正归一化坐标（端点 0→0、1→1）；修正后钳制，防除零与非法段表。
- **gvar**：共享元组（start/peak/end）+ 每字形 glyphVariationData（tupleIndex、pointNumbers、
  packed deltas）→ 按元组 scalar（三点插值）累加到 glyf 点集；中间区域与 IUP（未列点由相邻
  受控点插值）必须实现，否则变体外形会碎。phantom point 参与可支撑度量变化。
- **HVAR**：ItemVariationStore（outer/inner delta set）给出 `advanceWidth` 增量，叠加 hmtx；
  VVAR/MVAR 不在用户要求清单，本期**明确不纳入**（留扩展口，不假装支持）。
- **实例语义**：变换在**字体单位空间**完成，再按统一缩放出像素；静态字体路径零开销。
  不同坐标实例的 `identity()` 不同（§6.5.3），`FontSet::fingerprint()` 自然隔离缓存；默认实例
  （全 0 坐标）与静态字体输出一致。
- **验收**：合成两轴 fvar+avar+gvar+HVAR 字体：在 default/min/max/中间实例上断言字形点集与
  `advance_units` 的期望值，验证坐标钳制、IUP 与缓存隔离。

#### 6.6.6 彩色字形：COLR / CPAL、SVG、sbix、CBDT / CBLC、EBDT / EBLC（P3）

- **COLR v0 + CPAL**：`CPAL` 读调色板（`numPaletteEntries`/`numPalettes`/`colorRecordIndices`/
  BGRA 颜色记录 + alpha）；`COLR` v0 的 baseGlyph → 图层列表（glyph + paletteIndex）按序
  `blit_over` 合成；paletteIndex `0xFFFF` 约定保留，按规范处理。颜色来源纯表数据，无外部依赖。
- **COLR v1**：Paint 表全族——PaintColrLayers、PaintGlyph、PaintColrGlyph、PaintSolid、
  PaintLinearGradient、PaintRadialGradient、PaintSweepGradient、PaintTransform（及其
  translate/scale/scale-around-center/scale-uniform/rotate/skew 变体）、PaintComposite，
  以及 VarColorList/ColorStop；按图层树深度优先合成，渐变三角形/圆心/色标按规范换算；
  **图层递归深度与节点数封顶**、环检测，超限报 `OutOfRange`。规范合法但本层未实现的 Paint
  类型 → `Unsupported`，不静默画空白。
- **SVG 表**：按规范布局解析（10 字节头 `version`/`offsetToSVGDocIndex`/`reserved`，文档索引 +
  12 字节区间记录 `startGlyphID`/`endGlyphID`/`svgDocOffset`/`svgDocLength`；区间升序不重叠、
  reserved 必须为 0、越界报 `ParseError`）；文档字节为明文 XML 或 gzip 压缩（`1F 8B` 魔数，
  `gzip_inflate` 解压，上限 64 MiB）；按 `id="glyph<gid>"` 选中字形元素（无该 ID 时兼容整份文档）。
  在 `color_font` 内自持 **最小 SVG 子集**（`<path>` 的 M/L/C/Q/Z、`<rect>`/`<circle>`/`<ellipse>`、
  fill/stroke、viewBox、简单 transform）；无脚本/CSS/外链。L06 不能 include L16 `backend/vector/svg`
  （反向层号）——**禁止反向依赖**；超出子集返回 `Unsupported`（列在 §6.11 非目标）。
  `subset` 对 SVG 表做子集化：解压文档、按旧→新字形号重命名 `glyph<id>`、保留被引用的非字形 ID
  闭包（`url(#id)`/`href="#id"`）、移除指向被裁字形的引用、丢弃 `<script>`/`<foreignObject>`，并
  重建规范未压缩 SVG 表。
- **sbix**：strike（ppem/ppi）→ glyph 记录（graphicType、offset/length、originOffset）；
  PNG 载荷复用 `media/image/png`，`dupe` 类型复用同 strike 前一字形的位图；JPEG 载荷在可选
  stb 缺失时、TIFF 载荷一律返回 `Unsupported`（不引入默认第三方解码器）。按请求字号选最近 strike。
- **CBDT / CBLC、EBDT / EBLC**：位图尺寸表 + indexSubTable（格式 1/2/3/4/5）→ 位图数据；
  CBDT 的 PNG 载荷复用 `media/image/png`，EBDT 的 1/2/4/8bpp 掩码按覆盖位图解释；
  度量来自 `EBLC`/`CBLC` 的 small glyph metrics + `horiMetrics`；对齐与偏移全部校验。
- **输出**：彩色字形输出直通 RGBA（§6.5.4）；非彩色字体与现有灰度语义完全一致。
  **验收**：合成 CPAL 调色板 + 两层 COLR 叠加，断言焦点像素 RGBA；各位图/彩色表给一条
  越界负例；SVG 子集给一条 `<path>` 合成夹具。

#### 6.6.7 BDF（P3）

- **格式**：纯文本 `STARTFONT`/`FONT`/`SIZE`/`FONTBOUNDINGBOX`/`STARTPROPERTIES`…/`CHARS`/
  `STARTCHAR`/`ENCODING`/`SWIDTH`/`DWIDTH`/`BBX`/`BITMAP`/`ENDFONT`；十六进制行按 MSB 优先
  展开为位图（行宽按 4 bit 对齐，多余位忽略）。
- **读取**：`bdf_font` 逐行解析（行长封顶，防超大行 OOM），`ENCODING` 建 codepoint → 字形表，
  `-1` 的非 Unicode 字形不进 cmap；`FONT_ASCENT`/`FONT_DESCENT`/`PIXEL_SIZE` 建度量；
  `DWIDTH` 给像素步进；`units_per_em = PIXEL_SIZE`（位图字体无真实 UPEM）。
- **边界与验收**：截断 BITMAP、非法 hex、负宽高、属性行过长均 → `ParseError`；
  合成 5×7 点阵夹具断言 'A' 与空格的点阵/步进；可选真 BDF 样本不换行打印做人工对照。

#### 6.6.8 PCF（P3）

- **格式**：二进制头（魔数 `01 66 63 70` 及变体）+ table of contents（type/format/size/offset）；
  必需表：metrics、bitmaps、encodings；可选：scalable widths、BDF properties、accelerators。
  表体可为 PCF 自有压缩（字节/位平面等编码）；外部 gzip（`1f 8b`）包装由 §6.6.2 的 inflate 先解包。
- **读取**：`pcf_font` 按 TOC 取表、校验偏移/长度（含 32-bit 溢出）、解压缩到有界缓冲；
  bitmap 表按行字节对齐（MSB 优先）展开；encoding 索引 → 字形；metrics 给 left/top/advance。
  加速表不参与文本语义（可跳过）。
- **边界与验收**：坏 TOC、未知压缩格式、位图行越界均为 `ParseError`；
  合成单字形 PCF 夹具（字面上写 TOC 与未压缩表）断言点阵与步进；可选 gzip 包装测试。

#### 6.6.9 Windows FNT / FON（NE 容器）（P3）

- **FNT**：头（`dfVersion` 2/3、`dfType`、`dfPoints`、`dfPixHeight`、`dfAscent`、
  `dfFirstChar`/`dfLastChar`、`dfWidthBytes`、`dfCharTable` 等）→ 字符表（v2 偏移表 / v3 结构）
  → 位图数组（每行 `dfWidthBytes` 字节，MSB 优先）；`units_per_em = dfPixHeight`，
  `advance_units = 字符宽度`（像素）；矢量 FNT（`dfType` 非位图）→ `Unsupported`。
- **FON**：本质是 NE 可执行容器（`MZ` + `NE` 资源表），资源目录含 RT_FONT 类型，解出其中的
  FNT 资源（可能多 face）；`fnt_font` 先剥壳再按 FNT 解析；损坏资源表 → `ParseError`。
- **验收**：合成最小 FNT + FON（MZ/NE 壳内嵌该 FNT）夹具各一，断言同一字形点阵一致。

#### 6.6.10 Type 1 / CID / Type 42 / PFR / Mac dfont / UFO；METAFONT（P4）

- **Type1（PFA/PFB）**：PFA 为 ASCII 段，PFB 为 `0x80 0x01/02/03` + 4 字节小端长度的
  ASCII/二进制/终止段；拼成 PostScript 源，解析 `/FontMatrix`/`/FontBBox`/`/Encoding`/
  `/Private`/`/Subrs`/`/CharStrings`，`eexec` 段用自研解密（seed 55665、跳过 4 字节、
  lenIV 去掉 charstring 前 4 字节），再走与 Type2 **分离**的 Type1 CharString 解释器
  （同一 `charstring_vm.hpp` 内部，共享栈/深度防护、不共享字符集）；hint/stem 只消耗不执行。
- **CID-keyed Type 1**：按 `CIDFontInfo`/FDArray /FDSelect 选 Private/Subrs，CID→字形映射按
  CMap 表或内建序；`seac` 闭包展开同 CFF。
- **Type 42**：sfnt 内嵌 `'typ1'` 表（PostScript 字体程序）。开工前按规范核对轮廓真源：
  有可用 `glyf`/`CFF` 轮廓则走对应后端，否则解 `typ1` 走 `type1_font`；无法判定即返回
  `Unsupported`，**不做猜测性解析**。
- **PFR**（2026-12-30 已落地）：Bitstream PFR0 头/逻辑字体/物理字体/aux 名称与度量/
  字符表/蓝区、simple（xorus 相对坐标、直线、三次曲线、extra items）与 compound
  （2×2 变换、缩放 short/4096、平移）GPS、Y 轴翻转后走统一栅格化；版本高于 4 返回
  `Unsupported`，缺文档的特征直接 `Unsupported`。
- **Mac dfont**：资源叉容器——16 字节头（数据/映射区偏移与长度）+ 资源映射（type list、
  reference list、name list）；从 `'sfnt'`/`'CFF '` 资源中取出字体字节流，委托 `sfnt_reader`/
  `cff_font` 得到多 face；坏偏移/循环引用 → `ParseError`。
- **UFO v1/v2/v3**：目录形态——`metainfo.plist`（formatVersion）、`fontinfo.plist`
  （unitsPerEm/ascender/descender）、`glyphs/contents.plist`（glyph 名 → 文件）、
  `glyphs/*.glif`（`<outline>/<contour>/<point type>`、`<component base x-scale…>`、
  `<advance width>`、`<unicode hex>`）；复用 L2 公共 XML 解析器（`termchart/io/xml.hpp`，不引第三方），
  由 unicode 建 cmap、component 建闭包；只做只读解析，写侧归 §6.7。
- **METAFONT**：**不是二进制字体格式**（宏语言源文件，需先编译为 GF/PK 点阵），
  FontTools 与 FreeType 都不直接支持；本层**不落解析器**，明确 `Unsupported`，不生成伪支持。
- **验收**：PFA/PFB 内容等价（拼源后字节一致）、CID FDSelect 选择、dfont 资源提取、
  UFO 三版本各一条合成目录夹具（fixture 以文本形式入库）；不提交私有字体二进制。

### 6.7 写入侧（FontTools 对照）：`font/transform/`（新子目录）

FontTools 的另一半能力不是出像素，而是**读写/转格式/子集/校验**；落在同层 `font/transform/`
（不得反向依赖更高层，纯字节进纯字节出）：

| 能力 | 落点（`font/transform/`） | 范围 |
| --- | --- | --- |
| 容器写：TTF/OTF/TTC/OTC | `sfnt_writer` | 目录重建、表对齐/校验和、复用 `parse` 读入 |
| 容器写：WOFF / WOFF2 | `woff_writer` | WOFF zlib 压缩；WOFF2 需**自研 brotli 压缩**（解码优先） |
| 格式转换 | `font_convert` | TTF↔OTF（二次↔三次曲线互转）、WOFF/2 解包回 sfnt、UFO→sfnt、sfnt/TTC/WOFF/WOFF2→UFO |
| 子集化 | `subset` | 按码点/字形集合裁剪 + 复合/闭包（cmap/loca/glyf/hmtx 同步；SVG 表重映射与引用闭包；GSUB 不在本层） |
| 校验 | `font_validate` | 结构级校验（目录/表长度/越界/必需表/校验和）返回诊断清单，不修文件 |
| 写回 UFO | `font_convert` + `transform/ufo_writer` | UFO v3 目录写出（metainfo/fontinfo/glyphs + glif），保留二次/三次曲线 |
| TTX 式 XML 往返（P6） | `ttx` | dump（sfnt/TTC face → XML 文本）与 compile（XML → 独立 sfnt）；结构化 head/hhea/maxp/hmtx/cmap/name/post/loca/glyf，其余表 raw hex 原样往返 |
| 可变字体静态实例（P6） | `instance` | 在钉住坐标处固化：glyf 走保留曲线通道重建 glyf/loca/hmtx，CFF2 blend 后重建 CFF1；丢弃全部可变表 |
| 字体合并（P6） | `font_merge` | ≥2 个 glyf TrueType 合一：字形拼接 + 复合分量重定基 + cmap 碰撞策略 + 度量表重建 |
| 表级编辑（P6） | `table_edit` | load_face / save_face / replace_table / remove_table / rename_family（name 表改写） |

落地状态（2026-12-31）：`sfnt_writer`、`woff_writer`（含 WOFF2 编码）、`subset`（含 SVG 表子集化）、
`font_validate`、`font_convert`（含 `convert_font_to_ufo` 写回 UFO）已落地并各有
`test_<name>_transform.cpp`（`font_convert` 为 `test_font_convert.cpp`）；仅剩 METAFONT 宏语言未做。
P6（2027-01-01）：`ttx`、`instance`、`font_merge`、`table_edit` 已落地并各有
`test_<name>_transform.cpp`；glyf/CFF/伴生表重建构件抽到内部私有头
`src/font/transform/sfnt_builders.*`，`font_convert` 与 P6 各模块共用同一份表编码，不产生第二套实现。

- **`sfnt_writer`**：输入表集合（tag → 字节），按 tag 升序写目录；表体 4 字节对齐补零，
  重算 `searchRange`/`entrySelector`/`rangeShift`。校验和按 sfnt 规则：每表 `checkSum` =
  按 4 字节补零后的大端 UInt32 累加；`head.checkSumAdjustment` = `0xB1B0AFBA −` 全字体累加
  （先把该字段置 0 算和再回填）。**DSIG 表在表集合变化后失效**：默认丢弃，若需保留必须由调用方
  重新签名（不在本层做签名）。支持打包 TTC/OTC（共享表体去重可选）。
  **只消费 `parse` 读出的表集合或调用方提供的表集合**，不内置解析逻辑。
- **`woff_writer`**：WOFF 每表做 zlib 压缩（压缩不优则按规范存原文）；WOFF2 见 §6.6.3（先 null
  transform）。
- **`subset`**：输入码点集合/字形集合 → 计算闭包（复合字形分量、`seac`/CFF 子字形、
  `COLR` 引用、变体依赖表不裁剪或整体保留）→ 重建 `cmap`/`loca`/`glyf`/`hmtx`/`maxp`/`head`；
  CFF 子集先做"字形号重映射 + CharStrings INDEX 过滤 + charset 重建"，CID 保留 FDSelect 映射。
  GSUB/GPOS 不在本层（L08 整形层不参与文件操作），子集后不做字形整形等价保证。
- **`font_convert`**：入口 `convert_font(data, size, request, report)` 与 `convert_ufo_to_sfnt(dir, request, report)`。
  输入统一经 `SfntReader` + `detail::unwoff/unwoff2` 解包（TTF/OTF/TTC/WOFF/WOFF2），按目标
  `OutlineFormat{Auto,TrueType,Cff}` 分派：TTF↔OTF 走**保留曲线通道**（`glyph_curve.hpp`：
  `Move/Line/Quadratic/Cubic/Close`，由 `TtfFont::glyph_curve_by_id`、`CffBackend::outline_curve`、
  `UfoBackend::outline_curve` 提供），二次→三次精确提升（一个二次段 = 两个三次段同值），三次→二次
  按 `cubic_tolerance`（默认 0.5）自适应细分并在 `ConvertReport::approximated_glyphs` 计数；输出重建
  `CFF `/`glyf`+`loca`/`head`/`hhea`/`hmtx`/`maxp`/`cmap`(4/12)/`name`/`OS/2`/`post`；hinting/变体辅助表与
    `dropped_tables`，不做无损承诺；`CFF2` 源在 `Auto` 下透传、`target=Cff`
  时按默认实例重建 CFF1；`Auto` 对 WOFF/2/TTC 仅做无损解包直通；UFO 源经 `UfoBackend` 取曲线与度量，
  `target=Auto` 默认 TrueType。另提供 `convert_font_to_ufo(data, size, directory, request, report)`：
  输入 TTF/OTF/TTC/WOFF/WOFF2（经 `unwoff`/`unwoff2` 解包）→ UFO v3 目录
  （`metainfo.plist`/`fontinfo.plist`/`glyphs/contents.plist` 与各 `.glif`），保留二次/三次曲线，
  字形名优先 post v2 名称，其次 `uniXXXX`/`uXXXXX`，再次 `glyphNNNNN`；最多支持 65536 字形；
  错误语义为 `Unsupported`/`ParseError`/`IoError`。
- **`font_validate`**：只报告不改写；检查目录/表长度/越界/必需表/校验和/偏移单调/TTC face 边界，
  输出 `std::vector<FontIssue>{severity, table_tag, message}`；与 `parse` 共享表定义，**不得**
  另写第二套解析逻辑（只读目录与头字段时可独立做严格检查）。
- **写回 UFO**：`convert_font_to_ufo` 与 `font/transform/ufo_writer` 实现，写出复用 `parse/ufo_font`
  的目录/XML 模型约定（v3）；`test_font_convert.cpp` 覆盖 TTF/CFF→UFO 往返与曲线保留。

> 说明：写入侧不在渲染主链路上；`font/transform` 与 `font/parse` 共享表结构定义，
> 但**写**不要求先接 GUI 或后端。`font_convert` 与 `subset` 必须走同一份 `parse` 真源，禁止第二套解析。

### 6.8 实施分期与依赖图

```
P0 底座（sfnt_reader / FontBackend / 嗅探 / TTC 多 face）
  ├─→ P1 现代主格式（CFF/CID、WOFF+zlib）
  ├─→ P2 可变（fvar/avar/gvar/HVAR、CFF2 blend）      ← P1
  ├─→ P3 彩色与位图（COLR/CPAL、SVG 子集、sbix、CBDT/CBLC、EBDT/EBLC、BDF、PCF、FNT/FON）
  └─→ P4 历史长尾（Type1/PFA/PFB、CID-keyed、Type42、dfont、UFO、WOFF2+brotli）
                    ↓（P0 的 sfnt 底座 + 各期产出表模型）
              P5 写侧与边角（sfnt_writer / WOFF 写 / subset 含 SVG 表 / validate / convert 含 UFO 写回）
```

WOFF2 的 brotli 解码器只依赖 P0 的 sfnt 底座与 §6.6.3 的目录模型，可与 P1–P3 并行开工；
写侧（P5）必须在读侧有稳定表模型后开工，避免两套解析。**每期退出条件 = 该期全部格式
"正向用例 + 负例 + I/O 回归"全绿，且与上一期产出无回归**（`ctest` 全量重跑）。

- **P0（底座，先行）**：`sfnt_reader` / `FontBackend` / `glyph_rasterizer` 抽离 / 格式嗅探 /
  `LoadOptions` / identity 语义 / `collection_font` TTC 多 face。
  **退出**：既有 `test_ttf_font*` 位图逐字节不变；合成 TTC 两 face 断言 `face_index`。
- **P1（现代主格式）**：`cff_font`（CFF/Type2，CID-keyed）、立方贝塞尔共享光栅器、
  `font_convert` 前置的 CFF 表模型、`woff_font` + 自研 inflate。
  **退出**：OTF/CID/WOFF 合成夹具全绿；`FontFace::ttf()` 旧旁路无回归。
- **P2（变体）**：`variation_font`（fvar/avar/gvar/HVAR）、`cff_font` 接 CFF2 blend、
  坐标实例 identity 隔离。
  **退出**：default/min/max/中间实例点集与 `advance_units` 断言通过。
- **P3（彩色与位图）**：`color_font`（COLR v0/v1+CPAL、SVG 子集、sbix、CBDT/CBLC、
  EBDT/EBLC，PNG 载荷复用 `media/image/png`）、`bdf_font`、`pcf_font`、`fnt_font`（FNT/FON）。
  **退出**：彩色像素断言 + 位图点阵断言 + 越界负例全绿。
- **P4（历史与长尾，2026-12-30 完成）**：`type1_font`（PFA/PFB + CID-keyed + Type 42）、
  `dfont_font`、`ufo_font`、`woff2_font`（自研 brotli 解码 + glyf/loca/hmtx 变换还原）、
  `pfr_font`（Bitstream PFR0，原列于 P5，随本期补齐）。
  **退出**：各格式合成夹具、WOFF2 负例、UFO 三版本夹具全绿。
- **P5（写侧与边角，2026-12-31 完成）**：`sfnt_writer`、`woff_writer`（含 WOFF2 编码写）、
  `subset`（含 SVG 表子集化）、`font_validate`、`font_convert`（含 `convert_font_to_ufo` UFO 写回）已落地；
  仅 METAFONT 宏语言源码留待后续。
  **退出**：round-trip（读→写→读）与校验和断言通过；未知结构不静默修复。
- **P6（文件操作收口，2027-01-01 完成）**：`ttx`（TTX 式 XML dump/compile 往返）、
  `instance`（可变字体静态实例固化，glyf + CFF2）、`font_merge`（glyf 字体合并）、
  `table_edit`（表集合读写与 name 表改名）已落地，完整规格与验收见 §6.13。
  **退出**：dump→compile 往返逐表等价且 dump 幂等、实例化点集/advance 断言、合并重定基
  与 cmap 重映射断言、表编辑往返经 `font_validate` 通过；负例与 §6.9 错误映射一致。
- **收尾**：把 §2 的"结构点→真实文件"、§4 测试落点、`docs/reference/capability_matrix.md`
  的 `font` 行与 `ROADMAP.md` 同步更新为已落地口径（进度唯一口径仍是 `ROADMAP.md`）。

### 6.9 安全、健壮性与错误语义

- **输入预算**：单文件 ≤ 256 MiB、表数 ≤ 4096、`cmap` 子表 ≤ 256、`numGlyphs` 与 `loca` 项一致、
  单次解压输出 ≤ `max(64 MiB, 16 × compressed)`、COLR v1 节点数/递归深度封顶、复合字形
  深度沿用 8、CharString 子程序深度 ≤ 10、组件闭包 ≤ 32、每实例 glyph cache 上限 4096 项
  （满则整体清空重建，保持确定性）；超限一律 `OutOfRange`，不分配超大内存。
- **P6 增补预算**：`ttx` compile 的 XML 嵌套深度 ≤ 64、`<ttFont>` 子元素（表）≤ 4096、
  raw hex 载荷长度与声明表长一致；`instance` 钉住轴必须与 fvar 轴一一对应（缺轴/多轴
  `InvalidArgument`）；`font_merge` 输入 face 数 ≤ 64、合并后 numGlyphs ≤ 65535、单输入
  沿用单文件预算；`table_edit` 表集合沿用单文件预算。超限映射见 §6.13 各小节。
- **整数与指针**：所有偏移/长度用 `std::uint64_t` 做 checked-add/checked-mul 后再与缓冲长度比较；
  先验证越界再做指针加法；32-bit 表长与 `size_t` 转换检查；位图宽高乘法验证后再分配。
- **解压炸弹**：inflate/brotli 都带"输出上限 + 已输出字节计数"参数；循环检测（ring buffer
  距离、huffman 码长、重复块）在解码器内部限长，拒绝超长 varint 与非法 block 头。
- **资源生命周期**：`FontFace` 自持字节缓冲，span 不跨对象；`GlyphBitmap`/`GlyphOutline`
  按值返回；缓存无锁但"同一实例不并发写"（§6.5.3），不确定性资源用 RAII 释放。
- **错误映射**（全库 `core/error.hpp`，不新增错误码）：

  | 场景 | `ErrorCode` |
  | --- | --- |
  | 表缺失、表体越界、INDEX/DICT 非法、坏 Huffman/Adler、BDF 语法错、**规范定义的未知 transformVersion/WOFF 保留字段非法** | `ParseError` |
  | 未知 sfnt flavor、规范合法但本层未实现的 Paint/载荷/GF-PK（SVG 超子集、JPEG/TIFF 载荷、位图字体请求 `outline`） | `Unsupported` |
  | `face_index` 越界、字形下标越界、递归/节点/解压超限、位图尺寸非法 | `OutOfRange` |
  | `pixel_size <= 0`、空指针 + 非零长度、非法 `LoadOptions` | `InvalidArgument` |
  | 文件打不开/读失败/目录不存在 | `IoError` |

- **确定性**：表按 tag 排序、遍历顺序与容器顺序一致；不使用地址/时间作为输出；光栅化误差
  阈值固定；`identity()` 虽是进程内递增值，但只用于缓存键，不写进导出文件。写侧产物在
  相同输入与选项下逐字节相同（SHA256 可复现）。
- **Fuzz（2027-01-01 落地）**：`tests/fuzz/` 四个字体目标 + 共享种子 `font_fuzz_seeds.hpp`
  （合法 TTF/可变/复合/点匹配 + WOFF/WOFF2(变换版)/OTF-CFF 现场写出 + BDF/PCF/Type1 最小夹具，
  再派生截断/位翻转/尾部追加等结构感知变异）：`fuzz_font_parse`（嗅探全格式装载、`TtfFont`
  轮廓与 `validate_font`、WOFF2 解包）、`fuzz_font_write`（`read_tables`/`write_woff`/`write_woff2`/
  `table_edit`/`subset_font`/`convert_font`/`dump_ttx`→`compile_ttx`）、`fuzz_font_ttx`
  （`compile_ttx` XML 编译 + dump→compile 幂等路径）、`fuzz_font_ufo`（临时目录四条目
  metainfo/fontinfo/contents/glif 选择式替换后 `FontFace::load_file`）。三档运行：`--self-test`
  （确定性语料进 ctest，`TERMCHART_ENABLE_FUZZING=ON` 时）、`--iterations N`（确定性 PRNG）、
  `<file>...` 复现；要求无崩溃/OOM/超时，`Unsupported`/`ParseError` 是合法终止。ASan/UBSan 经
  `cmake/Sanitizers.cmake` 开关提供（CI 用 clang/gcc；本机 MinGW 无 ASan 运行时）。
  **CI/nightly 落地**：`.github/workflows/ci.yml` 的 `font` job 编 4 个目标并跑
  `--self-test` + 各 200 组随机迭代 + WOFF2 双向对拍；`.github/workflows/nightly.yml`
  开启 `TERMCHART_ENABLE_FUZZING=ON`，`tools/nightly_quality.py` 增「字体系统语料压测」
  项，由 `tools/fuzz_system_fonts.py` 把 Linux 系统字体目录（`/usr/share/fonts` 等，
  Ubuntu runner 3000+ 真实文件）**全部**分批喂给 4 个目标，**0B 空文件同样计入**
  并单独计数（4 目标已实证 0B 输入安全退出），断链/不可读文件跳过。**对拍**：
  WOFF2 解码方向 `tools/verify_woff2_parity.py`（fontTools 夹具→本库 `unwoff2`），编码方向
  `tools/verify_woff2_encode_parity.py` + `tools/woff2_encode_probe.cpp`（本库 `to_woff2`→fontTools
  解压→目录/语义比对），夹具由 `tools/gen_woff2_fixtures.py` 生成到 build 目录（不提交二进制）。

### 6.10 测试、门禁与验收（每期签收条件）

- **命名**：每解析器新增 `tests/unit/font/test_<format>_font.cpp`；写侧新增
  `tests/unit/font/test_<name>_transform.cpp`；夹具复用 `synthetic_font.hpp` 的"程序合成、
  字节确定、零外部依赖"思路（文本/目录格式夹具也以字符串或内存目录形式入库）。
- **正向**：每格式至少 1 个最小合法夹具：TTF（已有）、TTC 双 face、OTF-CFF、CID-CFF、
  WOFF、WOFF2（null transform）、CFF2 + 变体、COLR/CPAL、COLR v1、sbix、CBDT/CBLC、
  BDF、PCF、FNT、FON、PFA、PFB、CID-Type1、Type42、dfont、UFO v1/2/3、PFR。
  断言 `FontFace` 嗅探正确、`advance_units`/`glyph_index`/点集/像素值符合夹具期望。
- **P6 正向**：TTX 往返（合成字体 dump→compile 表等价 + dump 幂等）、实例化（两轴 VF 的
  default/min/max/中间钉住 + 复合字形 VF + CFF2 VF）、合并（双字体拼接 + 碰撞两策略）、
  表编辑（rename_family/replace/remove + save→validate 往返）；负例：坏 XML、缺轴/多轴、
  非可变输入、UPEM 不一致、CFF 合并输入、坏 name 表、未知 root/sfntVersion。
- **负例**：每格式至少 1 条截断、1 条偏移越界、1 条字段非法；不支持格式必须返回
  `Unsupported`，不得返回空位图"假装成功"；错误码与 §6.9 映射一致。
- **回归**：既有 `test_ttf_font*` 输出位图逐字节锁定；`ttf()` 旁路、`FontSet::resolve()`/
  `fingerprint()` 行为不变；新增格式不得让旧字体变慢（UPEM 度量与进度路径保持 O(1)/O(log n)）。
- **写侧 round-trip**：`sfnt_writer` / `woff_writer` / `subset` / `font_convert` / `font_validate`
  必须"读→写→读"后关键表等价、校验和自检通过；转换的有损项写进诊断清单，不做无损承诺。
- **字体对拍**：WOFF2 编/解码双向对拍用 fontTools 作为独立基准——`tools/verify_woff2_parity.py`
  （解码：fontTools 生成夹具 → 本库 `unwoff2` → 目录/语义比对）与
  `tools/verify_woff2_encode_parity.py`（编码：本库 `to_woff2` → fontTools 解压 → 比对；
  断言 glyf/loca transformVersion 0、loca transformLength 0、语义逐表逐字形一致）；
  夹具由 `tools/gen_woff2_fixtures.py` 生成（`WOFF2_FIXTURE_OUT` 放 build 目录，不入库）。
- **工程门禁**：`tools/check_layers.py`（层号/禁止边不变，font 仍 L06）、
  `tools/check_doc_coverage.py`（新增公开头 Doxygen 棘轮）、
  `cmake` 全量构建 + `ctest` 全绿；若新增公开头则同步重生成 `single_include`。
  不引入新的一级模块、不修改 `cmake/TermchartModules.cmake` 的层号表。
- **真字体**：按"合成夹具保正确性、真字体保不回归"的分工，大二进制字体不入库；
  只做本地/可选集成测试（跨机器差异由字形/像素快照容差处理）。

### 6.11 非目标、风险与文档维护

- **非目标**：METAFONT 源语言；hinting 执行；GSUB/GPOS/kerning 等整形语义（L08 `text_shaping`
  负责）；第三方引擎本体 vendoring；浏览器级完整 SVG/CSS；默认 JPEG 解码（可选 stb 缺失即
  `Unsupported`）；CFF/Type1 的 hint 算子执行；VVAR/MVAR（不在用户要求清单，留扩展口）。
- **P6 非目标**：与 fontTools TTX 输出的字节级兼容（只保证本层 dump/compile 自洽往返，
  XML 结构对标 TTX 但属性命名/顺序不必一致）；CFF/CFF2 字体的合并（仅 glyf TrueType 可合并）；
  可变字体部分轴钉住（保留剩余轴 gvar 的"局部实例化"——要求全轴钉住，逐轴拒绝并报告缺轴）；
  合并时重缩放 UPEM 不一致的输入（直接 `InvalidArgument`）；GSUB/GPOS/kern 等字形号引用表
  的合并重建（合并产物丢弃并逐表报告）；实例化/合并产物中的 hinting（fpgm/prep/cvt 与
  glyph 指令随重建丢弃）。
- **风险与缓解**：brotli 解码器工程量最大 → P4 独立排期、先 null transform 跑通主链；
  CID-keyed CFF/Type1 差异多 → 先非 CID 再 CID；COLR v1 Paint 图复杂 → 深度/节点封顶并逐类型
  `Unsupported`；PFR/dfont 资料散乱 → 开工前核对公开规范，宁可 `Unsupported` 不猜测。
- **文档维护**：实现进度写 `ROADMAP.md`（唯一口径）；每落地一期，把 §2/§4 与
  `docs/reference/capability_matrix.md` 的 `font` 行更新成"已落地/待加"的新事实；
  本节的 P0–P5 清单不因实现完成而删除（保留规划轨迹），在条目上标注完成日期即可。

### 6.12 UFO 写回、SVG 表子集化与 P6 预留

- **UFO 写回（`font/transform/ufo_writer.*`，2026-12-31 落地）**：`write_ufo` 写合法 UFO 目录：
  `metainfo.plist`（creator + formatVersion 1/2/3）、`fontinfo.plist`
  （familyName / unitsPerEm / ascender / descender）、`glyphs/contents.plist`
  （字形名 → `.glif` 文件名）、`glyphs/*.glif`（UFO 1 用 GLIF format 1，UFO 2/3 用 format 2）。
  轮廓曲线原样保留：二次曲线写 offcurve + qcurve 点，三次曲线写两个 offcurve + curve 点，
  不展平、不近似；component 在写回时展开为轮廓。文件名由字形名安全化并保证唯一，XML 文本与
  属性一律转义；目录不存在时递归创建，已存在时覆盖同名文件。错误语义：目录不可创建或写入失败
  `IoError`；元数据非法（format_version 不在 1..3、units_per_em 非正、asc/desc 非有限、步进为负、
  坐标非有限、码点越界或落在代理区）或显式字形名重复 `InvalidArgument`；字形数超过 65535
  `OutOfRange`。`convert_font_to_ufo`（`font_convert`）支持 sfnt/TTF/OTF/TTC/WOFF/WOFF2 输入，
  按 TrueType/CFF1/CFF2 提取保留曲线、advance 与 cmap 反查码点，字形名优先 post v2，其次
  `uniXXXX`/`uXXXXX`，再次 `glyphNNNNN`；乱码或空输入返回 `Unsupported` 且不写目录。
- **SVG 表子集化（2026-12-31 落地）**：`subset` 经 `src/font/transform/svg_subset.*` 实现
  旧→新字形 ID 重命名、`url(#id)`/`href="#id"` 非字形引用闭包、被裁字形引用移除、
  `<script>`/`<foreignObject>` 丢弃、规范未压缩 SVG 表重建；无保留字形时返回空表。gzip 文档
  按 RFC 1952 小端 CRC32/ISIZE 校验，解压上限 64 MiB。
- **P6（2027-01-01 落地）**：TTX/XML 往返、可变字体静态实例固化、字体合并与表级编辑
  已全部落地。模块落点 `font/transform/{ttx,instance,font_merge,table_edit}`，测试
  `tests/unit/font/test_{ttx,instance,font_merge,table_edit}_transform.cpp`；完整规格、
  边界与验收见 §6.13。

### 6.13 P6 规格：TTX/XML 往返、可变字体静态实例、字体合并与表级编辑

> 状态（2027-01-01）：四个能力全部落地，落点 `font/transform/`（`ttx` / `instance` /
> `font_merge` / `table_edit`），测试 `tests/unit/font/test_{ttx,instance,font_merge,
> table_edit}_transform.cpp`。定位对标 FontTools 的 ttx / varLib.instancer / merge 三个
> 工具加"程序化改表"工作流；与 P5 一样纯字节进纯字节出，解析一律复用 `font/parse`
> 唯一真源，打包一律复用 `sfnt_writer`，表重建构件复用内部私有头
> `src/font/transform/sfnt_builders.*`（从 `font_convert` 抽出的唯一一份 glyf/CFF/伴生表编码）。

**共同工程约定**（适用本节全部模块）：

- 错误映射沿用 §6.9；输入预算沿用 §6.9（含 P6 增补预算）；产物确定性：同输入同选项
  逐字节相同（SHA256 可复现），不写时间戳、不写进程相关值。
- 公开头全部带 Doxygen 注释并过文档覆盖棘轮；实现与公开头同路径同名成对。
- 全部模块不依赖 `FontFace` 门面（写侧不参与渲染主链路），直接经 `SfntReader` /
  `TtfFont` / `CffBackend` / `VariationStore`（`font/parse` 私有头）取数据。
- 集合字体（TTC/OTC）统一按 `face_index` 取单 face 处理；**产物一律是独立 sfnt**
  （P6 不做 TTC 重组写出，需要集合用 `sfnt_writer::write_ttc` 自己拼）。

#### 6.13.1 TTX 式 XML 往返（`font/transform/ttx`）

- **定位**：对标 fontTools `ttx -t … -o -`（dump）与 `ttx font.ttx`（compile）的双向流。
  XML 结构对标 TTX（根元素 `<ttFont>`、每表一个同名子元素、`<GlyphOrder>` 可选），
  但**不承诺与 fontTools 输出字节级兼容**——目标是本层自洽 round-trip：
  `dump → compile` 重建等价字体；`compile → dump` 幂等（同字体两次 dump 文本一致）。
- **API**：
  - `dump_ttx(data, size, options, report)` → `Result<std::string>`；
    `TtxDumpOptions{ face_index }`；`TtxReport{ structured_tables, raw_tables, glyph_count }`
    分别记录结构化表 tag、原样表 tag 与字形数（即使失败也可能已部分填写）。
  - `compile_ttx(xml)` → `Result<std::vector<std::uint8_t>>`；输出独立 sfnt
    （`sfnt_writer::write_sfnt` 打包，校验和与 `checkSumAdjustment` 按规范重算）。
- **结构化表**（逐字段重建，compile 时校验字段合法性）：
  - `head`：version/fontRevision/checkSumAdjustment/magicNumber/flags/unitsPerEm/
    created/modified（8 字节整型原值）/xMin..yMax/macStyle/lowestRecPPEM/
    fontDirectionHint/indexToLocFormat/glyphDataFormat；compile 时
    `checkSumAdjustment` 一律重算（XML 里的值仅作展示）。
  - `hhea`：version/ascent/descent/lineGap/advanceWidthMax/minLeftSideBearing/
    minRightSideBearing/xMaxExtent/caretSlopeRise/caretSlopeRun/caretOffset/
    reserved×4/metricDataFormat/numberOfHMetrics。
  - `maxp`：version/numGlyphs；version 1.0 额外字段 maxPoints/maxContours/
    maxCompositePoints/maxCompositeContours/maxZones/maxTwilightPoints/maxStorage/
    maxFunctionDefs/maxInstructionDefs/maxStackElements/maxSizeOfInstructions/
    maxComponentElements/maxComponentDepth。
  - `hmtx`：按字形号列表 `<mtx gid="N" advance="A" lsb="L"/>`；compile 时
    `numberOfHMetrics` 与条目数一致性自检（末条步进覆盖规则由读取方处理，写出按
    全量 metric 重排）。
  - `cmap`：`<cmapFormat4 platformID platEncID language>` / `<cmapFormat12 …>`，映射
    条目统一 `<map code="0xXXXX" gid="N"/>`；compile 按 platform/encoding 组装子表
    （(3,1) → format 4、(3,10)/(0,4)/(0,6) → format 12），格式与平台不匹配 →
    `ParseError`。
  - `name`：`<namerecord nameID platformID platEncID langID>text</namerecord>`；
    compile 按 platform 重建编码串（platform 0/3 → UTF-16BE，platform 1 → ASCII，
    非 ASCII 字符按 '?' 记入并在报告外不校验——round-trip 时 platform 1 的非 ASCII
    记录**原字节不保**，dump 阶段即解码显示；这是有损项，见"往返保证"）。
  - `loca`：`<entry index="N" offset="M"/>` 全量条目；compile **只校验条目数**（
    `numGlyphs+1`），旧 `offset` 不作为约束——glyf 是结构化坐标重编码，字形字节长度
    必然变化（如短向量/REPEAT 展开为 16 位增量），`loca` 一律按重编码后的 glyf
    `offsets` 重建（每字形 2 字节对齐，短 loca 以 `offset/2` 存储，超 131070 报
    `ParseError`）。
  - `glyf`：`<glyph id="N">`；简单字形 `<contour><pt x=".." y=".." on="1"/></contour>`
    + 可选 `<instructions><hexdata>…</hexdata></instructions>`；复合字形
    `<component gid="M" dx=".." dy=".." [scale/matrix flags]/>` + 指令；bbox 由
    compile 重算（XML 里的 bbox 仅展示）。
  - `post`：version/italicAngle/underlinePosition/underlineThickness/isFixedPitch/
    memUseFontSize(4 字段)/fontFormat（version 3.0）；**version 1.0/2.0/2.5 不做结构化**
    （2.0 需内嵌 258 条 Mac 标准字形名表），按 raw hex 原样往返。
- **原样表**：结构化清单之外的**全部表**（OS/2、`CFF `、GSUB、GPOS、gasp…）dump 为
  `<raw tag="OS/2"><hexdata>…</hexdata></raw>`（大写十六进制，每行换行仅美化），
  compile 时**逐字节原样回写**——往返无损。dump 报告把这两类分别记进
  `structured_tables` / `raw_tables`。
- **`<GlyphOrder>`**：dump 可选产出（按字形号列出 glyphNNNNN 名）；compile 忽略该
  元素（字形号即顺序），存在与否不影响结果。
- **XML 细节**：文本/属性一律 XML 转义（`& < > " '`）；hexdata 允许任意空白分隔；
  嵌套深度 ≤ 64、根下表元素 ≤ 4096（§6.9 P6 预算）；未知根属性忽略，未知子元素 →
  `ParseError`（不猜测）；空 `sfntVersion` 缺失 → `ParseError`。
- **往返保证**：对结构化清单之外的表，`compile(dump(x))` 表字节逐字节相等；对结构化表，
  `compile(dump(x))` 再 `dump` 的 XML 与直接 dump 逐字节一致（幂等），表语义等价
  （同 cmap 映射、同轮廓点集），但编码细节可能规范化（loca 短/长统一为长、glyf 表体
  2 字节对齐、hmtx 全量重排）；`head.checkSumAdjustment` 恒为重算值。
- **错误映射**：XML 语法/结构非法、hex 非法、cmap 平台-格式错配、字段越界
  （如 unitsPerEm 超出 §6.6.1 范围）→ `ParseError`；表元素重复 → `ParseError`；
  root 非 `<ttFont>` → `ParseError`；`face_index` 越界 → `OutOfRange`。
- **验收**：合成字体（§6.10 夹具）dump→compile 后 `read_tables` 逐表对比：raw 表逐字节
  相等、结构化表语义等价且二次 dump 幂等；cmap/name/glyf 语义断言；负例覆盖坏 XML、
  坏 hex、重复表元素、未知子元素、unitsPerEm 越界、`face_index` 越界。

#### 6.13.2 可变字体静态实例固化（`font/transform/instance`）

- **定位**：对标 fontTools `varLib.instancer`：把可变字体在给定轴坐标处"烤干"为静态
  字体——产物不含任何可变表，默认实例行为与静态字体一致。
- **API**：`instantiate_font(data, size, request, report)` →
  `Result<std::vector<std::uint8_t>>`；
  `InstanceRequest{ face_index, coords, family_name, cubic_tolerance }`（`coords` 为
  `parse::VariationCoords`，用户坐标，加载时按 fvar 轴范围钳制——与读侧同一语义；
  `family_name` 非空时以 `build_name_table` 重建 name 表，空则原样保留）；
  `InstanceReport{ source_format, pinned_axes, dropped_tables, approximated_glyphs }`。
- **轴完整性**：钉住轴集合必须与 fvar 轴集合**一一对应**——缺轴/多轴均
  `InvalidArgument`（不做"部分钉住保留剩余 gvar"的局部实例化，见 §6.11 P6 非目标）。
  `pinned_axes` 按输入顺序回填成功钉住的轴 tag。
- **glyf 路径**（源含 `glyf`+`fvar`+`gvar`）：
  1. `TtfFont::load(data, size, LoadOptions{face_index, coords})`——gvar 简单字形点集
     增量（含 IUP）、复合字形分量偏移增量（+4 phantom points）、HVAR 步进增量全部由
     读侧唯一真源施加（§6.6.5）；
  2. 逐字形 `glyph_curve_by_id` 取保留曲线（字体单位、y 向上）；
  3. 曲线→glyf 轮廓→`build_glyf_tables` 重建 `glyf`/`loca`（长 loca），head 按实例
     bbox 重建（`make_head`，`indexToLocFormat=1`），maxp 按 maxPoints/maxContours
     重建；
  4. `hmtx` 全量重建：advances 取实例化后 `advance_units`（已含 HVAR），lsb 取各字形
     实例轮廓 xMin；
  5. 丢弃 `fvar`/`gvar`/`avar`/`cvar`/`HVAR`/`VVAR`/`MVAR`/`DSIG` 及 hinting 表
     （`fpgm`/`prep`/`cvt `/`gasp`/`hdmx`/`LTSH`/`VDMX`，进 `dropped_tables`）；
     其余表（`cmap`/`name`/`OS/2`/`post` 等）原样保留。
  输出 flavor `0x00010000`。
- **CFF2 路径**（源含 `CFF2`+`fvar`）：`CffBackend(reader, LoadOptions)` 按 coords
  blend（VarStore `blend` 运算符插值，§6.6.4）→ 逐字形 `outline_curve` →
  `build_cff_table` 重建 CFF1（默认实例语义）；hmtx 重建同上（CFF2 的步进宽增量
  同样经 HVAR）；丢弃 `CFF2`/`fvar`/`gvar`/…/`DSIG` 与 hinting 表，保留
  `cmap`/`name`/`OS/2`/`post`；输出 flavor `'OTTO'`。三次→二次无近似（CFF1 保留三次），
  `approximated_glyphs` 在 CFF2 路径恒 0。
- **边界与错误映射**：非可变字体（无 `fvar`）→ `Unsupported`（不假装固化）；coords
  缺轴/多轴 → `InvalidArgument`；coords 值非有限 → `InvalidArgument`；`face_index`
  越界 → `OutOfRange`；容器/表损坏 → `ParseError`（透传读侧）；字形曲线提取失败 →
  透传底层错误码；单字形点数/轮廓数超 `maxp` 容量 → `OutOfRange`。
- **验收**：合成两轴 VF（wght 100..900 默认 400，gvar 含中间区域与 IUP）在
  default/min/max/中间坐标钉住，断言轮廓点集与 `advance_units` 等于读侧同坐标加载的
  期望值；复合字形 VF（分量偏移随 gvar 移动）钉住后轮廓逐点正确；CFF2 VF → CFF1
  静态字形曲线与 advance 断言；产物经 `font_validate` 无 Error 级诊断、且再加载无
  fvar；负例：缺轴、多轴、非可变输入、坏 gvar。

#### 6.13.3 字体合并（`font/transform/font_merge`）

- **定位**：对标 fontTools `merge` 的安全子集：把 ≥2 个 glyf 轮廓 TrueType 合成一个
  字体，字形号顺序拼接、码点重映射、复合分量重定基；不重缩放、不合并整形表。
- **API**：`merge_fonts(inputs, options, report)` → `Result<std::vector<std::uint8_t>>`；
  `MergeInput{ data, size, face_index }`；`MergeOptions{ cmap_collisions, family_name }`
  （碰撞策略 `FirstWins`（先输入赢，冲突计数进报告）/`Error`（冲突即
  `InvalidArgument`）；`family_name` 非空时重建 name 表）；
  `MergeReport{ input_faces, glyph_counts, codepoint_conflicts, dropped_tables,
  num_glyphs }`。
- **输入约束**：≥ 2 个输入（少了 `InvalidArgument`）；每个输入必须是 glyf 轮廓 sfnt
  （`0x00010000`/`'true'`/`'ttcf'` 按 face_index）——CFF/位图/Type1/UFO 输入
  `Unsupported`；全部输入 `head.unitsPerEm` 必须一致（不一致 `InvalidArgument`，
  **不重缩放**）；合并后 numGlyphs > 65535 → `OutOfRange`。
- **字形拼接与重定基**：第 i 个输入的字形整体平移 `base_i`（= 前 i 个输入字形数之和）；
  **简单字形原始字节原样拷贝**（点结构、指令字节零改动）；**复合字形逐分量重定基**：
  解析组件记录（`ARGS_ARE_XY_VALUES`/字参数/SCALE/XY_SCALE/2×2/WE_HAVE_INSTRUCTIONS
  全套旗标语义与读侧一致），`child_index += base_i`，其余字节（旗标/变换/指令）原样
  保留重编码；重定基后 child_index 越出新 numGlyphs → `OutOfRange`。
- **cmap 重建**：各输入 `SfntReader::cmap_map()` 平移 `base_i` 后合入；同一码点冲突按
  策略处理（FirstWins 跳过并计数 / Error 报错）；统一重建为 format 12 子表
  （platform (3,10)），BMP 范围内且 ≤ 65535 映射时另产 format 4 子表（platform (3,1)）
  ——与 `build_cmap_table` 同一编码构件。
- **度量表重建**：`hmtx` 全量重建（各输入 `advance_units` 平移后拼接，`lsb` 取源轮廓
  xMin；numberOfHMetrics = 新 numGlyphs）；`maxp`/`head` 重建（head bbox 取并集、
  `indexToLocFormat=1`）；`hhea` 取首输入的行高度量、`numberOfHMetrics` 改写为新
  numGlyphs；`OS/2` 保留首输入（如有，记录进报告说明不合并统计字段）；`post` 重写为
  v3.0（重定基后 v2 字形名失效，诚实丢弃而非伪造映射）。
- **丢弃表**：引用字形号/跨字体语义的表一律丢弃并入 `dropped_tables`：
  `kern`/`GSUB`/`GPOS`/`GSUB` 族布局表、`morx`/`mort`、`bdat`/`bloc`/`EBDT`/`EBLC`/
  `sbix`/`COLR`/`CPAL`（彩色/位图引用字形号）、`VDMX`/`LTSH`/`hdmx`/`gasp`、
  可变表 `fvar`/`gvar`/`avar`/`cvar`/`HVAR`/`VVAR`/`MVAR`、`DSIG`；`name` 取首输入
  （或按 `family_name` 重建），`cvt `/`fpgm`/`prep` 随 hinting 丢弃。
- **错误映射**：输入 < 2 / 空输入 / family_name 含非法字符（非 UTF-8）→
  `InvalidArgument`；CFF/位图输入、UFO 目录 → `Unsupported`；UPEM 不一致、碰撞策略
  Error 且真有碰撞 → `InvalidArgument`；numGlyphs 溢出、重定基越界 → `OutOfRange`；
  输入容器损坏 → `ParseError`。
- **验收**：两个合成字体（各自 cmap/glyf + 一个带复合字形的字体）合并后：字形数 =
  两输入之和、码点→新字形号重映射正确、复合字形轮廓（展开后）逐点等于预期、
  碰撞 FirstWins 计数与 Error 报错两分支断言；产物 `font_validate` 无 Error 级诊断；
  负例：单输入、UPEM 不一致、CFF 输入、numGlyphs 溢出。

#### 6.13.4 表级编辑（`font/transform/table_edit`）

- **定位**：TTX"打开文件改一张表再存回"工作流的程序化等价物——`sfnt_writer`
  表集合 API 之上的薄封装，不引入第二套解析。
- **API**（类型复用 `sfnt_writer` 的 `SfntFace`/`SfntTable`/`SfntWriteOptions`）：
  - `load_face(data, size, face_index)` → `Result<SfntFace>`（复用 `read_tables`，
    flavor 一并回填；TTC 按 face 取单 face）；
  - `save_face(face, options)` → `Result<std::vector<std::uint8_t>>`
    （复用 `write_sfnt`，校验和/`checkSumAdjustment` 重算）；
  - `find_table(face, tag)` → `const SfntTable*`（缺失 nullptr）；
  - `replace_table(face, tag, bytes)` → `Status`（存在则原地替换，不存在则追加；
    tag 重复条目视为损坏 `ParseError`）；
  - `remove_table(face, tag)` → `Status`（不存在 → `InvalidArgument`）；
  - `rename_family(face, family)` → `Status`：解析 `name` 表（format 0），把
    nameID 1（family）/4（full）/6（PostScript 名）/16（typographic family）/17
    （typographic subfamily）记录替换为新文本——PostScript 名另行安全化
    （非 ASCII/空白 → '-'，截断至 63 字符）；platform 0/3 记录写 UTF-16BE，
    platform 1 记录写 ASCII（非 ASCII 字符以 '?' 记入）；其余记录原样保留；
    记录按 (platformID, platEncID, langID, nameID) 稳定排序、stringOffset 重排；
    无 `name` 表时新建最小 name 表（format 0，Windows (3,1) + Mac (1,0) 各一组
    nameID 1/4/6）。
- **边界与错误映射**：`name` 表格式非 0、记录截断、stringOffset/length 越界、
  记录数与表长不符 → `ParseError`；`family` 为空 / 含非法 UTF-8 → `InvalidArgument`；
  `face_index` 越界 → `OutOfRange`；face 无任何表（损坏）→ `ParseError`。
  编辑产物必须能被 `font_validate` 通过（无 Error 级诊断）。
- **验收**：rename_family 后逐记录断言（1/4/6/16 替换、其余保留、编码正确），FontFace
  重新加载 `family_name()` 生效；replace/remove/save 往返 + `font_validate` 通过；
  负例：坏 name 表（截断/越界/格式非 0）、remove 不存在 tag、空 family。

#### 6.13.5 P6 验收清单（签收口径）

- **正向**：§6.13.1–§6.13.4 各自的合成夹具断言全绿；TTX 往返幂等；实例化四坐标
  点集/advance 断言；合并重定基与碰撞两策略；表编辑 name 记录逐条断言。
- **回归**：P0–P5 既有测试零变化（`test_ttf_font*` 位图逐字节锁定、写侧
  round-trip 全绿）；`font_convert` 重构到 `sfnt_builders` 后行为不变（由既有
  `test_font_convert`/`test_sfnt_writer`/`test_woff_writer`/`test_subset` 锁死）。
- **工程门禁**：`tools/check_layers.py`（font 仍 L06，无新模块）、
  `tools/check_doc_coverage.py`（4 个新公开头全文档）、`check_headers`（每头独立编译）、
  `gen_single_header`（单头与公开头同笔重生成）、全量构建 + `ctest` 全绿。
- **不做**（显式登记，防止"假支持"）：CFF 合并、部分轴钉住、TTC 重组写出、
  fontTools TTX 字节级兼容、UPEM 重缩放、GSUB 族合并重建。
