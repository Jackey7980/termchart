# 质量收口清单（ROADMAP 子文档）

> 本文件是 `ROADMAP.md` 的「质量收口」子文档，索引见 ROADMAP 顶部 CHANGELOG（2026-10-13 一行）。
> 基于 2026-10-12 质量体检（架构 9/10、实现 9/10、API 美感 8/10、文档 8/10、测试 8/10、开发者体验 6/10）。
> 范围：抽样体检（审了 39 个公共头 + 25 个实现文件 + 对照 `capability_matrix.md`/`ROADMAP.md`/`docs/development.md`），非逐文件签字。
> 勾选规则同 `ROADMAP.md`：代码落地 + 测试通过 + 相关校验脚本通过，才打 `[x]`。

---

## P0 — 文档与真值同步（零代码风险，先做）

文档数字已严重脱节，等于"质量达标"的自我声明失真。文件自身要求"改动后重跑命令再更新"，但没执行。

- [x] **刷新 `capability_matrix.md` 测试数字**（2026-10-13 首刷，2026-12-12 按源树 + 全量实跑再同步）：
  开篇数字口径改为 **563 头 / 443 实现（src cpp）/ 88 示例 / 232 测试源**、`ctest` **97 项全通过**
  （5 套件 + 88 示例 + 3 个 bench quick + 1 个 AV1 外部解码器对拍），doctest **1691 用例 / 439736 断言全通过**、golden 14 份、
  `check_all` **602 头**独立编译（含并列 `include/termchart_gui/` 37 头；另 `include/termchart/gui/` 4 头复用核心）；
  第五节"规格差距"按同一口径重写。历史值（416/369/87/204、ctest 95、1494 用例）不再引用。
- [x] **`ROADMAP.md`「一、项目现状」同步**（2026-10-13）：`dsl` / `widget` / `plugin` / `app`
  已从"零代码空洞"改为"已落地"；并在该文件里显式标注「一、项目现状」小节曾停留在
  2026-10-11 口径。
- [x] **`capability_matrix.md` 模块表**（2026-10-13）：`widget` / `plugin` / `app` 三行由
  "**空** / 零代码"改为真实文件数与能力描述。

---

## 组件层填实开销（2026-12-19 实测）

741 个生成组件从空壳填成语义真身（IR 身份 / 结构指纹 / 端口能力位与生命周期），
**只到语义层，不是像素层**：落笔仍由 `backend/adapter/*` 负责，容器节点的 `Text`
孩子只是结构占位。边界详见 `docs/reference/contract_cards.md`「填实层级」节。

- 公开头总体积：4,034,938 → 4,648,095 B（**+598.8 KiB / +15.2%**），头数不变（1,555）。
- 单头 `single_include/termchart.hpp`：3,721,602 → 4,329,534 B（**+593.7 KiB / +16.3%**）。
- 单头语法编译（同机 5 次中位数）：8.77 s → 14.91 s（**1.70×**）。
- 全量 `termchart_tests` 重建（`-j 8`，同机）：387.7 s → 460.8 s（**+19% / +73 s**）。

增量构建不受影响（填实改变的是生成头，只触发一次全量）；上述数字是干净重建的上限。

---

## P1 — API 一致性（破坏性，需先拍板方向）

影响所有调用方与示例，改名前先确认方向。

- [x] **统一 chart 数据灌入动词**（2026-10-13，**兼容式**）：确立并写进代码注释的口径是
  **`add_*` = 追加、`set_*` = 替换**（二者语义不同，不该合成一个动词）。给只有 `add_*` 的
  `line` / `scatter` / `streamgraph` 补上 `set_series()` + `series()`；`set_data` / `set_series` /
  `set_points` / `set_stages` 属替换语义，保持不变。
- [x] **顶层配置类 `Opts` → `*Options` 对齐**（2026-10-13）：`api::Opts` 改名 **`ApiOptions`**
  （与全库 `XxxOptions` 一致），`using Opts = ApiOptions;` 保留为兼容别名，`fwd.hpp` 同步。
- [x] **`Renderer` 不可移动**（2026-10-13）：改为 `std::unique_ptr<Impl>` + 移动构造/移动赋值
  （定义在 `.cpp`，那里 `Impl` 才完整）；移出后对象只剩"可析构 / 可重赋值"，各入口加了断言。
