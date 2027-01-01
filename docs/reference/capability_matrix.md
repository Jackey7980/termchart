# 能力矩阵（手写，非生成物）

本文件回答三个问题：**现在真正能做什么**、**哪些路径仍是占位**、**规格里还差什么**。
它由人手维护；`docs/reference/module_matrix.md` 是生成物（`tools/gen_module_matrix.py`），
两者不要互相抄。

- 规格（做成什么样）：`structure.md`
- 计划（什么时候做）：`ROADMAP.md`
- 本文件（当前真实能力与缺口）：这里

数字口径（**2026-12-13 按源树重数 + 全量实跑**，替代 12-08 / 12-12 / 11-16 的旧值）：
`include/termchart/**/*.hpp` **760 头**（31 模块目录 + 横切 `detail/`）+ 并列
`include/termchart_gui/**/*.hpp` **37 头**（另 `include/termchart/gui/` 4 头复用核心）、
`src/**/*.cpp` **445**、`examples/*.cpp` **88**、`tests/**/*.cpp` **244**、golden 103 份。
`ctest`：**97 项全通过**（5 套件 + 88 示例 + 3 个 bench `--quick` 冒烟 +
1 个 AV1 外部解码器对拍 `av1_qidx_oracle`；`ctest --preset fuzz` 另有 fuzz 自检）。
doctest：**termchart_tests 1789 用例 / 455355 断言 / 0 失败**；`check_all` 全绿（**797 头**独立编译、生成物一致、分层通过、CLI 回归通过）；仓库已有 `v1.0.0` tag。
共享库构建（`TERMCHART_BUILD_SHARED=ON`，Windows MinGW DLL）亦链接通过，CI 有独立 `shared build` job 守符号导出面。
下文中 416/399/333 头、81/87 示例、173/204 测试源、1053/1494 用例等均为**历史快照**，不作现状引用。
改动后请重跑下列命令再更新本文件。

```bash
cmake --build --preset ninja
build/ninja/tests/termchart_tests.exe          # 单元 + 集成 + golden
ctest --preset ninja                            # 套件 + 示例 + bench 冒烟
cmake --build --preset ninja --target check_all # 分层 + 自洽 + 生成物 + 每头独立编译
```

---

## 一、模块能力（L0–L22）

