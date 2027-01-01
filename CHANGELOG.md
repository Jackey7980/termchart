# Changelog

本项目所有显著变更记录于此。

格式基于 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)，
版本号遵循 [SemVer](https://semver.org/lang/zh-CN/)。

> 版本号与 [`ROADMAP.md`](ROADMAP.md) 的「修订记录」同源，两处不一致时以 ROADMAP
> 为准；某个 tag 的具体内容也可直接 `git show <tag>` 查看（`v0.8.0` / `v0.8.1` 的
> 说明写在 tag 上）。

## [Unreleased]

### Added

- **字体层收尾扩容与加固（2027-01-01，分支「字体层分支」）**：
  - `ttf_font`：补齐复合分量点匹配（`ARGS_ARE_XY_VALUES=0`：先施加分量线性变换，再按父/子原始点号求平移，与 fontTools `_getCoordinates` 一致；越界回退零偏移）；修正 `cff_font` 过期算子注释。
  - `woff_writer`：WOFF2 `glyf`/`loca` 变换版编码（transformVersion 0：36 字节头 + 7 流 + 可选 overlapSimpleBitmap，loca `transformLength=0` 并紧跟 glyf；结构不可编码时整份回退 null transform；单字体与 `ttcf` 集合均支持）。
  - `ttx`：修复 `compile_ttx` 核心漏洞——旧实现对 XML 旧 `loca` 偏移与重编码 `glyf` 偏移逐点强制相等，真实字体坐标重编码后字形字节长度变化（如 200B→353B）必然 `ParseError`；现只校验 `loca` 条目数，按重编码 `glyf` 的 `offsets` 重建 `loca`（2 字节对齐），并补回归测试。
  - `tests/fuzz`：`fuzz_font_parse` / `fuzz_font_write` / `fuzz_font_ttx` / `fuzz_font_ufo` 四目标与结构感知变异种子 `font_fuzz_seeds.hpp`，`--self-test` 进 ctest、`--iterations` 压测与文件复现。
  - `tools/verify_woff2_encode_parity.py` + `woff2_encode_probe.cpp`：WOFF2 编码方向 fontTools 对拍（与既有解码方向 `verify_woff2_parity.py` 互补）。
  - 测试补齐：CFF2 可变字体 instance 路径、点匹配复合字形轮廓与 TTX 往返、WOFF2 变换版目录/轮廓等价与回退、集合变换；文档同步 `font_layer.md`（状态行/蓝图落点/`FontBackend` 公开头路径/§6.6.1/§6.6.3/§6.9/§6.10/§6.13.1）、`capability_matrix`、`ROADMAP`。

- **字体文件操作 P6（`font/transform/`）**：
  - `ttx`：TTX 式 XML dump/compile 往返——`dump_ttx` 把 sfnt/TTC face 写成对标
    FontTools ttx 结构的 XML（根 `<ttFont>`、每表一个子元素），`compile_ttx` 编译回
    独立 sfnt；结构化 head/hhea/maxp/hmtx/cmap(format 4/12)/name/loca/glyf/post-v3，
    其余表以 raw hex 原样往返；dump→compile 表语义等价、compile→dump 幂等；
    XML 解析复用 L2 公共 `io/xml`，打包复用 `sfnt_writer`。
  - `instance`：可变字体静态实例固化（对标 varLib.instancer）——全轴钉住后，glyf 路径
    走保留曲线通道重建 `glyf`/`loca`/`hmtx`（含 HVAR 增量与实例 bbox 的 head 重算），
    CFF2 路径按 coords blend 后重建 CFF1；丢弃全部可变表与 hinting 表并逐表报告；
    缺轴/多轴 `InvalidArgument`，非可变字体 `Unsupported`。
  - `font_merge`：glyf TrueType 字体合并（对标 fontTools merge 安全子集）——字形号
    顺序拼接、简单字形原始字节原样拷贝、复合字形逐分量重定基、cmap 碰撞
    FirstWins/Error 两策略、`hmtx`/`maxp`/`head`/`cmap`(format 4+12) 重建；
    UPEM 不一致不重缩放，直接 `InvalidArgument`。
  - `table_edit`：表集合程序化编辑——`load_face`/`save_face`/`find_table`/
    `replace_table`/`remove_table` 与 `rename_family`（name 表改写：nameID 1/16 替换、
    4/6 按 family+subfamily 重算、PostScript 名安全化、缺失记录按 Windows/Mac 双组补建）。
  - 四模块的 glyf/CFF/伴生表重建构件抽到内部私有头 `src/font/transform/sfnt_builders.*`，
    与 `font_convert` 共用同一份表编码；新增公开头四个（均带 Doxygen 注释、每头独立
    编译通过、已并入 `single_include`）。
- **可变字体复合字形 gvar 支持**（`font/parse/ttf_font` + `variation_font`）：复合字形
  此前在变体路径直接 `Unsupported`；现按 gvar 复合语义对各分量偏移施加增量（每分量一个
  偏移点 + 4 个 phantom points）后递归展开，`VariationStore` 新增 `apply_gvar_ex` 与
  `gvar_advance_delta`（无 HVAR 时从 phantom points 回退计算步进宽增量）。
- **字体写侧 `font/transform/`（P5）**：
  - `sfnt_writer`：TTF/OTF/TTC/OTC 打包（目录按 tag 升序、表体 4 字节对齐、校验和与
    `head.checkSumAdjustment` 重算、DSIG 默认丢弃）、`read_tables`、`normalize_sfnt`；
    TTC 可选表体去重（`head` 永不共享）。
  - `woff_writer`：WOFF 1.0（自研 zlib 压缩）与 WOFF2（自研 brotli **真压缩**：LZ77 哈希链
    匹配 + 规范 Huffman 前缀码，逐 64 KiB 块压缩/未压缩择优，不可压缩块回退未压缩绝不膨胀；
    null transform）写出、`ttcf` 集合写出；`to_woff`/`to_woff2` 便捷入口。
  - `subset`：按码点/字形做闭包并重编号，重建 `glyf`/`loca`/`hmtx`/`hhea`/`maxp`/`cmap`
    等表；支持 TrueType 与 CFF（CharStrings INDEX 过滤、charset 重建、FDSelect 保留）、
    COLR v0/SVG 重映射；布局/变体表默认丢弃并记录。
  - `font_validate`：对 sfnt/TTC/WOFF/WOFF2 做只读结构校验（目录排序/越界/重叠、必需表、
    表校验和、`head` 魔数与 `checkSumAdjustment`、`loca` 单调性、`cmap`/`name`/`post`/`OS/2`
    结构），返回 `FontIssue` 诊断清单；`format_validation` 输出文本。
  - `font_convert`：`convert_font`（TTF↔OTF 曲线互转：二次→三次精确提升、三次→二次按容差
    自适应细分；`CFF2` 按默认实例重建 CFF1；WOFF/WOFF2/TTC 解包直通；重建必需表并记录丢弃
    表/近似字形数）、`convert_ufo_to_sfnt`（UFO 目录 → TrueType 或 OTTO-CFF）与
    `convert_font_to_ufo`（sfnt/TTF/OTF/TTC/WOFF/WOFF2 → UFO v3 目录：`metainfo.plist`、
    `fontinfo.plist`、`glyphs/contents.plist` 与 `.glif`，保留二次/三次曲线、advance 与 cmap
    反查码点，字形名优先 post v2 否则 `uniXXXX`/`uXXXXX`/`glyphNNNNN`；乱码/空输入返回
    `Unsupported` 且不写目录）；配套新增保留曲线通道 `glyph_curve.hpp` 与
    `TtfFont::glyph_curve_by_id`、`CffBackend::outline_curve`、`UfoBackend::outline_curve`。
  - `subset` 的 SVG 表子集化（`font/transform/svg_subset.*`）：按旧→新字形 ID 重命名
    `glyph<id>`、`url(#id)`/`href="#id"` 非字形引用闭包、移除被裁字形引用、丢弃
    `<script>`/`<foreignObject>`、规范未压缩 SVG 表重建；无保留字形时返回空表。
  - OpenType `SVG ` 彩色表按规范严格解析：10 字节头 + 文档索引 + 12 字节区间记录（升序、
    不重叠、边界校验、reserved 必须为 0），文档支持明文 XML 与 gzip（RFC 1952 CRC32/ISIZE
    小端校验，上限 64 MiB），按 `id="glyph<gid>"` 选字形并解析根 `viewBox`；修正
    `gzip_inflate` 尾部字节序（大端→小端）。
- **PFR0 字体解析**（`font/parse/pfr_font.*`）：Bitstream PFR0 头/逻辑字体/物理字体/
  aux 名称与度量/字符表/蓝区、simple（xorus 相对坐标、直线、三次曲线、extra items）
  与 compound（2×2 变换、缩放、平移）GPS，Y 轴翻转后走统一栅格化；版本高于 4 返回
  `Unsupported`；`load_font` 增加 PFR0 分发。
- **Mac dfont 资源叉**（`font/parse/dfont_font.*`）：解析 16 字节头与资源映射，
  按资源 id 升序提取 `'sfnt'`/`'CFF '` 内嵌字体并委托 sfnt/CFF 后端；无字体资源返回
  `Unsupported`，越界/截断返回 `ParseError`。
- **UFO v1/v2/v3 目录解析**（`font/parse/ufo_font.*`）：只读解析 `metainfo.plist`、
  `fontinfo.plist`、`glyphs/contents.plist` 与 glif format 1/2（contour/point、
  component 变换闭包、二次/三次曲线展平、advance/unicode）；`FontFace::load_file`
  对目录直接交给 UFO 后端。
- **公共 XML 只读解析器**（`io/xml.hpp`）：元素/属性/文本、注释、处理指令、DOCTYPE
  跳过、CDATA 与实体、UTF-8 BOM 与深度上限，供 UFO 与后续格式复用，零第三方依赖。
- **cmap format 0 / 6 / 13**：`sfnt_reader` 与 `ttf_font` 补齐旧 Mac 与 BDF 转换常见
  的字符映射子表，并按 12/13 > 4/6 > 0 选择。

### Tests

- 新增 `test_font_pfr.cpp`（5 用例）、`test_font_dfont.cpp`（3 用例）、
  `test_font_ufo.cpp`（9 用例，含 v1/v2/v3 三版本夹具）、`test_xml.cpp`（6 用例）、
  写侧 `test_sfnt_writer_transform.cpp` / `test_woff_writer_transform.cpp` /
  `test_font_validate_transform.cpp` / `test_subset_transform.cpp` / `test_font_convert.cpp`
  与彩色表 `test_font_color.cpp`（SVG 规范布局/gzip/按 `glyph<id>` 选字形与 UFO 写回、
  SVG 表子集化用例）；doctest 2046/2046 通过（581504 断言）。

## [1.1.1] - 2026-12-10

跨平台 CI 修复与文档/工具链收口版本，无库 API 行为变更。

### Added

- 公开头文档覆盖率棘轮门禁：`tools/check_doc_coverage.py` + 基线
  `tools/doc_coverage_baseline.json` + 仪表盘 `docs/reference/doc_coverage.md`，
  接入 `check_all` 与 CI guardrails；未文档声明只许减少，新增头文件必须全文档。
- 文档站点新增四篇指南：`docs/troubleshooting.md`、`docs/guide/porting.md`、
  `docs/guide/from_matplotlib.md`、`docs/guide/degradation.md`；`ABI_POLICY.md`
  与 `CHANGELOG.md` 也渲染为站点页面。
- `tools/doxygen_extra.css`：Doxygen 主题样式扩展。

### Changed

- Doxygen 文档配置重做：开启 `WARN_AS_ERROR`（与 `WARN_IF_UNDOCUMENTED=NO`
  耦合锁定）、`GENERATE_TAGFILE`、`ALIASES`（`\threadsafety` / `\complexity` /
  `\abi` / `\terminal` / `\since`）、`QT_AUTOBRIEF`、`HTML_COLORSTYLE` 与额外 CSS；
  `SOURCE_BROWSER=YES` + `INLINE_SOURCES=NO` 保持只渲染一份源码。
- `ApiOptions` 与 `api/quick.hpp` 的公开声明补齐 Doxygen 注释，并重生成
  `single_include/termchart.hpp`。
- 中英文 README 强化像素栅格渲染卖点，补充一条可复制运行的快速开始命令。

### Fixed

- `tools/gen_api_docs.py`：解析 `TERMCHART_MODULE_LAYERS` 时先剥离注释，不再被
  行尾注释里的右括号（如 `io(L2)`）截断层号表，并补回归夹具与测试。
- macOS / libc++：`dtype` 的 2^N 边界计算不再依赖非 `constexpr` 的 `std::ldexp`，
  改用 `constexpr` 循环，消除 clang 下的编译失败。
- UBSan：AV1 range coder 归一化时若传入的 `rng` 超过 16 位，改为右移归一化，
  消除负移位未定义行为。
- LeakSanitizer：C API 复用同一错误句柄连续失败时，`set_err` 先释放旧字符串。

## [1.1.0] - 2026-12-09

AV1 自写编码器阶段 1–8 全链路闭合：8-bit 4:2:0 的帧内/帧间、变换量化、熵编码、
deblock/CDEF/循环滤波均有 libdav1d 逐像素 PASS 记录；本版收口任意分辨率整帧编码，
使输出码流可被 libdav1d 与 libaom 双解码器重建为与编码器 recon 逐字节一致的画面。

### Added

- **AV1 任意分辨率整帧编码**：帧网格按 8 像素对齐、缓冲区按 64 对齐，宽高不再要求
  64 的倍数（下限一个 64×64 超块）。边界块按规范折叠二元 CDF，一维越界统一强制
  SPLIT；24 个分辨率（含 100×68 / 136×136 / 320×240 / 1000×700）在 libdav1d 与
  libaom 双解码器下逐字节一致，8 像素步长网格 169 组全通过。
- **自适应 CDF 影副本**：熵编码的 CDF 状态按默认表地址缓存、跨 tile/帧继承，关键帧
  复位；布尔符号用独立的两项特化，避免与多符号表混用 count 槽。

### Fixed

- **边界折叠错用 count 槽**：10 符号 partition CDF 把自适应 count 存在 `cdf[9]`，
  `gather_vert_alike` 误把它当 VERT_4 的表尾分界值，自适应后折叠质量少算 count，
  导致一维越界符号写/读分歧；改从 `cdf[8]` 取 VERT_4 概率。
- **非 64 倍数宽度的期望图整行错位**：参考 YUV 按紧排宽度取样，而 recon 行跨距是
  64 对齐宽度；改为按 recon 跨距取样。
- 同步 CDF 测试到「n = 符号数、count 在 `cdf[n-1]`」语义，残差解码助手改走自适应
  影副本；`ctest` 94/94（合并 master 后 95/95）、doctest 1680 用例全通过。
- **Sugiyama 示例的位图/矢量出口不画箭头**（方向信息全丢）：终端路径有 `draw_arrows()`，
  而 `build_scene()`（PNG/SVG 出口）只描折线、从不画箭头头 ⇒ 分层拓扑图在位图里看不出
  边指向。现按 `Edge::arrow()`（`None` / `AtTarget` / `Both`）在 route 末端/起点画
  "V"形箭头（场景单位 1 格长、±24°）。

## [1.0.0] - 2026-11-01

首个语义化稳定版：核心稳定、可用、值得信任。本版把"图像/视频编码、DSL 解析、Python 绑定、
主题体系"四块补齐到可发布状态，并修掉若干真实缺陷（含 2 个会让产物静默降级/崩溃的 bug）。

### Breaking

- **`termchart::media::image::ImageFormat`（解码侧）更名为 `DetectedFormat`**：此前 `image` 命名空间下
  同时存在两个 `ImageFormat`（编码侧的导出格式集 / 解码侧的嗅探格式集），底层类型还不一致。
  普通构建没有 TU 同时 include 两者所以不报错，但**单头合并产物**会把两者拼进同一 TU，直接
  "multiple definition" 编译失败。解码侧重命名为 `DetectedFormat`；编码侧 `ImageFormat`
  （`encode()` / `save_image()` 的公共 API）**保持不变**。

### Added

- **图表统一 `to_scene` 大迁移 + GeoMap 收尾**：`chart/` 各图种统一产出 `scene::Scene` IR（cartesian 核心 7 + 剩余 14、indicator 5、text 4、statistical 11、flow 2、polar 8、geo 5、hierarchical 6、financial 6 等，共 73 个图表头已接 `to_scene`）；`chart/geo`（GeoMap）补齐分级图例/色标、命中测试、离线地图数据分发、TopoJSON 缝合离线回归；`backend` 加 SVG/PDF 文字轮廓化 `text-to-outline`。

- **自包含 VP8L 无损 WebP 编码器**（零外部依赖）：`image/webp_encode` 按 WebP Lossless
  Bitstream 规范实现（RIFF/WEBP/VP8L 容器 + 5 棵 canonical Huffman），接进统一分发器
  `encode(ImageFormat::Webp)`；示例 `85_webp_lossless` + 单测（9 用例 / 91 断言，含独立最小
  VP8L 解码器逐字节回环）。
- **自包含 VP8L WebP 解码器**：WebP 读取不再强制依赖可选的 stb_image。
- **H.264 / H.265 自写编码器 + MP4 封装**：视频侧零外部依赖（不调 libavformat/ffmpeg）。
- **GIF 多帧 + 循环**：NETSCAPE2.0 loop 扩展、逐帧延时、median-cut 调色板 + LZW。
- **DSL 解析补齐**：Mermaid Sequence 的 `loop`/`alt`/`else` 等逻辑块（标签、嵌套深度、分支、
  每条消息的归属全部进 AST）；Graphviz DOT 的 `node [...]` / `edge [...]` 全局默认属性
  （对所有节点/边生效，显式属性优先）；D2 的 `style: {...}` / `vars:` / `classes:` 块
  （不再整块丢弃，也不再造出名为 `classes` 的幽灵节点）；PlantUML 类成员的可见性 / 名称 /
  参数表 / 返回类型结构化（原文字段保持原样原序）。
- **AST 查找 O(1)**：`AstGraph` 增加 key→下标索引（`nodes` 仍是唯一真源，索引只是加速器，
  外部直接改 `nodes` 时自动重建）。
- **CSV 流式解析**：`parse_csv_stream(istream&, …, CsvRowSink&)` 内存 O(一行)；`sniff_columns`
  改为只读样本行推断类型，不再为推断 100 行把整个文件读进内存。
- **Python 绑定可装可导入**：`cmake.source-dir` 修正为仓库根、补 `install(TARGETS …)` 与
  `.pyi` 存根安装（此前模块能编出来但进不了 wheel，`pip install` 后直接 ImportError）；
  wheel 不再背上 200MB 的 C++ SDK；类型存根与模块实际导出完全一致。
- **全局主题打通**：调色板下沉到 `color/`（L2）——此前它住在 `widget/`（L18），而分层规则
  "只能 include 层号 ≤ 自己模块"使得 `chart`（L12）根本引用不到，"全局主题"实际分裂成两套
  配色。现 `chart` 与 `widget` 共用一份色板，`chart::set_default_palette()` 装一张即全局换肤
  （缺省仍走历史 ansi16 色号，图表金标输出零变化）。
- **CI 认证**：新增 `encoder-cert` 作业，用真实解码器（Pillow / ffprobe）校验 WebP 产出，
  不再只靠库内自测。

### Fixed

- **`VideoCodec::AV1` 静默产出 H.264 的 MP4**（真 bug）：旧实现用 `is_hevc = (codec == H265)`
  二分，AV1 落进 H.264 分支——调用方请求 AV1，拿到的是货真价实的 H.264 文件且不报错。
  现在 `is_video_codec_supported()` 可预检，`encode_mp4` 对未实现码流显式失败，
  `save_image` 返回可区分的 `ErrorCode::Unsupported`。
- **CSV 流式解析的无限循环**（真 bug）：`read_field_stream` 读到分隔符只 peek 不消费，而
  `read_row_stream` 未跳过它 → 下一轮又 peek 到同一分隔符 → 空字段 → 又是 Delimiter →
  死循环，`fields` 无限增长直至 `std::bad_alloc`。任何含分隔符的输入都会触发。
- **全量编译告警归零**：`-Wall -Wextra -Wshadow -Wconversion` 下 13 处 sign-conversion、
  `-Wold-style-cast`、`-Woverloaded-virtual`（`BoundsVisitor`/`CountingVisitor` 只 override
  部分 `visit`，隐藏了基类其余 14 个重载）、`-Wmissing-field-initializers`、
  `-Wformat-nonliteral` 全部清零（clean 全量重编 0 warning / 0 error）。
- **guardrails 两红**：`check_header_only` 的"缺失同名实现 + 孤儿实现"双重违规（`mp4_mux.cpp`
  更名 `mp4.cpp` 与 `mp4.hpp` 配对）、WASM 入口 TU 走白名单豁免；`gen_single_header --check`
  由不一致转一致（单头产物按全部头改动重生成）。
- **PDF 后端**：未设色时原先写出非法的 `"rg g"`，改为落黑色；路径按描边色画线、不填充，与
  SVG / `scene_renderer` 约定一致。
- **GUI 渲染库 `ChartGeom` 不变式越界崩溃**：`termchart_gui` 的 `lerp_geom`→`recompute_tangents` 在动画收敛时对 `g.xs`/`g.ly` 越界下标（`vector<double>::operator[]` abort）。根因 `GaugeRenderer`/`PolarRenderer::compute_geom` 只设 `n=1` 却留空 `xs`/`ly`，破坏“长度 == n”不变式，且 `lerp_geom` 守卫漏校验 `ly.size()` 与 `xs.size()==n`；天气 demo 联网必崩。修复：`recompute_tangents` 按 `min(n, xs, ly)` 收敛、`lerp_geom` 强制不变式校验（不齐即吸附目标）、`gauge`/`polar` 的 `compute_geom` 补齐 `xs`/`ly` 到 `n`；新增 `--dump`/`--simulate`/`--feed` 诊断开关；gdb 复现并验证真实联网交互不崩。

## [0.9.0] - 2026-10-24

本版把 AutoViz 对**不可信输入**的处理口径收口（`v0.8.1` 之后的四类修复见下面
「Fixed」第一条），不含新的图表类型。下列「阶段」条目是 v0.1–v0.8 的能力汇总——
它们随首个 `v0.8.0` tag 已经发布，此处一并留档便于查阅。


- **AutoViz（L21）**（2026-10-16 → 10-24）：`api::auto_plot` 一行出图——列画像
  （数值 / 时间 / 类别 / 文本、量纲标记、桶宽推断）→ 候选管道（时间折线、类别折线、
  类别柱状、事件柱状、直方图）→ 解析分 + 光栅分 + 否决 → 选中出图；离群值裁剪双闸
  （小样本保护）、日历对齐的 X 刻度、`notes` 留痕、`final_clip_desc` 单一播报口径。
  用法见 `docs/guide/autoviz.md`，边界见 `docs/limits.md`。
- **阶段 0–1**（2026-10-10）：护栏三件套（分层 / 头文件自洽 / 生成物一致）、
  core / util / color / term / render / api 模块、终端上色闭环（example 01）。
- **阶段 2**（2026-10-11）：`scene` / `canvas` / `scale` / `raster` /
  `image`（Bitmap + 自包含 PNG 编解码）、盲文 2×4 与半块 1×2 子像素渲染
  （example 02）。
- **阶段 3**（2026-10-11 → 10-12）：`layout` / `chart` / `document` /
  三物种 `backend`（snapshot ansi·text·html_pre·json / vector svg /
  structured html·markdown）/ `interaction`（输入解析、命中测试、事件分发、
  焦点链）；带坐标轴的折线 / 柱状图（examples 03、04）；SVG / HTML / JSON
  导出（examples 34、35、36）；三个可扩展性契约实验（`tests/integration/replace_*.cpp`）。
- **阶段 4**（2026-10-11 → 10-13）：`graph` 模块（节点/边模型、分层与力导向等
  布局、正交 / 直线 / 样条 / 弧线路由、形状、占用栅格、标签避让）与 21 个
  `diagrams` 图种（flowchart、state_machine、mindmap、orgchart、uml_class、
  uml_sequence、er_diagram、metro_map、sankey 等）；示例 14–20；性能基线
  `bench/bench_sugiyama`、`bench/bench_force`。
- **阶段 5**（2026-10-12）：L17 `dsl`（lexer / parser_base / ast /
  dsl_registry / mermaid 系）与 mermaid 流程图解析（example 33）；
  `interaction` 深化（highlight / select / brush / legend_toggle / immediate，
  example 30）；`fuzz` 目标与 `ctest --preset fuzz`。
- **阶段 6 起步**（2026-10-11 → 10-12）：`image` 位图协议（sixel / kitty /
  iTerm2 内联 / 半块，example 38）。
- **chart 九个子目录铺开**（2026-10-12）：cartesian / polar / statistical /
  hierarchical / financial / flow / geo / text / indicator。
- **工程设施**：`.github/workflows/ci.yml`（护栏三件套 + ctest 双平台）、
  PNG 解码样本生成器、Turbo 色表官方数据源与生成链。

### Fixed

- **AutoViz 容错语义（v0.9.0）**：裁剪结论双出口（图题写"裁去 2 个极值"、告警写
  "不裁轴"）收敛到 `ChartCandidate::final_clip_desc` 单一真源；X 轴假精度（真凶是
  `scale::ticks_for` 在 epoch 秒上按 10 的幂取整成 50000s，把 41 小时的数据撑到
  02-28 17:33 ~ 03-03 01:06）改走 `nice_bucket_seconds` 的日历对齐档位；JSONL 位置式
  数组行按列序 zip 并计 `lines_zipped`（宽度不符仍丢弃计 `lines_skipped`）；`15%` 与
  金额混列按缺失处理并告警（**拒绝 ×100** —— 那是把 15% 伪造成 15 元），空值率不再对
  量纲闸双重记账（否则 1 个格子就能把折线解析分从 0.968 压到 0.918、输给事件柱状图）。
- Scene → Canvas 收口（R12）：描边改走 braille 2×4、填充走 halfblock 1×2，
  修复「盲文空白误判为空格导致多次收口互相擦除」的真 bug。
- metro 路由：45° 对角场景改用锚点候选对（16 对全枚举），消除穿框与退化。
- sankey 丝带 / 标签、knowledge_graph 力导向分离步长、uml_activity 的
  显式 initial/final 语义——已登记的 5 处已知红全部清零。
- Windows 控制台 VT 支持（`platform::enable_vt`）与真彩色探测。

### 已知边界（非缺陷，文档化）

- PNG 解码不支持 Adam7 隔行；16 位样本取高字节；
- `bench/layout_force` 为平方复杂度，大图需 Barnes-Hut；
- 位置式数组、百分比混列、epoch 数字串、时间格式族与时区口径详见
  [`docs/limits.md`](docs/limits.md)；
- 能力矩阵与规格差距见 `docs/reference/capability_matrix.md`。