- [x] **公共入口 `TERMCHART_API` 标记（2026-11-13 结案；方向与旧描述不同）**：
  真问题不是「该标没标」，而是 **shared 构建从未跑过**，一开就暴露两类硬错误：
  ① 头文件内联定义（类内 `{ return ...; }` 访问器、`inline` 自由函数、`= default`
  构造）标了 `TERMCHART_API` ⇒ MinGW 报 "definition is marked dllimport"，共修 15 处，
  纪律写进 `export.hpp` 顶部；② Windows DLL 只导出显式 dllexport 的符号，大量定义在
  `.cpp` 的公共声明没标记 ⇒ 链接期上百个 `undefined reference`。
  「给上百个声明逐个补标记」既无法靠类型系统验证，又会把内部实现误当 ABI 承诺，
  故**不采用**；改由 CMake 在 `TERMCHART_BUILD_SHARED AND WIN32` 下加
  `-Wl,--export-all-symbols` 导出全库符号，`TERMCHART_API` 只保留「显式 ABI 承诺」语义。
  **连带修掉一个真 bug**：`proxy_sys_posix.cpp` 缺 `#if !defined(_WIN32)` 保护，
  `read_system` 与 `proxy_sys_win32.cpp` 重复定义（shared 直接链接失败；静态构建更危险，
  可能静默取到 POSIX「恒返回 None」实现，令 Windows 注册表代理探测失效）。
  shared 构建 + 全量 doctest 实测通过，并接入 CI 做回归。
- [x] **chart 默认配色统一**（2026-10-13）：抽出 `chart::default_color(DefaultColor::*)`
  （放在 `chart/series.hpp`，因为 `chart.hpp` 反向 include 它），把 93 个文件里的
  `Color::ansi16(7/2/1/4/8/6/3)` 全部替换为命名枚举。**色号逐字未变**，只是从散落的魔数
  变成一个真源；将来换 palette 只改一处。
- [x] **`FunnelOptions` 封装破裂**（2026-10-13）：`FunnelChart` 改为
  `set_options()` / `options()`，裸公有成员收回 `private`（全仓无调用点依赖旧写法）。
- [x] **`Graph` 增操作返回类型（2026-11-13 结案：判定刻意不对称，不做破坏性统一）**：
  `find_edge` 此前已补齐（边可按端点找回）。复核结论：`add_node` 返回 `Node&`（不会失败）
  与 `add_edge` 返回 `Edge*`（端点不存在 = nullptr）承载**不同语义**，统一成引用会丢掉
  失败通道，统一成 Id 要改 195 处调用点且零功能收益；与本文「`Opts` 访问器返回类型
  不对称是刻意的」是同一判据。故不改 API，改为把约定写进 `graph.hpp` 顶部：
  「返回值仅供即时使用，长期持有统一走 `find(NodeId)` / `find_edge(from, to)`」，
  并补回归用例 `graph: 增操作返回类型刻意不对称，长期持有统一走 find`
  锁住失败语义与容器重排后的找回。
- [x] **`parse_mermaid` 出参风格**（2026-10-13 复核）：四个方言入口
  （`parse_mermaid` / `parse_flowchart` / `parse_class_diagram` / `parse_state_diagram` /
  `parse_sequence`）**一律 `Result<T>` 返回值 + 可选 `ParseDiagnostic*`**，风格本就统一，
  无需改动（该条基于过期快照）。
- [x] **`Opts` 访问器返回类型不对称**（2026-10-13 复核）：`width()`/`height()`/`color_depth()`
  都是 `std::optional<>`（"未设置"），`unicode()`/`newline()`/`reset_at_end()` 是裸 `bool`
  （有默认值的开关）。**这是刻意的**：optional 表达"未设置 → 由库决定"，布尔表达
  "有默认值的开关"——两类语义不同，强行统一反而丢信息。已在 `api/opts.hpp` 顶部写明该约定。

---

## P2 — 开发者体验（最大短板，最好修）