| 模块 | 层 | 状态 | 真实能力 | 占位 / 缺口 |
| --- | --- | --- | --- | --- |
| `core` | 0 | 可用 | 单元格/缓冲/样式/属性/点矩形/错误码 | — |
| `util` | 1 | 可用 | UTF-8、grapheme、宽字符、文本、格式化、日志、**几何**（点线距离/严格线段相交/多边形/凸包）、**计时**（单调时钟/秒表/帧计时/超时）、**调度**（单线程定时任务，时间源可注入）、**可取消任务句柄**、**base64** | — （`base64` 是规格清单外的补充，理由见 ROADMAP 的 `util/` 条目） |
| `color` | 2 | 可用 | xterm-256/16 色表、量化、调色板、渐变、**`resolve`（Color/Style → 真正 RGB，GUI 与位图输出的分界点）**、**`colormap` 的 Turbo 用官方 256 级色表**（数据源 `assets/colormaps/turbo.dat` → `tools/gen_turbo_table.py` → `detail/turbo_table.hpp`；级点处与官方表逐字节一致） | — |
| `detail` | −1 | 生成物 | 盲文表、块字符、Unicode 属性表、**Turbo 色表** | 层号 −1（横切数据表，任何层可 include）；由 `tools/` 生成，**禁止手改**；`turbo.dat` 的取数脚本需要 matplotlib，故不进构建管线（`gen_turbo_table.py` 才是管线里的那一环） |
| `term` | 7 | 可用 | ANSI 序列、能力探测、光标、平台拆分、**鼠标开关**（模式/编码两组 DECSET）、**OSC 52 剪贴板**、**OSC 8 超链接**、**DA1/DA2 主动探测与回复解析**、**颜色降级桥接** | — （规格 13 个文件全部落地） |
| `render` | 14 | 可用 | 全量/增量渲染、差分、SGR 序列化（唯一生成点）、脏区、**`compositor`（图层合成）** | `render_full()` 行间 CRLF、末行无行尾；一行出图/CAPI 出口自行补末尾 CRLF（见 FAQ） |
| `api` | 21 | 可用 | `print`、`render_chart/print_chart`、`quick::plot/scatter/bar`（一行式）、`auto_plot/auto_plot_text`、`render_line/print_line/hello`、`chart_to_scene/image/protocol`、`write_stdout/stderr/flush_stdout`（Windows 切二进制模式避免 CR CR LF）、状态码 | 规格旧名 `quick_line` / `quick_bar` 改以 `render_plot`/`plot`、`render_scatter`、`render_bar` 落地；迷你线走 `chart/sparkline`，表格走 `document::TableModel`——两者无 `quick_*` 独立入口 |
| `scene` | 4 | 可用 | 矢量 IR（命令变体 + 访问者 + SceneBuilder）、**`bounds`（几何包围盒，GUI 决定画布/无效区时需要）** | — |
| `canvas` | 10 | 可用 | 画布、图元、`Scene → Canvas` 桥接、**扫描线填充**（横向精确覆盖 + 纵向超采样）、**路径**（曲线自适应细分、四段贝塞尔圆）、**正交折线方块字符**（`draw_polyline` 自动合成 ┌┐└┘├┤┬┴┼，多次调用可累积成交叉）、**图层合成**（Overlay/Replace/Tint + 最小重绘包围盒）、**2D 仿射变换**（含字符宽高比补偿）、**裁剪**（矩形精确 / 凸多边形 / 非凸明确不支持多边形裁剪） | `ImageOp` 仍是阴影块占位（Scene 无像素源） |
| `scale` | 3 | 可用 | 线性/对数/nice/刻度/自动域 + **注册表** + `TimeScale`/`CategoryScale`/`BandScale` | — |
| `math/spatial3d` | 1 | **新增** | 3D 数学原语（header-only，math L1 子模块）：`mat4`（行主序 4×4 齐次，成员式 `perspective_mutable`/`ortho`/`look_at`/`rotate_axis` + 自由函数兼容旧调用）、`camera`（轨道相机 + 透视投影 + 矩阵缓存 + `project_batch`）；向量复用 `math/vec/vec3`（不再自带一份 Vec3） | — |
| `math/spatial4d` | 1 | **新增** | 4D 数学原语（header-only，math L1 子模块）：`mat5`（5×5 齐次，矩阵×列向量）；**4D 的 6 个旋转平面** XY/XZ/XW/YZ/YW/ZW（正角把第 i 轴送向第 j 轴）；4D 平移/缩放；`camera4`（4D→3D 透视投影——相机架在第 4 轴 +W，`scale=focal/w_view` 即“除以 W”的齐次除法，相机处/后方/近裁剪内不可见，`focal_from_fov_deg` 与 3D 同式）；**几何/场/网格纵切**：`simplex4`（4D 体积、重心坐标、内外判定、朝外面法向）、`hull4`（4D 凸包，按 3D 子凸包拼接）、`delaunay4`（增量插入的 4D Delaunay）、`hopf`（S³→S² 纤维化，沿纤维旋转不变）、`interp4`（重心 / 张量积格点 / IDW）、`field4` + `field4_ops`（四线性采样、中心差分梯度、二阶差分拉普拉斯与每轴二阶导、散度/旋度、沿轴归约、保物理范围重采样）、`marching4`（4D 等值面 → 三角网格，每 5-cell 拆 5 个四面体，出网格前剔除零面积三角形并压掉孤立顶点）、三角网格工具 `mesh_simplify`（QEM 边折叠）/ `mesh_repair`（焊接、去重复面、去退化面、定向、补洞、压缩）/ `mesh_io`（OBJ 读写、PLY/STL 读） | 4D 等值面**渲染**与凸包/Delaunay 空间加速在 1.x 未做，**已排入 2.0**（见 `ROADMAP.md`「〇·续、2.0 规划」）：等值面是 3 维的，线框量级 O(N³)（5⁴ 网格即 1.5 万三角形、约 10 s/帧），1.x 只交付数据层；凸包/Delaunay 当前 O(n²)，10⁴ 量级点不适合 |
| `math` | 1 | **新增（数据管线）** | header-only 数值内核：`stats`（mean/median/variance/stddev/covariance/pearson，Kahan 补偿 + Welford 单遍，NaN 跳过）、`interpolate`（`linear_at` + `CubicSpline` 自然三次样条，Thomas 三对角 O(N)，越界钳位不外推）、`fft`（radix-2 Cooley-Tukey 原地，逆变换缩放 1/N 往返恒等，非 2 幂 fail-loud）、`linalg`（稠密 n×n 行主序 multiply/inverse/solve/determinant，部分选主元，span+double 无模板）、`special`（gamma/ln_gamma/erf/erfc 统一 NaN 边界口径 + Bessel J0/J1/Jn 级数+Hankel 渐近） | PCHIP 单调样条未做 |
| `io` | 2 | **新增（数据管线）** | `csv`（零拷贝 `string_view` 状态机 + `from_chars` 数值列；delimiter 自动嗅探/BOM/注释行/CRLF/引号转义；空与 NA 族 → NaN，非数字字段带行列诊断报错）、`json`（完整解析器——dsl/json 核心 git mv 下沉，`dsl/json.hpp` 留 using 别名 shim）、`stream`（`LineReader` 64KB 分块 + 超长行 compact/翻倍，GB 级不 OOM） | 与 `dsl/csv_sniff` 两份 CSV 解析并存（后者输出 `document::TableModel` L8，层号硬墙无法下沉；远期合并见 backlog） |
| `data` | 4 | **新增（数据管线）** | `scalar_parse`（脏标量清洗器："赛博法医"入口；千分位/货币符号/百分号/会计括号/U+2212 负号/全角/NA 族 → `ParsedScalar{status,value,unit,flags}`，认不出标 Invalid 保留原文、缺失标 Empty，**绝不崩**）、`dataframe`（容错 CSV 读取：每个字段一个 `Cell{raw,num,type,flags,unit}`，文本列留原文、脏值清洗成数、缺列补 `Ragged` 空位、**整表绝不报错**——与 `io/csv` 的严格数值入口并存，两条哲学互补）、`fill_missing`（ForwardFill/LinearInterp/Drop；LinearInterp 两遍 O(N)）、`rolling`（mean/sum→滑动和；stddev→Welford 加/减；min/max→单调双端队列；median→双 multiset——全 O(N) 或 O(N log W)；`ema` O(N) 递推）、`ohlc`（时间轴等宽分桶 → open/high/low/close；时间戳**必须非降序**，否则 fail-loud 返回 `InvalidArgument`）、`resample`（单遍收集 + 每桶规约，统计收编 `math::stats`）、`aggregate`（histogram/quartiles/group_reduce，悬垂指针已修：owned 持有视图指向的堆缓冲）；示例 `76_csv_to_chart`（CSV→LinearInterp→EMA→braille 双曲线→统计行，确定性） | — |
| `image` | 5 | 可用 | `Bitmap`（RGBA，含 `fill_rect`/`blit_over`/`scaled_to`/通道转换等合成原语）、`FloatField`（标量场）、`convert`（位图 ↔ 标量场：Rec.601 亮度、阈值双色）、`encode_png`（自包含 PNG 编码）、`encode_jpeg`（自包含 baseline JPEG 编码，零依赖；仅 *解码* 才需 stb_image）、`encode_mp4`（零依赖 MP4(ISO-BMFF) 封装 + 自写 H.264/H.265(I_PCM) 编码器，经 `EncodeOptions::video_codec` 选 H264/H265）、`encode_gif`（零依赖 GIF89a 封装：median-cut 调色板量化 + LZW，支持多帧动画）、`encode_webp`（零依赖自写 VP8L **lossless** WebP：RIFF 容器 + canonical Huffman 码字反转发码，逐像素精确；v1 为平面码长表 + 字面量像素，无 LZ77/无变换，故体积约 4 字节/像素）、`encode`（统一格式分发器，`ImageFormat` 枚举选 PNG/JPEG/MP4/GIF/WebP）、`api::save_image`（高层写盘入口，编码+写文件一步；**多帧重载**喂动画/GIF/MP4）、**`png` 解码**（自带完整 inflate：stored/固定/动态 Huffman + 五种滤波 + 颜色类型 0/2/3/4/6 + 1/2/4/8/16 位深 + tRNS）、`bmp` 解码（原生零依赖：1/4/8/24/32 位深、bottom-up/top-down、BITFIELDS）、**`decoder`**（按魔数识别格式并分发；PNG/BMP/**WebP** 原生零依赖，JPEG/GIF 经 vendored `stb_image`（可选，默认 OFF、缺失即 `Unsupported`）；WebP 原生解码器仅支持本库编码器产出的无损字面量流，含变换的外部 WebP 回落 stb） | 不支持 Adam7 隔行（报 `Unsupported`）；16 位取样到高字节；**JPEG/GIF *解码* 仍需 `TERMCHART_ENABLE_STB_IMAGE=ON`，否则 `Unsupported`；但 **WebP 解码现已原生零依赖**（仅支持本库编码器产出的无损字面量流，含变换的外部 WebP 回落 stb）；*编码*（JPEG baseline / **GIF89a** / **MP4-H.264/H.265** / **WebP VP8L**）本库自包含、零依赖；AVIF 编码尚未落地；WebP 编码为 v1（仅无损单帧、无 LZ77/无变换，体积未优化）** |
| `font` | 6 | **新增** | **所有字体格式解析的唯一归口是 `font/parse/`**：sfnt/TTF-glyf、OTF-CFF/CFF2、TTC/OTC、WOFF/WOFF2、BDF/PCF/FNT、COLR/CPAL+SVG/sbix/CBDT、可变字体（fvar/gvar/HVAR）、Type 1（PFA/PFB、CID-keyed、Type 42）、**PFR（Bitstream PFR0）、Mac dfont（资源叉 'sfnt'/'CFF '）、UFO v1/v2/v3 目录**；UPEM 级 `units_per_em` / `glyph_index` / `advance_units` / `identity()`；`font_face`（唯一字体句柄，整形层只见度量）、`font_set`（覆盖优先回退链，CJK 与拉丁可分属不同字体）、`font_database`（平台字体目录 + 用户路径 + 家族名发现 + 缓存） | 格式差异见 `docs/design/font_layer.md` §6；不执行 hinting（Type 1 只执行轮廓绘制算子，`callothersubr` 显式 `Unsupported`）；`font/transform/` 写侧已落地 `sfnt_writer`（TTF/OTF/TTC/OTC）、`woff_writer`（WOFF 1.0 zlib / WOFF2 自研 brotli 真压缩编码）、`subset`（glyf/CFF 子集）、`font_validate`（结构校验诊断）、`font_convert`（TTF↔OTF 曲线互转、CFF2→CFF1 默认实例、WOFF/WOFF2/TTC 解包直通、UFO→sfnt、**sfnt→UFO v3 写回** `convert_font_to_ufo`；保留曲线通道 `glyph_curve`）；`subset` 含 SVG 表子集化（字形 ID 重映射、引用闭包、裁掉被移除字形引用、丢弃 script/foreignObject），`SVG ` 表按规范严格解析（区间升序/不重叠/边界/reserved）并支持 gzip 文档与 `id="glyph<gid>"` 选字形；**P6 文件操作已落地（2027-01-01）：`ttx`（TTX 式 XML dump/compile 往返：结构化 head/hhea/maxp/hmtx/cmap/name/loca/glyf/post-v3 + 其余表 raw hex 原样回写）、`instance`（可变字体静态实例固化：glyf 走保留曲线通道、CFF2 blend 后重建 CFF1，全轴钉住）、`font_merge`（glyf 字体合并：字形拼接、复合分量重定基、cmap 碰撞两策略）、`table_edit`（load/save/replace/remove/rename_family）**，表重建共用内部 `sfnt_builders` 唯一构件；**收尾扩容（2027-01-01）：复合分量点匹配（`ARGS_ARE_XY_VALUES=0` 按父子原始点对齐）、WOFF2 glyf/loca 变换版编码（transformVersion 0，不可编码回退 null）、字体层 fuzz 四目标（parse/write/ttx/ufo）与 fontTools WOFF2 编解码双向对拍；`ttx` compile 按重编码 glyf 重建 loca（只校验条目数）**；METAFONT 宏语言未做 |
| `raster` | 6 | 可用 | 盲文/半块/象限/竖条/密度字符 + 注册表 + 自动选择 | `sextant`（U+1FBxx 新区块，终端支持度低）显式推迟 |
| `layout` | 11 | 可用 | `PlotArea`、轴/网格/图例/标题/标签、**`facet`（纯几何矩形划分，不认识 chart）**、**`auto_margin`（由标签宽度/标题/图例反推四边留白）**、**`label_avoid`（通用避让，graph 侧转引同一实现）**、**`annotation`（参考线/区域高亮/标注，一律裁剪在绘图区内）** | — （规格 11 个文件全部落地） |
| `chart` | 12 | **可用（11 子目录规格齐备，68 + 88 = 156 文件）** | 基类 + 系列 + 注册表 + `context`（绘制开关）+ `dataset`；**cartesian 23/23**（在既有 7 个之上补齐 bubble/candlestick/boxplot/violin/contour/errorbar/waterfall/gantt/dumbbell/ridgeline/parallel/mosaic/qq/bullet/streamgraph）；**polar 8/8**（pie/donut/rose/radar/gauge/polar_bar/polar_line/polar_heat）；**statistical 11/11**（distribution/ecdf/corr/pca/regression/roc/forest/survival/autocorr/seasonal/bland_altman）；**hierarchical 6+1**（treemap/sunburst/dendrogram/pack/icicle/tree_view + node 辅助）；**financial 7/7**（depth/volume/renko/kagi/point_figure/yield_curve/drawdown）；**flow 2/2**（funnel/stream）；**geo 4/4**（字符图种 choropleth/tile_grid/hexbin/dot_density；真 GeoJSON 栅格化见下方 `chart/geo` 行）；**text 4/4**（wordcloud/tag_cloud/table/progress）；**indicator 5/5**（gauge_kpi/progress_ring/star_rating/status_light/thermometer）。测试：九个子目录测试文件全部接入（ctest 全绿，739 用例 / 190594 断言） | 各图种多系列/堆叠变体未做 |
| `chart/geo` | 12 | **可用** | `GeoMap`（真 GeoJSON 栅格化，独立于上行的字符 geo 图种）：4 投影（Equirectangular/WebMercator/Orthographic/LambertCylindrical）+ `GridFit` 等比取景；3 条字符出口（`draw`→`CellBuffer` / `to_scene`→`Scene` / `rasterize`→盲文·象限·半块 `CellBuffer`）+ 1 条位图出口 `render_bitmap`（真彩 PNG/sixel 数据源）；分级 `bins` 三字符出口一致、`legend_bins`/`render_legend` 分级色标（位图右侧纵向色带）、`hit_test(lon,lat)` 命中（HitRegion 基础）；`assets/maps/{world,cn,cities}.json` 离线数据随安装包分发。示例 `67_world_map` / `68_cn_province` / `69_city_plot`。测试 `tests/unit/chart/geo/test_geo_map.cpp`（48 用例） | 经纬网格未接（死字段已删） |
| `chart/spatial3d` | 12 | **新增** | 3D 图表（header-only，L12 与 `chart` 同层，57 头）：**44 图种** = 点（scatter/trajectory/particle）、线（wire/tube）、面（surface/surface_param/terrain/mesh/band/waterfall/ribbon）、统计（bar/stem/box/violin/histogram3/error_bar/density3/hist_surface/polar3/tree_map3）、体（contour/iso_stack/isosurface_view/implicit/voxel_view/volume_view/slice_view/lic）、场（quiver/stream/glyph/hedgehog/vector_surface/stream_surface/ribbon_sankey）、视效（hlr/exploded/ghost/ghost_trail/compare3/annotation/compass）；**13 支撑件** = `zbuffer`（2×4 子像素、16.16 定点、16 位深度，严格 less）、`raster_target`（扫描线三角形 + run-length 子线段）、`depth_sort`（半透明保底）、`fog`/`axis`/`legend`/`label`/`billboard`/`camera_path`/`scene3d`/`clipbox`/`common`/`projector`。可见性以深度缓冲为主、画家算法为保底；`hlr` 默认关闭且带偏移 + 迟滞 k=2。唯一出口仍是 `scene::Scene` | 4D 等值面渲染与凸包/Delaunay 加速排入 2.0 |
| `chart/spatial4d` | 12 | **新增** | 4D 图表（header-only，L12）：`Projector4D`（**两阶段** Vec4→(4D 旋转+透视除 W)→Vec3→内层 `IProjector`（通常 `Projector3D`）→画布；另覆写 Vec3 入口转发内层，故也能插进 scatter3d/surface3d）、`wire4d`（线框/点云发射：边按两端平均深度着色 + 顶点方块，两端任一不可见整段丢弃）；`chart/spatial3d` 已抽 `IProjector` 投影缝（可选尾参 `const IProjector*`，nullptr = 按 opts 现算，既有调用零改动）。示例 `74_hypercube_4d`（16 顶点/32 边超立方体，XW+YZ 自转，braille + HeadlessSession 差分重绘 60 帧）、`75_gui_cjk_4d`（+TTF 中文标题 + SceneRenderer 3× 超采样 → PNG，两次运行 SHA256 一致）、Win32 `hypercube_4d_demo`（拖拽/滚轮/暂停交互 + `--png` 无头） | 24 图种 + 7 支撑件已全量落地（投影/切片/拓扑/体/组合/场/统计），深度缓冲按 w 分桶；4D 等值面渲染与凸包/Delaunay 空间加速排入 2.0 |
| `text_shaping` | 8 | **新增** | `ITextShaper` 契约 + `basic_shaper`（逐字形，UPEM 单位输出）+ `script_analyzer`（run 切分 / 基础方向 / Common 归属）+ `shape_pipeline`（`shape_run` / `shape_text` 归并、cluster 抬起、RTL 一级重排）+ `shape_cache`（LRU，字体 identity + 码点键）+ `shaper_registry` + `plugin/shaper_plugin` 动态库基座 | 无连写（阿拉伯文/印度语系）、无 CJK 直立变体、无 kerning；HarfBuzz 插件未落地 |
| `document` | 8 | 可用 | Document/Block/Span/TableModel IR | — |
| `graph` | 13 | 部分 | 节点/边/元数据/占用栅格/箭头/端口/标签避让/交叉计数（判定复用 `util/geom`）；布局（网格/分层/根树/力导向/**径向/圆周**——径向按子树扇区均分、半径按层递增，圆周按外接圆判据推半径保证不重叠；**`metro` 地铁 45°（链分解 + 之字 + 锚点候选对栅格路由）**/ **`cluster` 聚类** / **`kamada_kawai`（弹簧模型）**）；路由（直线/正交/**样条 `spline`**/**弧线 `arc`**/**`bundling` 边捆绑**/**`obstacle` 障碍避让**）；**形状八种**；图种（流程图/状态机图/思维导图/**组织架构图**/节点-连线/**`dag`（含环检测）**/**`dependency`**） | `sugiyama`（分层已覆盖其分层部分）；`18_uml_sequence` 示例（等序列渲染） |
| `interaction` | 15 | **可用** | 输入解析（ANSI/UTF-8/SGR 鼠标流式，未完成序列有 **256 KiB 缓冲上限**）、事件、命中测试（`HitIndex` 空间哈希索引，重复查询近似 O(1)，20k 区域实测 604×）、分发、焦点、**视口缩放/平移**（`Viewport`：锚点缩放 + 双向夹取；`PanGesture`：纯几何拖拽状态机）、**悬停读数层 `crosshair`**（横/纵准线 + 轴侧读数，默认只改样式保留数据字符）、**浮层 `tooltip`**（边框 + 自动翻边 + 宽字符按 2 列算 + 超长截断）；后两者的核心不变量都是**`clear()` 逐格逐属性精确还原**（覆盖层不得永久污染画布）；**`highlight`**（高亮放大：锚点居中、跨度 /magnify）、**`select`**（框选状态机 begin/update/end/cancel，矩形归一化 + payloads_inside 保序）、**`brush`**（半径吸附刷选，首次顺序去重）、**`legend_toggle`**（id→可见性，payload 0 永不生效，click_at 复用 topmost_hit）、**`immediate`**（Event 流→Viewport/BoxSelect 的路由粘合层）。各配单测；`examples/30` 锁图例语义；**阶段 10 增补**：`route`（`RouteNode` 捕获向下→目标→冒泡向上，两趟都走，只有捕获消费才终止分发）、`selection`（格矩形选区 + `CellBuffer` 文本提取 + `term::clipboard` OSC52 写出） | 序列图/表格的交互绑定（等渲染侧落地） |
| `backend` | 16 | 可用 | 三物种各至少一个后端：snapshot（ansi/text/html_pre/json）、vector（svg、**pdf（PDF 1.4：线/填充/文本/真彩；ArcOp 折线逼近；`text_outline` 可选把 TTF 字形转矢量路径做到自包含）**、**latex/tikz**）、structured（html/markdown） | `png_screenshot`；`pdf_backend` 的位图嵌入与多页未做 |
| `protocol` | 9 | 可用 | sixel（量化+调色板+RLE）、kitty（原始 RGBA+base64 分块）、**iterm2 内联（PNG+base64+OSC 1337）**、半块图像、降级选择（Kitty > Iterm2 > Sixel > HalfBlock > None）、环境探测（含 WezTerm/Konsole/iTerm 与手动覆盖） | — |
| `dsl` | 17 | **可用（14/14 文件齐备）** | 词法/框架：`lexer`（箭头感知切分 / UTF-8 标签 / 注释前缀可配 / 非法字节不阻塞游标）、`parser_base`（递归下降 + 首个诊断定位）、`ast`（+`to_graph` 唯一适配点）、`dsl_registry`（function-local static + 快照语义 + 幂等内置登记，登记 6 个图产出方言）。方言：`mermaid_flow`（8 形状 / 9 箭头 / 两种边标签 / 边链 / subgraph）、`mermaid_class`（类体成员 + 六种关系语义 + 多重度 + 构造型）、`mermaid_state`（`[*]` 起止 + 组合态 + note）、`mermaid_sequence`（**独立类型 `AstSequence`**：参与者 / 8 种消息 / note / 激活，刻意不进图模型）、`graphviz_dot`（rankdir / 属性按原文切片 / 并列节点集 / `{a b}->c` 展开）、`plantuml`（类体 + 五关系 + 多重度 + 宽松容错）、`d2`（`name: Type` 形状 / 连接 / 容器块 / `name.prop` 属性）、`table_markdown`（GFM 管道表格 + 转义竖线）、`csv_sniff`（引号字段跨行 / BOM / 七类列型推断）、**`css`（阶段 10：类型/`#id`/`.class`/伪类/后代选择器、`--var` 变量与 `$var` 展开、特异性 + 声明顺序；只解析文本，不牵扯 UI 树遍历）**。测试：`tests/unit/dsl/` 5 个文件、`tests/fixtures/` 4 份生成物、`fuzz_mermaid` + `fuzz_dsl_lexer`（`--self-test` 进 ctest）、`bench_mermaid_parse`（200/400/800/1600 节点四方言基线） | `table_markdown`/`csv_sniff` 的**渲染**侧（尚无表格图/表格后端）；DOT 的 HTML 标签与端口、PlantUML 的组件/活动图族、D2 的 SQL/markdown 嵌入块。注：`mermaid_sequence` 的渲染侧已由 `graph::render_uml_sequence` 接上（`examples/18`、`tc_seq_*`） |
| `widget` | 18 | **可用（6 头 / 3 实现）** | `widget`（布局 + 生命周期 + 事件注入）、`immediate_widget`（每帧重建的即时模式）、`reactive`（信号式，脏标记 + 重建）、主题三份（`theme_dark` / `theme_light` / `theme_mono`）；**阶段 10 增补 UI 运行时**：`progress_bar`/`sparkline`/`log_view`/`select`（无状态即时四件）、`markdown`（标题/列表/引用/代码块 + GFM 表格走 `dsl::parse_markdown_table`）、`screen`（`ScreenStack`/`Modal`/生命周期）、`toast`（通知浮层 + TTL）、`binding`（显式单向/双向绑定）、`data_table`（复用 `document::TableModel`）、`tree`（缩进树 + 路径命中）、`text_area`（多行码点编辑）、`style_sheet`（选择器 + 特异性层叠规则表，旧类名接口保留）、`grid_layout`（`fr` 列权重）；`Widget` 接入 `interaction::RouteNode` 并新增 `on_mount/on_unmount/on_resize` | GUI 平行栈的 `widget` 层由 GUI 自己重写（设计选择，见第六节） |
| `plugin` | 19 | **可用（4 头 / 4 实现）** | `plugin`（接口 + 生命周期）、`manifest`（元数据）、`loader`（静态插件引导 + `register_chart_plugin`）、`dynamic`（`DynamicLibrary::open` 真加载 `.dll`/`.so` + `read_manifest` 读入口点）；注册表为 function-local static + App 构造时冻结快照（见 `docs/design/registry.md`）。`examples/31` + `tests/unit/plugin/test_plugin.cpp` | 依赖解析 / 版本约束 / 热卸载；动态库路径只有单测，无独立跨进程示例 |
| `app` | 20 | **可用（7 头 / 7 实现）** | `app`（reactive 主循环）/ `immediate_app`（即时模式循环）、`loop`（事件循环）、`headless`（无 tty 可测）、`animation`（帧调度）、`post`（帧后处理）、`config`（运行期配置）；**阶段 10 增补**：`loop` 的 `add_interval`/`call_later`/`remove_timer`（注入时钟、无新线程）、`worker`（`std::jthread` + `PostQueue` 回投 UI 线程，状态/进度用 `Observable`）、`test_pilot`（`Pilot` 脚本化按键 + `await_idle()`）、`animate`（Loop 帧驱动属性动画）、`suspend`（`term/suspend.hpp`，`leave()`→外部命令→`enter()` RAII 恢复） | 平台原生循环（GUI 侧自写） |
| `gui` | 22 | **可用（3 头 / 3 实现）** | `font`（`FontBackend` 多态：ASCII 0x20..0x7E 走内置 5×7 点阵零成本契约；非 ASCII 码点惰性加载系统 TTF（`termchart::font::parse::TtfFont`；优先级 = 运行时 `set_font_file()` > 环境变量 `TERMCHART_GUI_FONT` > 平台候选清单，Windows 自动试 `msyh.ttc`/`simhei.ttf`），缺失/解析失败 fail-safe 退回点阵占位框；UTF-8/显示宽度口径）、`scene_renderer`（Scene → RGBA Bitmap：3× 超采样盒式 AA、线宽随 autofit 与 SVG 同构、文本下采样后直绘置顶、透明背景）、`hover_chart`（悬停层：`chart::HitRegion` + `interaction::topmost_hit` 命中 → 浮层翻译成 RectOp/TextOp 叠进 Scene 副本 → 重放；渲染器零改动。`examples/55` 出底图、`examples/58` 出悬停帧） | 文本已支持系统 TTF（CJK 经 `examples/73_gui_cjk` / `75_gui_cjk_4d` 验证上屏）；真实窗口/鼠标事件循环在平行栈 `termchart_gui` 已落地（`Win32Backend` / `QtBackend` / `TkBackend` 均为完整实现，默认 OFF 仅因依赖外部运行时）；**Python 桥（`bindings/python`，pybind11）接受 numpy/pandas 零拷贝输入并暴露 `to_rgba/to_rgb/to_png_bytes` 像素接口**，给 Tkinter/PIL/Qt 嵌图用 |
| `termchart_gui` | — | **平行栈已落地（见 `include/termchart_gui/`）** | 自写 `layout`/`widget_tree`/`native_loop`/`backend_tk`/`render::style_map`；呈现侧复用主库 `gui/font` + `gui/scene_renderer` + `gui/hover_chart`。**六套后端并列**：无头 `HeadlessBackend`（测试/PNG）、终端 `TuiBackend`（halfblock 真彩上屏）、原生 `Win32Backend`（`plugins/gui_win32`）、原生 `QtBackend`（`plugins/gui_qt`，Qt5/Qt6 Widgets + AUTOMOC + photo 可移植事件，已接 Take 2 句柄注入 + `show_bitmap`）、`TkBackend`（`plugins/gui_tk`，Tcl/Tk C API + `Tk_PhotoPutBlock` 贴图 + Tcl 层 bindings）已落地但本机无 Tcl/Tk 未编译验证；`X11Backend`（`gui_x11`，XPutImage + 位深打包）/ `CocoaBackend`（`gui_cocoa`，CGImage，按 isFlipped 翻 Y）/ `JniBackend`（`gui_jni`，jintArray ARGB 表面）三套 Take 2 后端由顶层按平台/依赖自动纳入 | Qt 后端已于 2026-11-07 在 Qt 6.8.3（`mingw_64` 动态构建）真编译 + `--smoke` 冒烟通过（355 TU，`qt_demo.exe` 依赖 `Qt6Core/Gui/Widgets.dll`——动态链接，非静态，LGPLv3 §4 合规）；Tk 后端仍未在本机编译（无 Tcl/Tk）。两者均 fail-loud（配置期找不到依赖即报错），Qt 侧另加静态链接拦截 |

## 二、三物种导出能力

| 物种 | 输入 | 后端 | 输出 |
| --- | --- | --- | --- |
| snapshot | `CellBuffer` | `ansi` / `text` / `html_pre` / `json` | 字节流（ANSI 含 SGR，复用 `render/sgr` 唯一生成点） |
| vector | `scene::Scene` | `svg` | `<svg>`（路径/圆弧/文本/图片占位） |
| structured | `document::Document` | `html` / `markdown` | 完整 HTML 文档 / Markdown |

> 后端不做跨渲染模型转换：输入是哪一种物种，就在类型上钉死（见各 `backend/*/backend.hpp`）。

## 三、示例索引（88 个源，规格示例 01–59 齐备，全部在 ctest 里冒烟）

| 示例 | 路径 | 渲染方式 | 备注 |
| --- | --- | --- | --- |
| `01_hello_color` | 终端 | `render` + SGR | 颜色握手 |
| `02_sine_wave` | 终端 | 直连 `raster`（盲文/密度） | 子像素正弦波 |
| `03_function_plot` / `03_line_chart` | 终端 | `canvas` + 显式字符 + `raster` 直连 | 带坐标轴的折线 |
| `04_bar_chart` / `04_heatmap` | 终端 | 同上 | 柱状 / 热力 |
| `05_showcase` | 终端 | 直连 `raster`（盲文 + 半块双面板） | 真彩旗舰展示 |
| `06_dashboard` | 终端 | 直连 `canvas` + `raster` | 仪表盘拼版 |
| `07_fractal` | 终端 | 直连 `raster` + `colormap` | Mandelbrot 分形；`--depth` / `--raster` 可产出降级对比 |
| `08_fractal_levels` | 终端 | 同上 | 2×2 四连拍：真彩 / 256 / 16 / ASCII 同屏 |
| `14_flowchart` | 终端 | `graph/diagrams` → `canvas` | 分层布局 + 正交路由 |
| `15_state_machine` | 终端 | 同上 + 转移标签 | 起止标记 |
| `16_mindmap` | 终端 | 树布局 + 扇形连线 | 分支两侧分列 |
| `17_uml_class` | 终端 | `graph` 模型 + 分层布局 + **自绘三栏类框** | UML 类图：`◁` 空心三角泛化箭头 + 总线接点收口（不吃 diagrams 骨架，因为框内要放三栏内容） |
| `20_force_graph` | 终端 | 力导向 + 节点-连线视图 | 性能见 `bench_force` |
| `19_metro_map` | 终端 | `graph/route/junction` + `layout::place_labels` | 示意式线路图（环线 + 横线 + 竖线 + 2:1 斜线，13 站 9 换乘）：交汇口用**公共规则**、站名批量交给**公共避让**；标题统计与正文同源计算（不硬编码） |
| `21_hover_tooltip` | 终端 | `interaction::Tooltip` + `Crosshair` | 悬停读数：准线（背景高亮、保留数据字符）+ 浮层（自动翻边、宽字符按 2 列、超长截断）；**末尾自带对照帧**——`clear()` 后与"从未悬停"逐格一致，不一致即退出码 1 |
| `22_zoom_pan` | 终端 | `interaction::Viewport` + `PanGesture` | 滚轮缩放（锚点不动）+ 拖拽平移（内容跟随指针、贴边夹取）；**脚本/交互两模式共用同一条事件链**，故能进 ctest 冒烟 |
| `32_quick_text` | 终端 | `api/quick` | 零配置文本输出 |
| `34_export_svg` | 文件 | `scene::Scene` → `vector/svg` | 同一份 Scene 亦可用 `render_scene` 出终端图 |
| `35_export_html` | 文件 | `document` → `structured/html` | |
| `36_export_json` | 文件 | `CellBuffer` → `snapshot/json` | 逐格 cp/颜色/属性 |
| `38_image_sixel` | 终端 | `protocol`（kitty / iterm2 / sixel / 半块自动降级） | 本机无图像协议时输出提示；`TERMCHART_ITERM2=1` 可强制走 iTerm2 内联 |
| `40_advanced_master` | 终端 | `canvas` + `raster` + `colormap` | 旗舰展示：盲文折线 / Turbo 渐变柱 / 真彩热力图同屏（并行会话新增） |
| `67_world_map` | 终端/PNG | `chart/geo::GeoMap` | 世界地图：4 投影盲文·象限·半块 + 分级着色，支持 `--png`/`--sixel`/`--list` |
| `68_cn_province` | 终端/PNG | `chart/geo::GeoMap` | 中国省级地图（墨卡托），分级填色 + 色标 |
| `69_city_plot` | 终端/PNG | `chart/geo::GeoMap` + 叠加层 | 主要城市人口气泡图（底图 + 气泡层，大小/颜色由人口决定） |
| `70_export_pdf` | 文件 | `backend`（PDF 后端） | PDF 矢量导出（与 SVG/HTML/JSON 同构，走 Document IR） |
| `71_fetch_stb` | 网络 | `network`（HTTP/1.1 + schannel） | 用库自带 net 后端拉取 vendored stb 头到 `third_party/stb/`；默认离线，`--fetch` 才联网 |
| `72_3d` | 终端 | `chart/spatial3d` → `scene` → `render_scene` | 3D 曲面/散点：z=f(x,y) 投影成 `Scene`，走 braille/halfblock 出图，深度着色 |
| `74_hypercube_4d` | 终端 | `math/spatial4d` + `chart/spatial4d` → `scene` → `render_scene` + `app::HeadlessSession` | 4D 超立方体：16 顶点/32 边，XW+YZ 两平面自转，两阶段投影，差分重绘 60 帧（帧角=帧号×定步长；stdout tty 门控节流） |
| `75_gui_cjk_4d` | PNG | `chart/spatial4d` + `gui/font`（TTF）+ `gui::SceneRenderer` | 4D 缝合怪：超立方体固定帧角 + 中文标题/注脚（系统 TTF）+ 3× 超采样 → PNG；两次运行 SHA256 一致；标题带 ink 656px（真字形量级） |
| `76_csv_to_chart` | 终端 | `io/csv` + `data` + `math/stats` + braille 光栅 | 数据管线端到端：CSV（含 NA）→ LinearInterp → EMA(5) → 双曲线 + 尾部统计行（mean/pearson），确定性 |
| `77_chart_animation` | 终端 | `chart` 按名动画表 | 折线扫入 / 柱生长；`AnimationTrack{duration,delay,easing}`，未 `tick` 一律 1.0（静态路径零影响） |
| `78_chart_scene` | 终端 + 文件 | `chart::to_scene` → `scene` → `render_scene` / `vector/svg` | 一份 Scene 三个消费者：终端盲文图、`<path>/<rect>/<text>` SVG、`GroupOp` 成组命中 |