- [x] **补"一行出图"入口**（2026-10-13）：新增 `api/chart.hpp` + `src/api/chart.cpp`
  —— `api::render_chart(Chart&, Opts) -> Result<std::string>` 与
  `api::print_chart(Chart&, Opts) -> Status`，把 `Canvas → DrawContext → draw → render_full`
  四步样板收成一次调用。尺寸规则刻板（显式给，或默认 80×24；显式 0 是
  `InvalidArgument`），**不自动探测终端**，保证 CI 与真终端产出一致。
  用例见 `tests/unit/api/test_api.cpp` 的两个新 TEST_CASE。
- [x] **写 Quick Start 文档**（2026-10-13）：`docs/guide/quickstart_30s.md` 补上
  "3.5 一行出图（给图表）" 段与速查表新行；`mkdocs.yml` 的 nav 此前**只挂了 5 个参考页、
  整个 `docs/guide/` 都不可达**，现已补齐全部指南页与"扩展点"子节。

---

## P3 — 现代 C++ 人体工学毛刺（非缺陷，加分项）

- [x] **`render/renderer.cpp`**（2026-10-13）：`make_unique<Impl>` + `std::unique_ptr<Impl>`，
  析构 `= default`（定义在 `.cpp`），并补移动构造/移动赋值（见 P1 同条）。
- [x] **`core/buffer.cpp`**（2026-10-13）：`at()` 加 `TERMCHART_DEBUG_ASSERT_MSG`（Release 零开销），
  并新增 `Cell* try_at()` / `const Cell* try_at()` 供"可失败的取值"使用
  （`TERMCHART_DEBUG_ASSERT_MSG` 亦为本次新增，与既有的 `ASSERT_MSG` / `DEBUG_ASSERT` 配齐）。
- [x] **`dsl/*` 多处 `const_cast`**（2026-10-13）：给 `AstGraph::find_node` 与
  `AstSequence::find_participant` 补**非 const 重载**（const 版本复用它），
  8 处调用点的 `const_cast` 全部去掉，`const_cast` 只留在实现内 2 处。
- [x] **`color/colormap.cpp`**（2026-10-13）：`StopCache` 改成 **append-only 的
  `shared_ptr<const vector<Rgb>>` 缓存**，key = `(kind, count)`——map rehash 只搬 shared_ptr，
  指向的向量地址终身不变，已发布的 span 不再悬垂；`sample()` 在 `kFits[...]` 前加了
  枚举范围校验（枚举是 `uint8_t`，调用方可 static_cast 出任意值）。
- [x] **`canvas/path.cpp` / `core/buffer.cpp`**（2026-10-13）：`Canvas::put` 与
  `CellBuffer::set_sides` 改为**返回 `bool`**（是否落格 / 是否写入），`path::stroke` 顺势用
  `put` 的返回值记账，不再自己重判一遍边界。
- [x] **`graph/layout/metro.cpp`**（2026-10-13）：`static_cast<int>(steps)` 前加
  `TERMCHART_ASSERT_MSG(steps <= INT_MAX)`，把"碰巧不溢出"变成显式契约。

---

## P4 — 算法局限与测试契约

- [x] **`obstacle` 横挡绕障真缺陷（非 best-effort）**：已修（2026-10-13）——`route_avoiding` 对撞占用的折线改用 WireGrid 上的确定性 BFS 重找正交绕行路径并回写 `Edge::set_route`（栅格超 4M 格或物理无路时维持 best-effort 兜底）。回归测试：`tests/unit/graph/test_graph_route_obstacle_fix.cpp`（3 用例，绕行段不穿障碍）。已知残留：锚点四周全被占用的病态几何仍走直线兜底。
- [x] **`metro` 直线兜底不穿框**（2026-10-13）：路由新增第 3.5 步 **Z 形绕行**（轴对齐三段，
  候选行/列 = 两端点与中点的 ±1..max_detour，确定性枚举，不做随机/A*），把跨链边
  从"直线兜底"里救回来；并新增 `graph/route_metro: 跨链边靠 Z 形绕行避开节点框`——
  对**跨链边**也断言"中间格不落在任何节点框内"（此前严格断言只覆盖链相邻边）。
  已知残留：锚点四周全被占满的病态几何仍走直线兜底，已在 `metro.cpp` 头部注明。