**重要澄清（避免再踩 R12 的坑）**：`chart`/`graph`/`layout` 这些"高级 API"示例
**本来就直连 `canvas.draw_line`/`draw_text` + 显式字符**，因此历史上从未出现 `*` 占位
（实测占位计数为 0）。R12 的真实影响面是**同一份 `scene::Scene` 在终端侧能否出真图**
——该缝已收口：`render_scene` 的描边走 braille 2×4 子像素、填充走 halfblock 1×2 实心
（golden `scene_raster/basic.txt` 锁外观）。

**图表 → 真实 Scene（2026-10-25 新增）**：上面那条"从不经过 Scene"只在
`draw()` 路径上成立；现在 `chart::Chart::to_scene(width,height)` 提供了第二条通路，
它产出的是**几何指令流**，不是把 Canvas 逐格抄成 `TextOp`：

| 层 | 能力 | 说明 |
| --- | --- | --- |
| `layout::Sink` | 布局落笔口（`put`/`text`/`line`） | 轴/网格/标题/图例的**布局决策只有一份**；`CanvasSink` 落到字符格、`SceneSink` 落到 Scene。两份实现分叉的隐患被结构性消除 |
| `chart::SceneSink` | Sink → Scene 翻译 | 轴向实线/虚线 → `─│┄┆` 的 TextOp（盲文光栅会把 `│` 画成 `⣿`、`─` 画成 `⠛`，反而更糊）；**非轴向几何 → StrokeOp + MoveTo/LineTo** |
| `scene::GroupOp` | 分组指令（variant 末尾，index 8） | 每条系列 begin/end 成对、可嵌套；访问者默认空实现，SVG/PDF/ScenePainter 零改动即可忽略 |
| `chart::LineChart` | `to_scene` | 折线 = 矢量描边；部分段（动画揭开）按数据坐标插值后 `LineTo`；标记点保留 `●` TextOp |
| `chart::BarChart` | `to_scene` | 柱 = `FillOp + RectOp`（半块实心光栅），不是 `█` 逐格 |
| `api::chart_to_scene` | `Result<scene::Scene>` | 显式要 Scene：未迁移图种返回 `Unsupported`，**不静默给假几何** |
| `api::chart_to_svg` | `Result<std::string>` | 同一份 Scene → `<path>`/`<rect>`/`<text>`；字号默认 1.0（场景单位就是字符格） |

示例 `78_chart_scene`：一份 Scene 三个消费者（终端 `render_scene`、SVG、按组命中）。
其余图种仍只有 `draw()`，`to_scene` 默认返回 `false`（`api` 层表现为 `Unsupported`）。

## 四、性能基线（`bench/`，零外部依赖）

```bash
build/ninja/bench/bench_sugiyama          # 分层布局扩展性
build/ninja/bench/bench_force             # 力导向收敛
build/ninja/bench/bench_<name> --quick    # ctest 冒烟档
```

| bench | 规模 | 中位耗时 | 结论 |
| --- | --- | --- | --- |
| `layout_layered` | 64 节点 / 105 边 | 120 µs | 64→1024 节点耗时 ×18 ≈ 线性，符合 O(V+E) |
| `layout_layered` | 1024 节点 / 1953 边 | 2210 µs | 无平方级行为 |
| `layout_force` | 20 节点 / 200 迭代 | 2.6 ms | 20→160 节点耗时 ×56 ≈ 平方，符合每轮 O(V²) 斥力 |
| `layout_force` | 160 节点 / 200 迭代 | 146 ms | **已知性能边界**：大图需 Barnes-Hut 近似或降低迭代数 |
| `mermaid_parse` | 200 / 400 / 800 / 1600 节点，四方言 | — | 方言解析扩展性基线；`--quick` 进 ctest |