- [x] **`dsl/d2.cpp:313-316`**（2026-10-13）：超限后 `report(OutOfRange)` 并返回一个
  **不进 `ast_.nodes` 的"黑洞"节点**，不再 `ensure_node()`（`mermaid_sequence` 的
  `ensure_participant` 同病同改）。

---

## P5 — `chart/geo` 地图与地图数据链（2026-10-18 新登记）

> 触发点：67/68/69 三个示例从"文本格 + `?`"改为真 GeoJSON 栅格化时，暴露出"能出图但契约不严"的一批问题。
> 逐条总览在 `docs/reference/backlog.md` 第六节，这里只记质量证据与改法。

- [x] **数据生成器没有回归测试**（最高优先）：`tools/topojson_to_geojson.py::stitch_arc` 曾同时错两处——
  实证（2026-11-10）：`tools/tests/test_topojson_stitch.py` 3 用例全过（含负索引反向弧、
  端到端夹具坐标范围），且 `.github/workflows/ci.yml` 的 guardrails 已调用该脚本。
  负索引用 `arcs[idx]`（Python 从尾部取数）、反向弧在差分解码**前** `reverse`（增量被当绝对值累加），
  产物是合法 JSON、坐标却在 `[-218°, -119°]`。这类错误**不会抛异常**，只能靠"形状像不像地球"发现。
  改法：`tests/` 下加最小 TopoJSON 夹具（含 1 条 `~idx` 反向弧）+ 用例，断言"feature 数不变、环闭合、
  坐标在 ±180/±90 内"；验收＝改回 `idx` 立即变红。
- [x] **公共 Options 里不能有死字段**：`show_graticule`（零消费者）、`width` / `height`（从未被读）写在
  实证（2026-11-10）：`include/termchart/chart/geo/geo_map.hpp` 已明确注释旧的
  `width`/`height`/`show_graticule` 死字段已移除，公共 Options 不再含这些字段。
  `geo_map.hpp` 公共头里，用户设了毫无反应，类型系统也拦不住。建议加一条
  `tools/check_options.py`（扫 `include/**/*options*.hpp` / `*Options` 结构的字段名，检查是否在 `src/`
  出现），把"设了没用"变成 CI 可见。
- [x] **`bins` 语义在两条出口下不一致**：`draw()` 按级量化、`rasterize()` / `render_bitmap()` 连续映射，
  实证（2026-11-10）：`src/chart/geo/geo_map.cpp` 已抽出 `geo_bin_of` / `geo_bin_center`
  单一真源，`draw` / `rasterize` / `render_bitmap` / 图例共用同一分级色。
  同一份数据换出口颜色就变。改法：抽出 `quantize(value, min, max, bins)` 三处共用。
- [x] **`feature_names()` 输出去重**（2026-10-18）：MultiPolygon 拆成多个 entry，`--list` 原样输出成
  `Tianjin / Tianjin / Hebei ×4`（63 行）。已按首次出现顺序去重（35 行），用例
  `geo_map::feature_names dedups MultiPolygon pieces`。**已知残留**：同名不同 feature 会被合并。
- [x] **`render_bitmap` 的 `int → uint8_t` 窄化**（2026-10-18）：`over()` 的通道参数改 `std::uint8_t`，
  GCC `-Wconversion` 在该文件清零。

---

## 收口待办（与体检无关，pending）

- [x] **`route_metro` 严格测试与 `metro.cpp` 锚点候选对修复**（2026-10-13）：二者已在工作区
  共存且 `ctest` 全绿（含本次新增的跨链边严格断言），不再有"分开提交会变红"的耦合风险。
- [x] **清理 `tests/unit/graph/_dbg_metro.cpp`**（2026-10-13 复核）：该文件已不在工作区
  （此前已删），`tests/unit/graph/` 下无 `_dbg_*` 残留。

---

### 建议执行顺序
1. **P0**（刷新文档数字，零风险，立刻做）
2. **P2 的"一行出图入口"**（最容易显著提升"好用"）
3. **P1**（接口统一需先拍板方向，影响面大）
4. **P3 / P4**（加分项与算法增强，按精力排）
5. **P5**（geo 地图：先清"死字段 + topojson 回归 + bins 不一致"三条会静默出错的，再谈图例与 hit_region）