## 五、规格差距总览（由代码清点得出，非估计）

- 按 `structure.md` 的具名文件表核对（2026-12-13 重数）：`include/termchart/` 现有 **760 头**，
  `src/` **445 个 `.cpp`**（另有并列 `termchart_gui` 37 头，`include/termchart/gui/` 4 头复用核心）。
  规格具名头文件约 336–338 个，**经 `math/spatial3d`/`math/spatial4d`/`chart/spatial3d`/`chart/spatial4d`/`network`/`math`/`io`/`data`/
  `autoviz`/`media`/`font`/`text_shaping` 扩展后已远超规格（760 > 338），缺口由负转正**；
  `dsl/ widget/ plugin/ app/` 四个目录**均已落地**（此前为零代码），`termchart_gui/` 属于 GUI 平行栈
  （见第六节；原生事件循环在 `plugins/gui_*`）。
- `examples/`：规格 60 个，实存 **88 个源**（规格编号示例 01–59 全部齐备；
  `03_function_plot`、`04_heatmap`、`05_showcase`、`06_dashboard`、`07_fractal`、
  `08_fractal_levels`、`40_advanced_master`、`71_fetch_stb`、`72_3d` 等为规格外补充，
  部分来自并行会话）。
- `bench/` **5 条基线**（`bench_sugiyama` / `bench_force` / `bench_mermaid_parse` / `bench_render` / `bench_svg_backend`），
  零外部依赖、`--quick` 进 ctest 冒烟。
- `tests/fuzz/` **8 个目标**，`--self-test` 已进 ctest（`ctest --preset fuzz`），
  跑过 6×20000 组随机输入无崩溃；语料 24 条共享 + PNG 专项 6 条。
- `tests/fixtures/`：夹具即生成物。**7 份规格夹具已全部补齐**——
  `gen_dsl_samples.py` 产 4 份（mermaid / dot / plantuml / csv），
  `gen_fixtures.py` 产 3 份（`sample_data.hpp` / `sample_graph.hpp` / `sample_grapheme.txt`），
  两者都进 `check_generated`；消费方 `tests/unit/test_fixtures.cpp` 守夹具自身不变量。
- `TODO` / `FIXME` 在 `include/`、`src/`、`examples/`、`tests/` 内为 **0**；占位类关键词命中 24 处，
  其中**真实缺口 2 处**（`scene_renderer` 的 `ImageOp`（Scene 里没有像素源）、
  `layout/internal.hpp` 的占位线格字符），其余为文档化阶段占位或正常渲染逻辑。
  `image/{png,png_encode,decoder}` 与 `protocol/iterm2_inline` 曾在此清单里，现已实现：
  PNG 编码器用 Python 参考 zlib 校验过输出，解码器用 `tools/gen_png_samples.py` 造的
  12 个样本（滤波 1–4、动态 Huffman、调色板 4/8 位、16 位灰度、坏 CRC、Adam7）交叉验证；
  **BMP 解码器（原生零依赖）本会话落地**；**GIF 编码器（原生零依赖，median-cut+LZW）本会话落地**；
  `JPEG/WebP` 经 vendored `stb_image`（可选，`TERMCHART_ENABLE_STB_IMAGE`，默认 OFF、缺失即 `Unsupported`）
  补齐（仅*解码*；*编码* 侧 JPEG baseline / GIF / MP4-H.264/H.265 已原生零依赖）。
- 单头发布**已建立**：`single_include/termchart.hpp` 由 `tools/gen_single_header.py` 生成
  （进 `check_generated`），示例 `examples/42_single_header` 在 ctest 里冒烟。
- **平台现实（不是代码问题）**：本机 MinGW-w64 GCC 15.2 **不带 `libasan` / `libubsan` / `libtsan`**，
  故 ASan/UBSan/TSan **无法在 Windows 上跑**；覆盖率可跑，但 gcov 运行时写不进含非 ASCII
  字符的路径，需 `GCOV_PREFIX` 指向 ASCII 目录（实测 382 份 `.gcda` 正常产出）。
  ASan / TSan / coverage 三项已进 `.github/workflows/ci.yml` 的 ubuntu 作业。

---

## 六、GUI 接入基础（层号 0–4）

`structure.md` 第二十八节定死了 GUI 栈的复用边界：GUI 复用 **`scene` 及以下**
（`layout / widget / interaction / app` 在 GUI 下**重写**，这是设计选择、不是待解耦项）。
按 `cmake/TermchartModules.cmake` 的权威层号，这条边界就是 **L0–L4**：
`core(0) util(1) color(2) scale(3) scene(4)` —— 注意 `structure.md` 正文里写的
"scene（L2）"是**章节号**而不是层号（该文档每个模块的小节标题用的是章节序号），
真正的层号只在 `TermchartModules.cmake` 里定义，`check_layers.py` 按它校验。
本仓在这一边界内的准备情况：

| GUI 需要的能力 | 本仓提供 | 位置 |
| --- | --- | --- |
| 矢量绘制 IR（GUI 侧的 `scene_renderer` 消费它） | `Scene` / 命令变体 / `SceneBuilder` / 访问者 | `scene/`（L4） |
| 知道"这份 Scene 多大"（决定画布与无效区） | `scene_bounds()`（线段取端点、圆弧取圆心±半径方框、文本按显示宽度、不计描边宽度） | `scene/bounds.hpp` |
| `core::Style` → GUI 样式（前景/背景真彩、背景是否透明） | `resolve_style()` / `resolve_color()`（**先按 ColorDepth 量化再取色**，保证 GUI 与终端观色一致；`None` 用默认色而非黑） | `color/resolve.hpp`（L2） |
| 位图显示、缩放、拼版、叠加 | `Bitmap`：`fill_rect` / `blit_over`（source-over）/ `scaled_to`（最近邻）/ `with_alpha` / `without_alpha` | `core/bitmap.hpp`（L0，header-only；`media/image/bitmap.hpp` 是转发头 + 别名） |
| 图片与连续量的互转（GUI 的图片控件 ↔ 终端的盲文/密度预览） | `luminance_field()`（Rec.601，alpha 乘进去）/ `field_to_bitmap()`（阈值双色，可选 alpha 取自场值） | `media/image/convert.hpp`（L5，header-only） |
| 平滑/网格化渲染（同一份标量场，换光栅器就是换分辨率） | `Rasterizer` 接口 + 五种实现 + `RasterRegistry`（可注册自定义光栅器） | `raster/`（L6） |
| 坐标类型、几何、计时、调度、取消 | `Point`/`Rect`/`Rgb`/`Style`、`util/geom`、`util/timer`、`util/scheduler`、`util/task` | `core/`、`util/` |

**已落地（2026-10-14）**：渲染核心改在 `include/termchart/gui/`（层 22）先期开工——`gui/font` 与 `gui/scene_renderer`（复用 `scene::StatefulVisitor` 时序），`examples/55_gui_scene_png` 全链路出图；上表共享面（scene 时序 / resolve / bounds / Bitmap / convert / raster）已接线。

**已落地（2026-11-13 复核，替代「仍待开工」旧结论）**：`include/termchart_gui/` 现 **36 头**，
`layout` / `widget_tree` / `native_loop` / `render::style_map` / `backend_tk`（无头 + TUI）齐备；
规格里列的 `render/scene_renderer` 复用主库 `gui/scene_renderer`，未另造一份。
**真原生窗口后端在 `plugins/gui_*`**（Win32 / Tk / Qt / X11 / Cocoa / JNI 六套完整实现，
默认 OFF 仅因外部运行时依赖），这是设计边界而非缺口。唯一遗留：`gui_cocoa` 尚缺 macOS CI
真编译（见 `docs/reference/backlog.md`）。

> 提醒：GUI 侧不要把终端路径的 `cell`/`SGR` 概念带进去。终端字符格是"低分辨率 +
> 颜色对"的表示法，GUI 的原子是**像素矩形 + 真彩色**；两者共用的应该是 `Scene`
> 与 `Style` 这类语义类型，而不是 `CellBuffer`。需要位图时用 `color::resolve` +
> `termchart::media::image::convert` 这条链，而不是去解析 ANSI 序列。
