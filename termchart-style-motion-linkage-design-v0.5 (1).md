# termchart 样式 / 动画 / 联动 总体设计 v0.5

> **状态约定（读本文前必看）**
>
> - 【现状】= 已在仓库 `6f04837` / `c0b6b36` 工作树中核实到的代码，本文引用其真实签名。
> - 【规划】= 尚未实现的设计，只代表方向，不代表已存在。
> - 【待定】= 需要决策的开放问题，列在 §16。
>
> 全文不把【规划】写成【现状】。若某段没有标【现状】，默认是【规划】。

---

## 0. 版本变化

| 章节 | v0.1 | v0.2 | v0.3（v0.4 / v0.5 的变化以行内"v0.5x 补丁"标注并入本列，另见上方 §0 版本变化逐条） |
|---|---|---|---|
| 样式层 | 5 个预设 | 305 个，10 家族 | **1,220 个，20 家族**（v0.5a 增 A81 → 1,221） |
| 主题槽位 | 无 | light / dark / hc | **6 槽（+ sepia / muted / mono）→ 7,320 组合**（v0.5a 后 7,326） |
| 动画动词 | 4 类粗粒度 | 94 个，7 组 | **1,028 个，12 组** |
| 缓动 | 7 条 | 31 条 + 4 类参数化 | **63 条 + 8 类参数化** |
| 编排 | Stagger 4 + Seq/Par | 6 策略 + 7 算子 + Timeline | 6 策略 + 7 算子 + Timeline（不变） |
| 物理 | 无 | Spring / Inertia / SmoothDamp | 同 v0.2 |
| 时钟 | 5 类 | 8 类 | 8 类（不变） |
| 第二增长曲线 | 无 | 无 | **新增 §17：图种 320 / 叙事时间轴表（`NarrationStep` + 8 verb 枚举 + `NarrationState` 双时钟状态机）/ a11y 40 / i18n 96 / 导出 6×8 / 主题生成器 8×12 / 插件 3 / LOD 5 / 手势 120，合计约 740 个可数新增项**；**装饰原语 60 条 → 原语 9 个（闭合）+ 装饰件 120 个（具名组合）** |
| 第三增长曲线 | 无 | 无 | **新增 §17.12–17.18：联动 6 类 60 条 / 精度阶梯 8 档 / 自省 12 类 / 性能计数器 16 指标 / 故事模板 12×6 句 × 24 locale / 样式插值 32 条，合计约 300 个可数新增项，整库可数项约 3,400** |
| 工程化补齐 | 无 | 无 | **新增 §18：数量可信度分级（宣称 3,400 → L1 920 / L2 2,480）、验收标准 10 字段模板（含 `kernel`/`combo`）、MVP-0（20 样式 + 8 verb + 3 图种）、退役清单 7 项、测试风险分级 R0–R5、决策记录 D1–D12、a11y 可控性 A/B/C 三类、**原语型优先纪律（图种 320 → 原语型 293 + combo 27）** |
| 防雷 | R1–R12 | R1–R17 | **R1–R28**（新增 R21–R28：句柄代际、group 双表达、引用搬移、时间成环、名字挂空、整族无代表、combo 混账） |
| 里程碑 | M0–M5 | M0–M6 | **M0–M8**（v0.5 新增 M9/M10，现行目录为 **M0–M10**——错误清单 B12） |

**一句话定位（供 README 门面用）**

> **能把柱子在终端里长起来、跟着折线走进度、用 1,221 种皮里的任意一种画出来的 C++ 终端图表引擎。**

**v0.5k 修正（2027-01-02，错误清单全文修正）**：按《termchart-v0.5-错误清单.md》修 42 条——A 算术 7 条（A1 六轴上限经 E1/E2 联合拍板保持 8,457–9,057 并给每轴上限来源标注；A2 百级按 B10 colormap 未核前 700 → **3,740 恒定**；A3 总计 **约 12,197–12,797**；A4 golden **15,846**；A5 命名色按唯一名口径注明；A6/A7 §18.1 按 §17.30 手势 60 / i18n 200 / 导出 50 重报 → 宣称 **3,191 / L1 1,172 / L2 2,019**（样式行 L2=1,001））；B 自相矛盾 15 条（B1 §4.2 改 29 家族口径、B2 钳位补齐 10 条、B3/B4 不做越格与 §6.2 对齐、B5 百级 16 条、B7/B8 §21 批次 50/20/111、B9 终态行数统一 308k–390k、B10 colormap 700、B11 §18.1 重算、B12 M0–M10、B13 445/447 差异注明、B14 §7.1 补 312 基础项口径、B15 版本表表头注明）；C 结构 11 条（C1 家族 Q→5.18、C2 目录树杂行删除+animation 目录补全、C3 presets 补 K–T 映射、C4 §21.8 标题拆行、C5 十七条轴、C6 §5.20.5→§5.22.5 与 §17.24 节号实指（§17.24.9.2/§17.24.13.1 经实扫存在，引用不改）、C7 数学内核 M1–M13 → **Math-1…13**（M 全部留给里程碑，与 §21.8 三本账 K1/T1/G1 亦不撞）、C8 M0–M10、C9 P2.5 行移到 P2 后、C10 六组、C11 22 层改模块划分）；D 三条在当前版本无对应文本（§17.34.8 与 §21.6 的 S2 注解不存在，跳过）；E 口径拍板 5 条（E1 字形可扩 416 单列、E2 数据算子可扩 500 未具名不进账、E3/E4 剔除判定改"不收"、E5 独立缓动 59 条注明）。

### 0.1 v0.3 的扩张依据（不注水）

- **样式 1,220**（v0.5a 后 1,221）：20 个家族，每个家族列真实存在的风格名（设计系统、历史运动、民族传统、工具默认、终端配色、特殊介质、行业专用、动漫产业、天文航天）。主题槽位 6 个是乘数不是凑数——每族 × 每槽都要出一张 golden。
- **动画 1,028**：12 组。其中 H 组「图表专项」200 个 = 40 个图种 × 5 种出场，是真实可数、每个都要有 golden 的；不是把 `grow-up` 改个名字。
- **第二曲线约 740**：1,220 样式 × 1,028 动画只覆盖了"怎么画、怎么动"；§17 补上"说得清"（图种 320 + 叙事时间轴表）、"谁都看得见"（a11y 40 + i18n 96）、"带得走"（导出 6×8 + 主题生成器 8×12 + 插件 3 + LOD 5 + 手势 120）。每项都与 1,221 / 1,028 同规格：有名字、有数量、有判据。

---

### 0.2 v0.4 的变更（2026-12-28，基于 `a527161` 实测）

| 项 | v0.3 | v0.4 |
|---|---|---|
| 现状锚点 | `6f04837` / `c0b6b36` | **`a527161`**（组件宏化后），新增 §3.9 实测复核 |
| 文档边界 | 样式 / 动画 / 联动 | 增加**图表语言**四条线：色表 / 刻度 / 尺度 / 数学排版（§20） |
| 预算 | 只有可数项，没有代码行增量 | 新增 §21：两条主线的**行数增量、战斗力判据、golden LOD 闸、唯一优先级 P0–P4** |
| 决策 | D1–D12（§18.6 决策记录） | 新增 **D13–D19**（同一本日志续号，见 §18.6） |
| 不变的部分 | — | §1–§19 除新增 §3.9 外**原样保留**，不改写、不删节 |

一行式结论：**v0.4 不改 v0.3 的设计，只补两件事——把现状锚到当前 HEAD，把"要花多少行、先做哪个"写清楚。**

### 0.3 v0.5 的变更（2026-12-28，第四曲线与千级口径）

| 项 | v0.4 | v0.5 |
|---|---|---|
| 规模目标 | 两条千级轴：样式 1,220 / 动画 1,028 | **六条千级轴**：+ 图像后处理 443 / 操作面板 900 / 符号与命令 1,800–2,400 / 色表 700–900 |
| 对标对象 | Matplotlib / ECharts / Qt | 增加 **Image Toolbox**（"调包侠做到极致"的样本）：只学它的**账本结构**，不学它的外包内核 |
| G'MIC | — | **只用清单、不用代码**（决策 D20）：不链接 libgmic、不调二进制、不翻译实现 |
| 计数口径 | 组件分"承重 209 / 端口 236" | 再加**三本账 K1 算法 / T1 表 / G1 胶水**（决策 D21）；G1 不计入能力数 |
| 行数预算 | 53.5k–79.3k（基线 +32%–+48%） | **94k–139k（基线 +57%–+84%）**，终态约 **260k–305k 行** |
| 决策 | D1–D19 | 新增 **D20–D22** |
| 明确不做 | — | 图种千级、滤镜千级、色表乘数注水、语法糖当 op（决策 D22） |

一行式结论：**v0.5 把"千级"从两个轴扩到六个轴，同时把"什么不算数"写死——扩的是账本，不是名字表。**

**v0.5j 补丁（2027-01-02，施工总序）**：用户定序「先删 kit，然后改注释，将注释的 semantics 保留，把这种注释改为用中文写的真实语义，最后填满所有组件，开启千级计划」→ 新增 **§17.34 施工总序**（四阶段 P0→P3，各配入口/出口判据与独立 patch）。**P0 删 kit**：四步（迁 8 Behavior 515 行 / `NodeHandle` 62 行 / `WidgetContract`+`Role` / `concepts.toml` 105 行 → 去一层命名空间 `termchart::kit::widget` → 删 447 个 `*Component` → 清 CMake 与 capdesc 采集），出口 4 条含 before/after golden 逐字节一致，实测 `widget/` 289 个 hpp 里 208 个含 `class XxxComponent`，删后应剩约 81 个基础设施头。**P1 注释改语义（重点）**：查出三种假注释实测样本——A「自我声明式」`layout/core/flex.hpp` 写"手工填实"却零业务方法；B「模板编号式」`@concept C-08 C-09` 裸行且语义错配（`adapter/tk` 标 C-08 **163 次**、widget 真实现标 C-08 **0 次**；`C-04(disabled)` 在 211 个交互组件里只标 **2 次**）；C「形容词式」`button.hpp` 写"均由真实算法驱动"实为一行转发。定四条改写规则（三问必答 / 禁用形容词表 / 编号不许裸行 / 只写本文件落地），给两条改后样例，`semantics` 保留、`values` 搬进 `enum`（toml 自己写"值集交给编译器"却记着 values，与 kit 的 `tier()/role()` 同病），并给三条可进 CI 的机检。**P2 填满组件**：「填满」的判据不是注释写完，而是**每条语义有对应用例，缺一即未填满**；保留面实测约 **88 个文件**（8 Behavior 515 + 类型句柄 1,137 + 布局测量 423 + 行为基座 811 + 绘制样式 729 + a11y 约 280），按依赖四组顺序填。**P3 千级开工**：六轴按依赖排（命名色 1,250 → 字形 1,088 → 样式 1,221 → 数据算子 2,070–2,570 → 符号命令 1,800–2,400 → 动画 1,028），每轴给第一张 golden，合计 **8,457–9,057 项**。新增纪律 **R-D6 阶段不许跳**（P1 未完开 P3 = 在没有验收描述下批量生项，必回填注水；「注释不是文档，是 P3 的规格来源」）、**R-D7 一 patch 一阶段 + 自带 before/after golden 差异说明**。账：P0 **−23,410**、P1 +1,140、P2 +2,600，全库仍落 §17.28 的约 260k–305k 行区间，变的是真实现占比（删前 187,097 行里 12.5% 是注册面）。

**v0.5i 补丁（2027-01-02，删 kit）**：新增 **§17.33 决定：移除 `termchart::kit` 命名空间**（用户定："kit 就是废物，纯凑数"）。实测 `namespace termchart::kit` 出现在 **680 个文件 / 38 个子命名空间**，`core/node_handle.hpp` 被 **461 个文件** include。**铁证链闭合**：447 个 `*Component` 全是壳——236 个空壳（0 业务方法），**211 个是转发壳**（方法体全是 `behavior_.xxx()` 一行），真逻辑只有 **`widget/behaviors.hpp` 的 515 行 / 8 个 Behavior 类**（Continuous / Discrete / Table / Tree / TextEdit / Chart / Push / Container）。换算：**211 × 58 行 = 12,238 行壳包着 515 行真逻辑**。**连坐结论**：按三问，211 个组件共用 8 个 behavior 入口、删一个另一个还在 ⇒ **211 是参数枚举，真项 8**，因此 **UI 组件 211 → 8**、从百级轴降为 G1 参数枚举，**§17.29 的"新收 UI 组件"撤回**。百级 17 条 → **16 条 3,740–3,840**，全库 **约 12,198–12,898 项**。删法分三步（先迁 8 个 Behavior 与基础类型、再删 447 个 Component、再清 CMake 与 capdesc 采集），验收四条含 **before/after 全量 golden 一致**；新增纪律 **R-D4：禁止"注册面"层，删掉它能力不变的东西不该存在**；并补 **§17.33.7–8**：论证"留什么"（`concepts.toml` 12 条概念 / `@concept` 注释 / `NodeHandle` 62 行 / `WidgetContract`+8 Behavior 515 行四样都留，只有 447 个 `*Component` 删了不丢东西），给出正确形态「一张表 + 一个脚本 = 0 个额外类」，并记下实测代价 `node_handle.hpp` 被 **461 个文件** include；新增 **R-D5：不许用代码证明代码**——能力存在性必须由代码之外的产物证明（可数的表 / 可跑的 golden / 可 diff 的实测），凡造类造命名空间只为证明自己存在，一律视为注水。

**v0.5h 补丁（2027-01-02，全库空壳实扫）**：新增 **§17.32 缺陷与空壳总账**。全库实扫结果：含 `registered_name()` 的注册组件 **447 个 / 23,410 行**，其中 **236 个是纯壳（业务方法 = 0）**、211 个真实现（1,299 个业务方法，全在 `widget/`）。236 个纯壳横跨 9 个顶层目录：`adapter/tk` 38 / `adapter/web` 42 / `adapter/ansi` 21 / `adapter/png` 17 / `adapter/headless` 12 / `backend/web` 33 / `network` 34 / `app/window` 13 / `backend/host` 10 / **`layout/core` 8** / **`interaction` 5** / `app/command` 2 / `math` 1。铁证：**236 个文件全部 46–47 行同一模板**，注释写"手工填实"，正文只有 `handle/registered_name/concept_tag/tier/role/reset_transient` 六个 getter——`flex` 没有 `direction/gap/grow`、`keymap` 没有 `bind/lookup`、`retry` 没有 `backoff`。**最要紧的是 `layout/core` 与 `interaction`**：TUI 的地基（flex/constraint/measure/keymap）也是壳，所以这不是"GUI 缺东西"，是基础层也空。连带更正：UI 组件 180 → **211**；Web 轴注明含 `backend/web` 33 个运行时壳。新增两条纪律 R-D1（组件登记制：≥2 业务方法 + src 定义 + golden）与 R-D3（数字三源对账：capdesc 方法数 / src 定义数 / golden 份数三者必须一致）。

**v0.5g 补丁（2027-01-02，补 GUI/Web 两轴 + 控件级同源）**：新增 **§17.31**，补上会计漏掉的两条轴——**GUI 160** 与 **Web 220**（并把 **WebGL2 明确划出去 ⛔ 不做**）。**但实测发现账的性质要改**：`backend/adapter/` 下已有 **130 个头文件 / 5,980 行 / 0 实现**（tk 38、web 42、ansi 21、png 17、headless 12），全部是同一模板产物（`registered_name` + `tier A` + `role Generic` + `handle`，公开方法数最大 2），`src/backend/adapter/` 目录根本不存在——**接口已生成、能力为零**；而 `canvas::Canvas` 也不是抽象基类，是直接持 `CellBuffer` 的具体格画布，`widget/` 有 13 个文件直接 include 它，这才是"分离"的真入口。同时按用户三条原则落成 **控件级同源**：① 行为必须一样（GUI 与 TUI 的控件语义逐字节一致）；② GUI 能力是 TUI 的超集，多出来的只能是渲染能力；③ 表达同一个对象（§17.19 同一条原则的第二次应用）。给出 **12 项 × 2 档能力位矩阵**（1 原生 / 10 降级 / 1 N/A-IME），**每格必须写明降级成什么，不许写"不支持"**；验收靠**语义日志对拍**（同一 fixture × 2 Canvas，事件日志逐字节相同）；并加三条 grep 门禁（widget 不许 include term/backend/gui、widget 不许出现 Pixel 标识符、gui 不许反依赖 widget）。**GUI 不新增控件**——控件已经由 widget 层 + PixelCanvas 复用提供，只花 0.8k–1.5k 行，省下 12k–20k。百级 15 条 → **17 条 3,912–4,012**，全库 **约 12,370–13,070 项**，本体约 **393k–406k 行**。

**v0.5f 补丁（2027-01-01，每条轴配目标表）**：新增 **§17.30 每条轴的目标表**——21 条轴（千级 6 + 百级 15）逐条配"具名到文件/规范号/区块码位"的目标表，禁止写"某库的表""行业标准"这种含糊靶子。典型例子：字形合成不写"Unicode 表"，写死七个区块（U+2500–257F 128 / U+2580–259F 32 / U+2800–28FF 256 / U+25A0–25FF 128 / U+2190–21FF 112 / U+2200–22FF 256 / U+27C0–27EF+2980–29FF 176）= 精确 1,088 码位，**缺一个码位即 fail，不按比例打折**。配靶时反查出**三条旧口径是靠乘法撑的**：手势 120 → **60**（五平台去重合 60）、导出预设 120 → **50**（具名平台场景 50）、i18n 96 → **200**（CLDR 45 约 700 个 locale 中"有界面文案"的全部）。百级合计 3,558–3,658 → **3,532–3,632**，总数仍约 **12,000–12,700**（**v0.5g 后为 17 条 3,912–4,012 / 总 12,370–13,070**，见 §17.31）。新增反偷懒三条机检：靶表可数、覆盖率闸、版本锚。

**v0.5e 补丁（2027-01-01，百级轴乘法剔除）**：新增 **§17.29 百级轴审计**——按"符号问 / golden 问 / 删除问"三问，把靠维度相乘再抽样凑出来的项剔出账本：**终端能力矩阵 120 → 20**（12×5×4 是乘法，只留协议×关键行为 20 条断言，G1 抽样）、**字体表 250 删除**（90 张表 × 三态 = 乘法，真项 90 不到百级）、**插值 150 删除**（25 核 × 6 边界策略，25 已在 §17.17 的 32 条里）。新收三条真功夫：**UI 组件 180 / 转义序列 300 / 图案填充 80**（只按具名图案计，密度是参数）。新口径：**千级 6 条 8,457–9,057 + 百级 15 条 3,558–3,658 = 约 12,000–12,700 项**；净增 460 项、15k–28.5k 行。**以后任何轴进总账先过三问，任一不过一律不进账。**

**v0.5d 补丁（2027-01-01，三条新千级轴）**：新增 **§17.25 无字体几何字形合成 1,088 → 1,504 条**（Box Drawing 128 / Block 32 / Braille 256 / Geometric 128 / Arrows 112 / Math Ops 256 / Misc Math 176，每码位一条合成规则 + 一张 8×8 二值 golden，IoU ≥ 0.90）、**§17.26 命名色常量 1,250 条**（X11 约 750 + CSS 148 + ANSI 256 + 主题色角色 150，族名前缀强制、`conflict:` 登记同名不同值）、**§17.27 数据与统计算子 2,070 → 2,570 条**（numpy 500 / pandas 600 / scipy.stats 120 / 时序 150 / 线代 80 / 信号 150 / 单位 200 / 文本 150 / 排序分桶 120，每条 6 个边界用例，golden 为 `%.17g` 数值文本）。同时**纠正旧口径**：原"六条千级轴"里只有 3 条真过 1,000，v0.5d 后为 **6 条过千**，百级轴经 v0.5e 乘法剔除后为 **15 条**（准确表见 §17.28 与 §17.29）；新增行数 **48.4k–85k**，累计增量 94k–139k → **142k–224k**，终态 308k–390k；新增防雷 **R30/R31/R32**。

**v0.5c 补丁（2027-01-01）**：新增 **§17.24 媒体编解码轴（M 轴）**——第五增长曲线，**百级 29 格式 / 174 格 / 10k–14k 行，明确不进千级**。口径照 D22：格式数天然两位，凑千只能靠"格式 × 位深 × 色彩"乘数注水，那一关过不了 `capdesc`。账本用「格式 × 六位能力位」矩阵（解码 / 编码 / 位深 / 色彩空间 / 动画多帧 / 元数据），每格必须 `✅` 或 `N/A(理由)`，**留空即 fail**；每个 ✅ 必须挂符号 + 真实语料 + golden，`tools/check_formats.py` 直接读那张 174 格表，进 `check_all` 与 nightly。格式清单按"只要还有一个用户就做"——PIC / Sun Raster / ILBM / DDS / KTX2 全在主线，不因年代久远剔除。现状账：图片侧 2,900 行 / 10 格式，但**解码只有 PNG / BMP / WebP 三个是原生**，JPEG 与 GIF 全挂 stb 且 stb 默认关——"支持 JPEG"在默认构建里是假的。清单落到 **§17.24.16：139 条实现项**（= 附录 B 里 ✅ 的格数，35 个 N/A 不列），一条一落点一验收语料，脚本双向对账。

**v0.5b 补丁（同日）**：新增 **§10.1 多后端适配**——2 个采样器（cell / pixel）+ 1 份连续域纹理 + N 张能力表，取代"每后端一套样式"；1,221 条样式 × 7 后端不是 8,547 份实现，而是 4.5k–6k 行；参数分 `geometry / density / device` 三类，`alpha=` 在字符格作废（A07/A08/A14/I02 已改 `density_gain` / `overprint`），新增防雷 **R29 两域语义漂移**。

**v0.5a 补丁（同日）**：A 族新增 **A81 graphite-draft**（铅笔草稿），并立**族级硬约束**——手抖只由 `(seed, path_id, arc_len)` 决定，A01–A81 全部适用；新增防雷 **R28 手抖漂移**（现象：动画里线在"呼吸"、GIF 逐帧 diff 全红）。这不是加第 81 组抖动数值，而是给已有 80 条补一条"能不能动"的语义前提。


## 目录

| 章 | 内容 | 一句话 |
|---|---|---|
| §0 | 版本变化 | 三个版本各加了什么，数字总账 |
| §1–2 | 定位、一页摘要 | 这是什么、不是什么 |
| §3 | 现状盘点 | 已核实的既有能力（`chart/animation.hpp` 等）；**§3.9 为 v0.4 在 `a527161` 上的实测复核** |
| §4 | 总体分层 | L0–L4 + 算法并集归 `math/` |
| §5 | **样式层** | 20 家族 1,221 条 + 参数模型 + 9 原语 + 120 装饰件 |
| §6 | 动画内核 | 时钟 8 类 / 缓动 63 条 / 参数化 8 类 / 6 类插值 |
| §7 | 动画目录 | 12 组 1,028 条 |
| §8–9 | 编排与联动 | 时间轴组合、物理、§9.9 时序联动 |
| §10–12 | 接口点（含 **10.1 多后端适配：2 个采样器 / 1 份连续域纹理 / N 张能力表**）、防雷 R1–R29、里程碑 M0–M10 | 落地怎么接、哪里有雷 |
| §13–15 | 测试、API 草案、门面叙事 | 验收与对外说法 |
| §16 | 开放问题 | 待定项 |
| §17 | **第二 + 第三 + 第四 + 第五增长曲线** | 17.2 图种 320 / 17.3 叙事表 / 17.4 a11y / 17.5 i18n / 17.6–17.8 导出主题插件 / 17.9 LOD / 17.10 手势 / 17.12 联动 60 / 17.13 精度 8 档 / 17.14 自省 12 / 17.15 计数器 16 / 17.16 模板 12 / 17.17 插值 32 / 17.19 顺序；**17.20 图像后处理 209→443 / 17.21 操作面板 900 / 17.22 百级可用性轴 / 17.23 千级总账 / 17.24 媒体编解码轴（M 轴，29 格式 / 174 格，百级；17.24.16 为 139 条实现清单）/ **17.25 字形合成 1,088 / 17.26 命名色 1,250 / 17.27 数据算子 2,070 / 17.28 十七条轴总账 / 17.29 百级轴审计（乘法剔除）/ 17.30 每条轴的目标表（具名可数，反偷懒）/ 17.31 控件级同源（一份语义两档能力）/ 17.32 缺陷与空壳总账（236 个纯壳实扫） / 17.33 决定：移除 termchart::kit 命名空间 / **17.34 施工总序（P0 删 kit → P1 注释改中文语义 → P2 填满约 88 个保留组件 → P3 千级六轴开工；R-D6 不许跳阶段 / R-D7 一 patch 一阶段）**** |
| §18 | **工程化补齐** | 数字分级 L1/L2/L3、验收模板、MVP-0、退役清单、测试判据、决策记录 D1–D22、a11y 可控性 |
| §19 | — | **空号**：v0.3 的附录原为 §19，v0.4 新增 §20/§21 后顺延为 §22，此号停用不再占用 |
| §20 | **图表语言专家级扩容** | 色表 700–900 / 刻度 30 类 / 尺度 41 + 仿射节 / 数学排版 L1–L3 / **20.7 符号与命令表 1,800–2,400 / 20.8 色表扩容与许可** |
| §21 | **增量预算与优先级** | 行数增量（A/B/C 三批）、战斗力三项判据、golden LOD 闸、P0–P5 唯一顺序、**21.8 千级总账与 CapDesc 纪律（三本账 K1/T1/G1）** |
| §22 | 附录 | 术语表 / 文件索引 / 修订记录（v0.3 中为 §19，因新增 §20/§21 顺延） |

## 1. 定位与边界

### 1.1 做什么

| 维度 | 内容 |
|---|---|
| 静态外观 | **1,221 个样式预设**（20 家族）、6 个主题槽（light / dark / hc / sepia / muted / mono）、装饰链 |
| 动态表达 | **1,028 个动画动词**（12 组）；63 条缓动 + 8 类参数化；时间轴编排 |
| 多视图协同 | 多图共享时钟、同轴联动、刷选/十字线/图例联动 |
| 平台约束 | 终端字符格（ASCII / 半块 / 盲文 / 真彩降级）、无鼠标或离散鼠标事件、SSH 低带宽 |

### 1.2 不做什么（写死，防跑偏）

1. **不做输出越格的手感特效**（Back / Elastic 的经典形态会让元素越出目标格）。曲线本身**带上**，但输出**钳位 [0,1]**（§6.2 的钳位变体），越格手感改由元素级 amplitude 表达——见 §11 R4（错误清单 B3：与 §6.2 对齐）。
2. **不做像素级 SDF / 笔刷纹理**。CPU 光栅化 + 字符格的平台上不成立，几何方法是这个平台的最优解。
3. **不做 60fps 视频级渲染**。终端场景 15–30fps 足够，单帧预算见 §11 R1。
4. **不把动画写进图种实现**。动画只做 Scene 后处理（【现状】已选定，见 §3.3）。
5. **不做需要 WebGL / GPU 的能力。**
6. **样式不做"逐像素复刻"**。1,221 个样式是"风格名 + 参数 + 少量专属装饰"，不是 1,221 个渲染器。

### 1.3 与现有模块的边界

| 层 | 负责 | 明确不负责 |
|---|---|---|
| `scene/` | 命令序列 IR、可写/只读 span、bounds、比较 | 颜色语义、裁剪、布局、时间 |
| `chart/` | 从数据到 Scene、按名动画轨道、进度施加 | 样式外观、跨图协同 |
| `style/`（新） | 装饰既有 Scene、主题、预设、参数表 | 数据、时钟、布局 |
| `animation/`（新，或并入 `chart/`） | 时钟、缓动、编排、原语 | 具体图种的绘制逻辑 |
| `interaction/` + `gui/` | 命中、悬停、刷选、十字线（【现状】已有） | 时间轴本身 |

---

## 2. 一页摘要

```
┌─────────────────────────────────────────────────────────┐
│  L4  Linkage     SharedClock / ChartSync / Brush / Cross│  ← 多视图
├─────────────────────────────────────────────────────────┤
│  L3  Composition Timeline / Sequence / Parallel / Stagger│  ← 编排
├─────────────────────────────────────────────────────────┤
│  L2  Verbs      1028 verbs / 12 grp / 8 ops / 60 custom │  ← 动画
├─────────────────────────────────────────────────────────┤
│  L1  MotionCore  Clock×8 / Easing×63 / Physics / Interp │  ← 内核
├─────────────────────────────────────────────────────────┤
│  L0  Style       Preset×1220 / Theme / Decor / Params   │  ← 外观（与 L1–L4 正交）
└─────────────────────────────────────────────────────────┘
                  ↑ 全部以 scene::Scene 为唯一输出契约
```

三条不可破坏的不变式：

1. **动画结束 == 没有动画**（progress ≥ 1 原样返回，逐位一致，golden 可测）——【现状】已在 `apply_animation` 中实现。
2. **动画不进 IR**。`Scene` 里永远只有"这一帧长什么样"。
3. **确定性**。同一 seed、同一帧序列、同一后端 → 逐位相同的输出。所有时钟与随机可注入。

---

## 3. 【现状】盘点（已核实）

### 3.1 `scene/scene.hpp` —— 可写的命令序列

```cpp
class Scene {
public:
    void clear() noexcept;
    void reserve(std::size_t count);
    void push(Command command);
    std::size_t size() const noexcept;
    bool empty() const noexcept;
    std::span<const Command> commands() const noexcept;   // 只读
    std::span<Command>       commands()       noexcept;   // ★ 可写
    Rect bounds() const noexcept;
    bool operator==(const Scene&) const noexcept;
    bool operator!=(const Scene&) const noexcept;
private:
    std::vector<Command> commands_;
};
```

结论：Scene 不是不可变快照。可写 span 使"每帧改写命令"成为合法路径，是整个动画体系的地基。

### 3.2 `chart/animation.hpp` —— 轨道 + 状态机

```cpp
struct AnimationTrack {
    double duration = 0.5;   // 秒；<=0 或非有限 → 瞬间完成
    double delay    = 0.0;   // 秒；负数按 0
    Easing easing   = Easing::EaseOutCubic;
};

class AnimationState {
public:
    AnimationTrack track;
    void tick(double dt) noexcept;
    void reset() noexcept;
    double progress() const noexcept;     // 未启动 → 1.0 ★安全阀
    bool finished() const noexcept;
    bool started()  const noexcept;
    double elapsed() const noexcept;
};
```

关键设计：未启动 `progress()` 恒 1.0（静态渲染不变空白）；`dt<=0` 忽略；两套时钟（`Chart::tick(now)` 绝对 / `AnimationState::tick(dt)` 增量）共用一份实现。

### 3.3 `chart/scene_animation.hpp` —— 后处理拦截器

```cpp
struct SceneAnimationOptions {
    bool clip_lines = true;  // 组内路径按 X 截断（折线从左向右画出）
    bool grow_bars  = true;  // 组内矩形从基线向外长出
    bool clip_texts = true;  // 组内文本（数据点标记）跟着截断
};

void apply_animation(scene::Scene& scene, double progress,
                     const SceneAnimationOptions& options = {});
void apply_animation(scene::Scene& scene,
                     std::span<const GroupProgress> groups,
                     const SceneAnimationOptions& options = {});
```

两代做法已定型：源端（弃用，动画散在图种里）→ 后处理（现行，`to_scene` 只出完整几何，进度统一施加）。

### 3.4 `math/scalar/easing.hpp` —— 缓动 7 条

```cpp
enum class Easing : std::uint8_t {
    Linear, EaseInQuad, EaseOutQuad, EaseInOutQuad,
    EaseInCubic, EaseOutCubic, EaseInOutCubic,
};
double ease(Easing e, double t) noexcept;   // t 钳位到 [0,1]，输出 [0,1]
```

口径：`[0,1]→[0,1]`，非有限 `t` 视为 0。**刻意不带 Back/Elastic**（【现状】口径；规划见 §6.2：带上并钳位 [0,1]——错误清单 B4）。

### 3.5 `app/animation.hpp` —— 可注入时钟

```cpp
using AnimationClock = std::function<double()>;   // ★ 时钟可注入

class Animation {
public:
    explicit Animation(double duration_seconds,
                       Easing easing = Easing::EaseInOutQuad,
                       AnimationClock clock = AnimationClock{});
    void start() noexcept;
    void start_at(double now_seconds) noexcept;
};
```

时钟可注入；单测与 headless 不依赖真实时间；时间单位秒。

### 3.6 `widget/core/animation_driver.hpp` —— ⚠️ 同名但不是驱动

`// @concept C-01 C-03 C-12` / `S11.1 组件（由 tools/gen_components.py 生成，禁手改）`。与 `action.hpp` 完全同构的 Row + Text 组件壳，**没有任何动画驱动逻辑**。未来真正的驱动落到 `animation/`，不要手改这个生成文件。

### 3.7 索引项（与动画/样式相关）

| 文件 | 性质 |
|---|---|
| `math/interpolate/interp_1d/2d/scattered.hpp` | 数据插值，可复用于时间插值 |
| `render/damage.hpp` / `render/diff.hpp` | 脏区与增量，★ 单帧重画成本的解法 |
| `interaction/crosshair.hpp` / `brush.hpp` / `legend_toggle.hpp` | 联动的现成钩子 |
| `gui/hover_chart.hpp` | 悬停浮层，设计原则"悬停不改渲染器，只改 Scene" |

### 3.8 现状能力矩阵

| 能力 | 现状 | 规划档位 |
|---|---|---|
| 可写 Scene / 帧改写 | ✅ | — |
| 按名轨道（duration/delay/easing） | ✅ | M0 扩参数 |
| 未启动安全阀 | ✅ | — |
| 双时钟 + 时钟注入 | ✅ | — |
| 组级进度（GroupProgress） | ✅ | M0 → 元素级 |
| 入场：折线揭开 / 柱生长 / 标记跟随 | ✅ | — |
| 退场 / 更新 / 状态过渡动画 | ❌ | M1 |
| 组内交错（stagger） | ❌ | M0 |
| 参数化 cubic-bezier | ❌ | M0 |
| steps / spring 缓动 | ❌ | M0 / M1 |
| 时间轴编排 | ❌ | M2 |
| 多图共享时钟 / 交互联动 | 部分 | M3 |
| 样式预设体系 | 仅 sketch（工作树，未提交） | M4 |
| 主题系统 | ❌ | M4 |

---

### 3.9 v0.4 现状复核（2026-12-28，`a527161` 实测）

| 项 | 实测 | 相对 v0.3 的差异 |
|---|---|---|
| HEAD / 规模 | `a527161`；`include + src` **166,211 行**；公开头 **1,498**；单头 **75,680 行**；`check_headers` **1,535** 头独立编译；`ctest` **96/96**（云端 `a527161`）/ **97/97**（本地已落地的新增用例） | v0.3 锚 `6f04837`/`c0b6b36`，数字已过时 |
| 组件层 | **445**（209 承重 widget + 236 端口/身份件；§17.32 实扫 `registered_name()` 为 **447** = 211+236——445 为带 kTier 口径，另 2 个未挂 kTier，错误清单 B13）；236 个收敛为**双 CRTP 底座 + 显式 `final` 类**：`core/ComponentIdentity<Derived>` 只做纯静态身份转发（`kName/kConcept/kTier/kRole`），`core/NodeHandleHolder<Derived>` 按值持 64 位代际 `NodeHandle`（`handle()` + `reset_transient()`）；**不使用声明宏**（宏会让源码文本解析型工具看不到类声明）；契约卡 **445 张**（209 行为 + 236 身份） | **新增事实**，v0.3 未涉及；设计见 D19 与 §3.9.1 |
| 缓动 | `math/scalar/easing.hpp` **37 行 / 7 条**（Linear + Quad/Cubic 的 in/out/inout） | v0.3 §3.4 记载一致；**"缓动 7 条"是现状不是规划**，此口径必须说清 |
| 动画 | **508 行**（`chart/animation` 66 + `scene_animation` 53 + `app/animation` 90 + `app/loop` 91 + `frame_scheduler` 171 + `easing` 37） | 无轨道/编排/物理的统一内核；`chart/animation` 是轨道雏形 |
| 样式 | **426 行**（`core/style.hpp` 116 + `color/theme*` 4 文件 165 + `gradient` 60 + `palette` 39 + `quantize` 33 …）；主题 4 套（light/dark/mono/palette） | 无 9 原语、无 120 装饰件、无 1,221 参数表 |
| 尺度 | `scale/` **11 文件 635 行 / 7 种**（linear/log/symlog/time/category/band + registry）+ `nice` + `ticks` | **无仿射节、无断轴、无双轴、无 41 族** |
| 刻度 | `nice_number / nice_step / nice_ticks / ticks_for / symlog_ticks` + `layout::format_tick` | 只有 **1 个默认格式器**，无 Locator 家族、无可插拔 Formatter |
| 色表 | `color/colormap.hpp` **42 行 / 5 张**（viridis / inferno / magma / plasma / turbo） | **无 Norm、无双色标、无离散分段** |
| 数学排版 | **不存在**；`backend/vector/latex_backend.hpp` 是 CellBuffer → TikZ 导出（`\node` + 转义），不是内置排版 | 属**能力缺失**，非"薄" |
| 图表规模 | `chart/` **70 图种**（cartesian 23 / polar 8 / statistical 11 / hierarchical 6 / financial 7 / flow 2 / geo 4 / text 4 / indicator 5），**156 文件**，739 用例 / 190,594 断言；`graph/` 7 图种 | v0.3 的"140+"是宣传口径，实测独立图种 70 |


#### 3.9.1 组件层落地事实（2026-12-28 本地实现，MinGW 验证）

| 项 | 事实 |
|---|---|
| 底座拆分 | **双 CRTP**：`ComponentIdentity<Derived>` = 纯静态身份（无状态、无虚表）；`NodeHandleHolder<Derived>` = 状态（64 位代际句柄、`handle()` / `reset_transient()`）。**不把句柄并进身份基类**——身份是编译期的，句柄是每实例 8 字节 |
| 236 个头 | 显式 `class X final : public ComponentIdentity<X>, public NodeHandleHolder<X>` + 4 个 `static constexpr` 身份常量；`TERMCHART_IDENTITY_COMPONENT` 宏已删除 |
| 文档可见性 | `gen_api_docs.py` 显式展开 `TERMCHART_WIDGET_COMPONENT`，`test_gen_api_docs.py` 加回归；`BadgeComponent` 等 209 个行为类与 236 个身份类名重回 `api.md`（宏化方案下 `BaselineAlignComponent` / `PaletteComponent` 命中 0） |
| 契约卡 | 445 张 = 209 行为 + 236 身份；`gen_contract_cards.py` 的 `read_identity` 同时认 `kName`、身份宏与显式类 |
| 新增测试 | `tests/unit/core/test_component_identity.cpp`：236 个身份常量、概念标签格式、句柄代际相等/同槽异代区分、`from_raw/raw` 往返、`reset_transient()` 不吞句柄、零虚表且 `sizeof == sizeof(NodeHandle)`、限定名唯一 + 裸名别名白名单（surface 6 / measure 2 / window 2）；`tools/tests/test_identity_components.py` 覆盖结构、双底座、组件类型闭合、445 类名在 `api.md` 可见 |
| `-Werror` | 已修：`connector.cpp` 的 `stride()` 符号转换、`distribution.cpp` 未使用变量、`cells.cpp` 通道窄化、`capability_probe_win32.cpp` 常量取反、3 个 widget 单测 nodiscard/未使用变量 |
| 验证 | `-DTERMCHART_WARNINGS_AS_ERRORS=ON` 913 目标通过；`ctest` **97/97**（单测内置 7,691 断言）；`tools/tests` **45/45**；`check_all` **15 项**；`check_generated.sh` 16 生成器一致；`check_doc_coverage` 通过 |
| 提交 | `7f428e9`（双底座收敛）/ `d3f9583`（-Werror）/ `cd561f6`（example 89 Mermaid 节点重名修复），未 push |
| 档位口径 | 这 236 个 `kTier` 现写 `A` 231 / `B` 5，而 A=组合、B=定制测量，二者均不成立（`build/measure/hit` 命中 0）。按 **D19** 处理：代码改 `C`（叶子/端口）、plan 增 `intended_tier: A`、卡片显示 `C (意图 A)` |

一句话：v0.3 §3 的结论（**有雏形、无体系**）仍然成立，但锚点已旧；相对 v0.3 的三处新增事实是——组件层收敛（445 口径）、缓动确为 7 条而非"无模块"、独立图种实测 70。


## 4. 总体分层与依赖方向

| 层 | 名字 | 内容 | 依赖 |
|---|---|---|---|
| L0 | Style | 1,221 预设、主题、装饰链、参数模型 | `scene/` + `core/` |
| L1 | MotionCore | Clock×8、Easing×63、Physics、Time 语义、Interpolation | `math/` + `core/` |
| L2 | Verbs | 1,028 个动画 / 12 组 / 8 算子 / 60 专属实现 | L1 + `scene/` |
| L3 | Composition | Timeline / Sequence / Parallel / Stagger | L2 |
| L4 | Linkage | SharedClock / ChartSync / Interaction 联动 | L3 + `chart/` + `interaction/` |

三条硬规则：只能向下依赖；所有层只生产 Scene；新模块按模块划分（结构附录的层号表）按需导入，不造单头 20 万行。

### 4.1 目录落点

```
include/termchart/
├── style/                      # 新增（L0）
│   ├── params.hpp              #   StyleParams 参数模型
│   ├── primitives.hpp          #    9 个闭合原语
│   ├── ornaments.hpp           #  120 个装饰件（原语组合）
│   ├── preset.hpp              #   Preset 接口 + 注册表
│   ├── theme.hpp               #   Theme + 主题切换
│   ├── decoration.hpp          #   装饰链
│   ├── presets/
│                                                         │   ├── handdrawn.hpp       #   家族 A 参数表
│                                                         │   ├── engineering.hpp     #   家族 B
│                                                         │   ├── print.hpp           #   家族 C
│                                                         │   ├── tools.hpp           #   家族 D
│                                                         │   ├── terminal.hpp        #   家族 E
│                                                         │   ├── ui.hpp              #   家族 F
│                                                         │   ├── movements.hpp       #   家族 G
│                                                         │   ├── eastern.hpp         #   家族 H
│                                                         │   ├── web.hpp             #   家族 I
│                                                         │   └── media.hpp           #   家族 J
│                                                         │   ├── longtail.hpp        #   家族 K 数据新闻 / L 游戏像素（每文件 2 族）
│                                                         │   ├── sci_fin.hpp         #   家族 M 科学 / N 金融
│                                                         │   ├── hud_audio.hpp       #   家族 O 工业 HUD / P 音频
│                                                         │   ├── subculture.hpp      #   家族 Q 街头 / R 建筑
│                                                         │   └── anime_astro.hpp     #   家族 S 二次元 / T 天文
│   └── catalog.json            #   1,221 组参数的数据真源
├── math/                       # ★ 所有公共算法归这里（见 §4.2）
│   ├── scalar/
│                                                         │   ├── easing.hpp          #   现状 7 条 → 扩为「10 基函数 + 方向变换」
│                                                         │   ├── poly.hpp            #   Horner 求值（新）
│                                                         │   ├── exponential.hpp     #   指数衰减 / 阻尼振荡（新）
│                                                         │   ├── bezier.hpp          #   CubicBezier 求值（新，依赖 roots）
│                                                         │   └── scalar_util.hpp     #   clamp / lerp / smoothstep / quantize
│   ├── roots/
│                                                         │   └── solve.hpp           #   单调求根（牛顿 + 二分，新）
│   ├── interpolate/
│                                                         │   ├── interp_1d.hpp       #   现状
│                                                         │   ├── interp_2d.hpp       #   现状
│                                                         │   ├── interp_scattered.hpp#   现状
│                                                         │   ├── piecewise.hpp       #   分段表 + PCHIP（新）
│                                                         │   └── keyframe.hpp        #   时间-值控制点（新）
│   ├── geometry/
│                                                         │   ├── clip_region.hpp     #   凸区域裁剪（新，8 个 clip 动词共用）
│                                                         │   ├── arc_length.hpp      #   弧长参数化（新）
│                                                         │   └── polyline.hpp        #   重采样 / 顶点配对（新）
│   ├── random/
│                                                         │   ├── pcg32.hpp           #   确定性 PRNG（新或复用）
│                                                         │   └── noise.hpp           #   value noise / hash（新）
│   ├── linalg/
│                                                         │   ├── mat23.hpp / mat33.hpp
│                                                         │   ├── decompose.hpp       #   矩阵分解插值（新）
│                                                         │   └── oklab.hpp           #   颜色空间换算（新）
│   └── physics/
│       ├── spring.hpp          #   三支解析解（新，Elastic/SmoothDamp 共用）
│       ├── inertia.hpp         #   复用 exponential
│       └── smooth_damp.hpp     #   复用 spring(critical)
├── animation/                  # 新增（L1–L3）：只做组合，不写数学
│   ├── clock.hpp               #   8 类时钟
│   ├── easing_dispatch.hpp     #   EasingFn variant + apply_easing（§14.1）
│   ├── verbs.hpp               #   8 算子接口占位 + Anchor + Phase（§7.0）
│   ├── verb_registry.json      #   动词配方真源
│   ├── flip.hpp                #   共享元素过渡
│   ├── timeline.hpp            #   时间轴 + 组合算子
│   ├── stagger.hpp             #   6 策略
│   └── schedule.hpp            #   帧预算 / 脏区 / 自适应
└── chart/
    ├── animation.hpp           # 现状：扩参数
    ├── scene_animation.hpp     # 现状：扩 AnimationSpec 入口
    └── narration.hpp           # 新增：NarrationStep 表 + NarrationState（与 animation 同构）
```

### 4.2 算法并集：公共内核一律归 `math/`

**规则：`math/` 只放纯函数**（无状态、无 Scene、无时钟、无 IO）；`style/` 与 `animation/` 只做组合与参数，**不写数学**。

**十三个内核，各只有一份：**

| # | 数学内核 | 落点 | 消费者 |
|---|---|---|---|
| Math-1 | Horner 多项式 | `math/scalar/poly.hpp` | Quad / Quint / Back / 矩阵 |
| Math-2 | 指数衰减 \(e^{-kt}\) | `math/scalar/exponential.hpp` | Expo / Elastic / Inertia |
| Math-3 | 阻尼振荡 \(e^{-\zeta\omega t}\cos(\omega_d t+\varphi)\) | `math/scalar/exponential.hpp` | Elastic / Spring 欠阻尼 |
| Math-4 | 单调求根（牛顿 + 二分） | `math/roots/solve.hpp` | CubicBezier / Bounce |
| Math-5 | 分段查表 | `math/interpolate/interp_1d.hpp`（现状） | Keyframe / Steps |
| Math-6 | 单调三次 PCHIP | `math/interpolate/piecewise.hpp` | 平滑关键帧 |
| Math-7 | 弧长参数化 | `math/geometry/arc_length.hpp` | draw / 描边 / 拖尾 |
| Math-8 | 确定性 PRNG（PCG32 + hash） | `math/random/pcg32.hpp` | jitter / Stagger.Random / 颗粒 / 粒子 |
| Math-9 | 凸区域裁剪 | `math/geometry/clip_region.hpp` | **8 个 clip 动词共用** |
| Math-10 | 多段线重采样与配对 | `math/geometry/polyline.hpp` | morph / morph-chart / FLIP |
| Math-11 | clamp / lerp / smoothstep / quantize | `math/scalar/scalar_util.hpp` | 全部 |
| Math-12 | 2D/3D 矩阵与分解 | `math/linalg/mat23.hpp`、`mat33.hpp`、`decompose.hpp` | 相机 / 矩阵插值 |
| Math-13 | Oklab 换算 | `math/linalg/oklab.hpp` | 颜色插值 / 主题过渡 |

**六组"看着不同、其实是同一式"：**

| 表面差异 | 实际同一式 | 归并 |
|---|---|---|
| Elastic 缓动 | Spring 欠阻尼（参数归一化到 [0,1]） | 只写 `spring.hpp`，Elastic 调它 |
| SmoothDamp | Spring 临界阻尼的离散近似 | 同上 |
| Inertia | 指数衰减 | 复用 Math-2 |
| Back 缓动 | 三次多项式 | 复用 Math-1 |
| Bounce 缓动 | 分段抛物线 + 落点求根 | 复用 Math-4 + Math-5 |
| CubicBezier 求值 | 单调求根 | 复用 Math-4 |

**63 条缓动的真并集：**

```
63 条 = **29 个家族**：16 个 In/Out/InOut 三成员家族（Sine/Quad/Cubic/Quart/Quint/Sextic/Septic/Octic/Nonic/Decic/Expo/Circ/Back/Elastic/Bounce/Power，48 条）+ Parabolic 2 条 + 13 条单成员家族（Linear / Smoothstep / Smootherstep / Logistic / Gaussian / Hermite / CatmullRom / Step / Impulse / DoubleBack / Anticipate / Overshoot / Spring）。实现是 **10 个基函数（In 版）+ 1 个方向变换 + 1 个钳位**：幂族（Sextic..Decic / Power）由 poly 连乘生成，Smoothstep / Hermite / CatmullRom / Logistic / Gaussian 走闭式。**钳位覆盖 10 条**：Back 两族 6 条 + DoubleBack / Anticipate / Overshoot / Spring 4 条（错误清单 B1/B2：原"10 基函数推出 63 条"算式 10×3+1=31 不成立，正确展开口径是 29 家族）
```

- 基函数（10）：Sine / Quad / Cubic / Quart / Quint / Expo / Circ / Back / Elastic / Bounce 的 **In** 版
- 方向变换（1）：\(\text{out}(f)(t)=1-f(1-t)\)，\(\text{inout}(f)(t)= t<0.5\ ?\ f(2t)/2\ :\ 1-f(2-2t)/2\)
- 钳位（1）：Back / Elastic 输出 `clamp(·, 0, 1)`

因此 `easing.hpp` 扩到 63 条时**必须改成"族 + 方向"结构**，不能写 63 份公式——否则改一次口径要改 63 处。

**8 个 clip 动词的真并集：**

```cpp
enum class Region { HalfPlane, Band, Rect, Circle, Sector };
ClipResult clip_polyline(std::span<const Point> pts, Region r, const RegionParams& p);
```

| 动词 | 区域 |
|---|---|
| `draw` / 描边 | 按弧长（Math-7，不走 Math-9） |
| `clip-x` / `clip-y` | HalfPlane |
| `wipe` | HalfPlane（位置随进度移动） |
| `iris` | Circle（半径随进度扩张） |
| `sweep` | Sector（角度随进度扫描） |
| `loading-sweep` | Band（随进度平移） |
| `mask-reveal` | Rect（网格逐步显示） |

**8 个 verb 枚举 = 1 张表 + 1 个状态机 + 5 种区域描述。**

**验收方式：**

- `math/` 每个内核有独立单测（边界、单调、幂等），新增 13 组。
- `animation/` 与 `style/` 的单测只测"组合是否正确"，**不重测数学**。
- `check_layers` 增加一条：`animation/` 与 `style/` 下不得出现 `exp(`、`cos(`、`sqrt(`、`pow(` 之外的公式实现——所有超越函数调用必须来自 `math/`。

---

## 5. 样式层设计（★ v0.3 核心）

### 5.0 先说结构：1,221 个样式怎么组织

**（数量不是约束。以下全部按"做满"设计。）**

三层结构：

```
样式 = StyleParams（参数集） + 装饰原语（可复用） + 专属装饰（样式自己的一段代码）
```

为什么仍然要这三层，理由与行数无关：

1. **一致性**：1,221 个样式必须共享同一套降级行为（真彩 → 256 → 16 → ASCII）。一个样式一个实现，会长出 1,221 套各自为政的降级逻辑，无法用统一矩阵验收。
2. **可测**：原语级单测（9 个原语，每个 8–12 条断言穷测）+ 装饰件金标（120 个 × 3 组参数）+ 样式级 golden（1,221 × 4 档）。原语正确了，参数不同的样式自动正确。
3. **可生成**：`catalog.json` 是唯一真源，调参数不改代码；新增样式是"加一条数据"，不是"加一个文件"。

三层各自都可以做重。**专属装饰不设上限——每个要交付的样式都可以有自己的那一段。** 具体额度见 §5.22.4。

### 5.1 样式谱系总览（20 家族，1,221 个）

| # | 家族 | 数量 | 代表样式 |
|---|---|---|---|
| A | 手绘与艺术 | **81** | sketch、watercolor、ukiyo-e、pixel-art、risograph |
| B | 工程与制图 | 60 | blueprint、CAD、oscilloscope、subway-map、patent |
| C | 印刷与出版 | 80 | newspaper、economist、latex、annual-report、monocle |
| D | 数据工具复刻 | 90 | excel、ggplot2、echarts、grafana、tableau |
| E | 终端与复古计算 | 120 | DOS、Solarized、Dracula、C64、teletext、amber |
| F | 现代 UI 设计语言 | 90 | Material、Fluent、Carbon、Ant Design、GOV.UK |
| G | 设计运动与亚文化 | 80 | bauhaus、memphis、vaporwave、cyberpunk、brutalist |
| H | 东方与传统 | 80 | 水墨、工笔、浮世绘、青花瓷、敦煌、唐卡 |
| I | 现代网页/品牌 | 60 | neumorphism、glassmorphism、aurora、bento |
| J | 特殊介质 | 60 | receipt、fax、punch-card、sticky-notes、corkboard |
| K | 数据新闻 | 50 | Pudding、Reuters Graphics、Bloomberg Graphics、NYT Upshot |
| L | 游戏与像素 | 50 | 8-bit、16-bit、voxel、wireframe、cel-shading |
| M | 科学可视化 | 50 | ParaView、VTK、matplotlib-viridis、scientific-rainbow |
| N | 金融交易 | 40 | candlestick、trading-floor、ticker-tape、risk-heat |
| O | 工业仪表 / HUD | 40 | SCADA、航空仪表、示波器面板、数字孪生 |
| P | 音乐与音频 | 40 | waveform、spectrogram、vinyl、mixer |
| Q | 街头与涂鸦 | 30 | spray、tag、stencil、poster-wall |
| R | 建筑与空间 | 30 | architectural-drawing、floor-plan、section、axonometric |
| S | 二次元与动漫 | 50 | cel-2d、manga-screentone、ghibli、shinkai、webtoon |
| T | 天文与航天 | 40 | star-chart、hr-diagram、light-curve、ground-track、ephemeris |
| **合计** | | **1,221** | |

**主题槽位（乘数，6 个）：** `light` / `dark` / `high-contrast` / `sepia` / `muted` / `mono`。
每族 × 每槽都要出一张 golden → 1,221 × 6 = **7,326 个实际外观**。槽位不是凑数：`sepia` 与 `muted` 在打印与投影场景真的不同，`mono` 是 16 色以下唯一可用的路径。

### 5.2 家族 A：手绘与艺术（81）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| A01 | sketch | 线抖、角过冲、端点漂移 | jitter=3.4, overshoot=9.0, passes=2 | 关抖动，线型区分 | 已实现 |
| A02 | rough | Excalidraw 式粗手绘 | jitter=2.5, overshoot=6.0, line=2 | 关抖动 | 低 |
| A03 | ink | 钢笔：粗细变化、端点收尖 | taper=0.3, pen=1.2 | 全档一致 | 中 |
| A04 | charcoal | 炭笔：边缘毛、灰色阶多 | jitter=5.0, tex=grain | 关纹理 | 中 |
| A05 | crayon | 蜡笔：粗、色块堆叠 | jitter=6.0, tex=wax | 关纹理 | 中 |
| A06 | chalk | 粉笔黑板：白线、颗粒 | bg=#1e2a24, tex=chalk | 用 ASCII 边框 | 低 |
| A07 | whiteboard | 白板马克笔：粗圆头、微透明 | line=3, **density_gain=0.85** | 全档一致 | 低 |
| A08 | highlighter | 荧光笔：宽、半透明叠色 | width=4, **density_gain=0.4, overprint=true** | 关叠色 | 低 |
| A09 | watercolor | 水彩：色块晕染、边缘不规则 | tex=wash, bleed=0.4 | 关晕染 | 高 |
| A10 | gouache | 水粉：不透明、边缘硬 | tex=flat, edge=hard | 关纹理 | 中 |
| A11 | oil | 油画：笔触堆叠 | tex=impasto | 关纹理 | 高 |
| A12 | acrylic | 丙烯：平涂、明快 | flat=true | 全档一致 | 低 |
| A13 | pastel | 色粉：粉雾边缘 | tex=soft | 关纹理 | 中 |
| A14 | marker | 马克笔：宽条、重叠加深 | width=3, **overprint=true** | 关叠色 | 低 |
| A15 | pen-and-ink | 钢笔速写：排线阴影 | hatch=true | 排线保留 | 中 |
| A16 | doodle | 涂鸦：随意线、圆头 | jitter=4.0, round=true | 关抖动 | 低 |
| A17 | scribble | 乱涂：刻意不整齐 | jitter=7.0 | 关抖动 | 低 |
| A18 | blueprint-sketch | 草图纸：格线底、轻铅笔 | grid=true, jitter=2.0 | 保留格线 | 低 |
| A19 | risograph | 孔版印刷：两色错版、颗粒 | duotone, misreg=0.5 | 关双色 | 中 |
| A20 | screenprint | 丝网印：粗边、墨厚 | edge=thick, sat=1.4 | 关饱和度 | 中 |
| A21 | linocut | 木刻版画：刀痕、黑白强对比 | contrast=1.6, tex=carve | 高对比保留 | 高 |
| A22 | woodcut | 木刻：平行刀线 | tex=stripes | 关条纹 | 中 |
| A23 | engraving | 铜版画：细密排线 | hatch=dense | 排线保留 | 高 |
| A24 | etching | 蚀刻：细线、边缘毛 | jitter=1.0, tex=acid | 关纹理 | 高 |
| A25 | lithograph | 石版画：蜡笔感、灰阶 | tex=stone | 关纹理 | 中 |
| A26 | collage | 拼贴：图块错位、纸边 | offset=2.0, tex=paper | 关纹理 | 中 |
| A27 | zine | 独立杂志：手剪字、粗糙 | jitter=3.0, font=cut | 关字体 | 中 |
| A28 | comic | 美漫：粗轮廓、网点 | outline=2.5, halftone | 关网点 | 中 |
| A29 | manga | 日漫：黑白、集中线 | halftone+density | 关网点 | 中 |
| A30 | ligne-claire | 清晰线条：等粗线、平涂 | width=1.5, flat=true | 全档一致 | 低 |
| A31 | halftone | 半调网点 | dot_size=0.6 | 用 `+` 模拟 | 中 |
| A32 | stipple | 点绘：点密度表现明暗 | density=0.4 | 点保留 | 中 |
| A33 | hatching | 排线：平行细线 | spacing=2 | 线保留 | 低 |
| A34 | crosshatch | 交叉排线 | angle=45/135 | 线保留 | 低 |
| A35 | dotted | 点状线 | dot_gap=2 | 一致 | 低 |
| A36 | pixel-art | 像素画：8-bit 色块 | grid=8, palette=16 | 全档一致 | 低 |
| A37 | voxel | 体素：立体像素块 | iso=true | 关立体 | 中 |
| A38 | low-poly | 低多边形：三角面 | tri=true | 关三角 | 中 |
| A39 | isometric | 等距投影 | iso=30° | 关投影 | 中 |
| A40 | origami | 折纸：折痕阴影 | fold=shadow | 关阴影 | 中 |
| A41 | linoprint | 单色木刻：硬边、留白 | cut=mono | 关刀痕 | 中 |
| A42 | monoprint | 独幅版画：偶然肌理 | tex=mono-print | 关纹理 | 中 |
| A43 | drypoint | 铜版干刻：毛边线 | jitter=1.2, tex=dry | 关纹理 | 高 |
| A44 | mezzotint | 美柔汀：天鹅绒暗部 | tex=velvet | 关纹理 | 高 |
| A45 | aquatint | 飞尘：颗粒调子 | tex=acid-grain | 关颗粒 | 高 |
| A46 | silkscreen-pop | 波普丝网：平色+错版 | duotone, misreg=0.4 | 关双色 | 中 |
| A47 | comic-halftone | 美漫网点：粗轮廓+网点 | outline=2.5, halftone | 关网点 | 中 |
| A48 | manga-screentone | 日漫网纸：细网点+速度线 | halftone=fine, speedline | 关网点 | 中 |
| A49 | ligne-claire-color | 丁丁彩色：等粗线+平涂 | width=1.5, flat | 全档一致 | 低 |
| A50 | storyboard | 分镜：框+箭头+编号 | frame=true, arrow | 关箭头 | 低 |
| A51 | animatic | 动画分镜：时间码+镜头号 | tc=true | 关时间码 | 低 |
| A52 | children-book | 绘本：圆润、柔色 | round=true, soft | 关柔色 | 低 |
| A53 | finger-paint | 手指画：粗指痕 | jitter=4, tex=finger | 关纹理 | 中 |
| A54 | chalk-pastel | 粉彩：粉雾、叠色 | tex=soft, blend | 关叠色 | 中 |
| A55 | colored-pencil | 彩铅：细排线、叠色 | hatch=fine | 排线保留 | 中 |
| A56 | charcoal-reverse | 炭笔反白：黑底白线 | invert=true | 一致 | 中 |
| A57 | scratchboard | 刮板：黑底刮白线 | invert, cut | 关刮痕 | 中 |
| A58 | ink-blot | 墨迹：晕开不对称 | tex=blot, jitter=5 | 关纹理 | 高 |
| A59 | sumi-brush | 日本毛笔：浓淡、飞白 | taper=0.4, dry | 关飞白 | 中 |
| A60 | bamboo-brush | 竹笔：硬锋、方折 | hard=true | 一致 | 低 |
| A61 | quill | 羽毛笔：细、抖 | jitter=1.5, taper | 关抖动 | 中 |
| A62 | fountain-pen | 钢笔：中锋、墨聚 | taper=0.2 | 一致 | 低 |
| A63 | ballpoint | 圆珠笔：细、压痕 | width=1, tex=press | 关压痕 | 低 |
| A64 | fountain-blue | 蓝黑墨水：冷调、渐变 | ink=#1a3a6a | 关色调 | 低 |
| A65 | fountain-sepia | 棕墨水：暖调、旧感 | ink=#5a3a1a | 关色调 | 低 |
| A66 | pencil-2h | 2H 铅笔：极淡、细 | weight=0.3 | 一致 | 低 |
| A67 | pencil-6b | 6B 铅笔：浓黑、粗 | weight=1.6 | 一致 | 低 |
| A68 | mechanical-pencil | 自动铅笔：等宽、硬边 | width=0.8, hard | 一致 | 低 |
| A69 | calligraphy-brush | 毛笔书法：提按、转折 | taper=0.5, pressure | 关提按 | 中 |
| A70 | dry-brush | 枯笔：断丝、露白 | dry=0.6 | 关纹理 | 中 |
| A71 | wet-brush | 湿笔：饱满、边缘湿 | wet=0.5 | 关湿边 | 中 |
| A72 | splatter | 泼墨：随机溅点 | splat=0.4 | 关溅点 | 中 |
| A73 | drip-paint | 滴画：垂流痕 | drip=true | 关垂流 | 中 |
| A74 | palette-knife | 刮刀：厚涂、刮痕 | tex=knife | 关纹理 | 中 |
| A75 | sponge | 海绵：孔洞肌理 | tex=sponge | 关纹理 | 中 |
| A76 | stencil-art | 模板喷绘：硬边+飞漆 | stencil=true | 关飞漆 | 中 |
| A77 | rubber-stamp | 橡皮章：粗边、缺墨 | tex=stamp | 关纹理 | 低 |
| A78 | letterpress-ink | 活版油墨：压凹、溢墨 | tex=letterpress | 关纹理 | 中 |
| A79 | thermography | 烫金浮雕：凸起+光泽 | emboss=true | 关浮雕 | 中 |
| A80 | foil-stamp | 烫印：金属反光 | foil=true | 关金属 | 中 |
| A81 | graphite-draft | 铅笔草稿：叠描 + **帧间锁定手抖** | seed=?, jitter=3.4, passes=2 | 关抖动，线型区分 | 低 |

**A 族族级规则（v0.5a，写死，A01–A81 全部适用）：手抖必须由 `(seed, path_id, arc_len)` 三元组决定。**

```cpp
// style/jitter.hpp —— A 族唯一允许的抖动来源
std::uint32_t h = hash_mix(seed, path_id, quantize_1e3(arc_len));
float jn = unorm(hmix(h, 0)) * jitter;   // 沿法向
float jt = unorm(hmix(h, 1)) * jitter;   // 沿切向
// 第 n 遍叠描：seed ^= 0x9E3779B9u * n
```

三条约束：① **沿弧长参数化**（长直线不会因采样点密而抖得更碎，192 列下幅度不随长度累积）；② **每 pass 独立 seed**（第 1 遍与第 2 遍各自稳定但互不相同，才有叠描层次）；③ **输出钳回 `[0,1]`**（与 R4 的越格红线一致），被钳掉的量计入 `stats` 用于判定"该宽度下已抖不动"。

禁止：A 族任何条目自行调用 `rand()` / `std::random_device`；`grep -r "rand\|random_device" style/` 必须为空（`check_all` 加一项）。

**理由（实测痛点）**：`SketchPen`（`graph/style/sketch.hpp`，工作树未提交）按遍历顺序取随机数，同一张图渲染两次线不同——放进 `sketch-in` 动画就是每帧"呼吸"，GIF 像噪点颤抖；GIF/WebP 导出时 `state_version` 判重绘会变成"每帧全图重画"。锁定后同一条线在第 1 帧、第 30 帧、终端预览、导出 PNG 四处**逐字节相同**。

### 5.3 家族 B：工程与制图（60）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| B01 | blueprint | 工程蓝图：深蓝底白线、标题栏 | bg=#0b3d91, grid=fine | 用 `+-\|` | 中 |
| B02 | grid-paper | 方格纸：浅灰格线 | grid=10, fg=#888 | 保留格 | 低 |
| B03 | graph-paper | 坐标纸：绿格 | grid=5, fg=#6a9 | 保留格 | 低 |
| B04 | millimetric | 毫米纸：密格+粗格 | grid=1+10 | 关细格 | 低 |
| B05 | drafting | 制图：细线、标注箭头 | ann=true, width=1 | 关标注 | 中 |
| B06 | CAD | CAD：黑白线框、尺寸标注 | wire=true | 关标注 | 中 |
| B07 | circuit | 电路图：符号线、节点 | symbols=true | 关符号 | 高 |
| B08 | schematic | 原理图：模块框、正交线 | ortho=true | 保留正交 | 中 |
| B09 | PCB | 印刷电路板：绿底铜线 | bg=#0a3, trace=2 | 关颜色 | 中 |
| B10 | subway-map | 地铁图：45° 折线、站点圆 | octilinear=true | 关折角 | 中 |
| B11 | technical-drawing | 技术图纸：三视图 | views=3 | 关视图 | 高 |
| B12 | isometric-draft | 等距制图 | iso=true | 关等距 | 中 |
| B13 | patent | 专利图：细线+编号 | num=true | 保留编号 | 中 |
| B14 | thermo-print | 热敏纸：浅灰字、卷边 | fg=#555, tex=thermal | 关纹理 | 低 |
| B15 | receipt | 收据：窄、等宽、虚线分隔 | width=32, mono=true | 一致 | 低 |
| B16 | fax | 传真：低清、噪点、竖条纹 | tex=fax, noise=0.3 | 关噪点 | 中 |
| B17 | scan | 扫描件：轻微倾斜、边缘灰 | skew=0.5, tex=scan | 关倾斜 | 中 |
| B18 | photocopy | 复印：对比过强、边缘糊 | contrast=1.8, blur=1 | 关模糊 | 中 |
| B19 | dot-matrix | 点阵打印：针点组成字 | tex=dot | 关纹理 | 中 |
| B20 | typewriter | 打字机：等宽、字距微不均 | mono, jitter=0.5 | 一致 | 低 |
| B21 | plotter | 绘图仪：单线、笔压感 | width=1, taper | 一致 | 低 |
| B22 | oscilloscope | 示波器：绿荧光轨迹、网格 | bg=#001, fg=#0f0, grid | 关网格 | 中 |
| B23 | radar | 雷达：同心圆、扫描线 | rings=4, sweep | 关扫描 | 中 |
| B24 | sonar | 声呐：水滴斑 | blobs=true | 关斑 | 中 |
| B25 | seismic | 地震图：密集波形 | wave=dense | 波形保留 | 中 |
| B26 | floor-plan | 平面图：墙线、门弧、尺寸 | wall=2, dim=true | 关门弧 | 中 |
| B27 | section-drawing | 剖面：剖切填充、标高 | hatch, level | 关填充 | 中 |
| B28 | elevation | 立面：轮廓+材质线 | outline=true | 关材质 | 中 |
| B29 | axonometric | 轴测：三轴投影 | iso=30/30 | 关投影 | 中 |
| B30 | exploded-view | 爆炸图：零件分离+引线 | explode=true | 关引线 | 高 |
| B31 | wiring-diagram | 接线图：端子编号+线号 | term=true | 保留编号 | 中 |
| B32 | ladder-logic | 梯形图：左母排+触点 | rung=true | 一致 | 中 |
| B33 | P&ID | 管道仪表：符号+位号 | symbol=true | 关符号 | 高 |
| B34 | isometric-piping | 等距管道：45° 折弯 | iso=true | 关折弯 | 中 |
| B35 | electrical-schematic | 电气原理：元件符号 | symbol | 关符号 | 中 |
| B36 | hydraulic-schematic | 液压：油路符号 | symbol | 关符号 | 中 |
| B37 | pneumatic | 气动：气路符号 | symbol | 关符号 | 中 |
| B38 | HVAC | 暖通：风管+设备 | duct=true | 关风管 | 中 |
| B39 | civil-site-plan | 总图：道路+标高+指北 | north=true | 关指北 | 中 |
| B40 | survey-map | 测绘：控制点+坐标格 | grid=true | 保留格 | 中 |
| B41 | contour-map | 等高线：每 5m 一线 | contour=5 | 等高线保留 | 中 |
| B42 | topographic | 地形：晕渲+等高 | hillshade | 关晕渲 | 高 |
| B43 | nautical-chart | 海图：水深+航标 | depth=true | 关水深 | 中 |
| B44 | aeronautical-chart | 航图：航路+导航台 | airway=true | 关航路 | 中 |
| B45 | engineering-gantt | 工程甘特：任务+里程碑 | bar=true, ms | 一致 | 低 |
| B46 | PERT | 网络图：节点+箭头+时差 | node=true | 一致 | 中 |
| B47 | CPM | 关键路径：红线标关键 | critical=red | 关红色 | 中 |
| B48 | BOM-sheet | 物料表：序号+规格+数量 | table=true | 一致 | 低 |
| B49 | tolerance-drawing | 公差图：上下偏差 | tol=true | 保留偏差 | 中 |
| B50 | GD&T | 形位公差：框格符号 | frame=true | 关符号 | 高 |
| B51 | welding-symbol | 焊接符号：箭头+尾符 | arrow=true | 关符号 | 中 |
| B52 | piping-isometric | 管道轴测：单线+焊口 | iso=true | 关焊口 | 中 |
| B53 | PFD | 工艺流程图：设备+物流 | flow=true | 关流向 | 高 |
| B54 | logic-gate | 逻辑门：与或非符号 | gate=true | 关符号 | 中 |
| B55 | timing-diagram | 时序图：多轨波形 | track=true | 波形保留 | 中 |
| B56 | state-machine | 状态机：圆+转移弧 | state=true | 一致 | 中 |
| B57 | block-diagram | 框图：方框+箭头 | box=true | 一致 | 低 |
| B58 | rack-elevation | 机架图：U 位编号 | u=1 | 保留编号 | 低 |
| B59 | network-topology | 拓扑：设备+链路 | link=true | 一致 | 中 |
| B60 | calibration-cert | 校准证书：表头+签章 | seal=true | 关签章 | 低 |

### 5.4 家族 C：印刷与出版（80）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| C01 | newspaper | 报纸：多栏、粗标题、细正文 | cols=2, serif | 一致 | 低 |
| C02 | broadsheet | 大报：宽版、大标题 | width=wide | 一致 | 低 |
| C03 | tabloid | 小报：窄栏、夸张标题 | width=narrow | 一致 | 低 |
| C04 | magazine | 杂志：图文混排、大留白 | gap=2 | 一致 | 低 |
| C05 | journal | 学术期刊：双栏、页眉 | cols=2, head=true | 一致 | 低 |
| C06 | economist | 经济学人：红白、粗衬线标题 | accent=#e3120b, serif-bold | 一致 | 低 |
| C07 | financial-times | 金融时报：粉纸、衬线 | bg=#fff1e5 | 一致 | 低 |
| C08 | wsj | 华尔街日报：窄栏、黑白 | cols=3 | 一致 | 低 |
| C09 | nyt | 纽约时报：哥特标题 | blackletter | 关字体 | 中 |
| C10 | national-geographic | 国家地理：黄框、大图 | border=#ffcc00 | 一致 | 低 |
| C11 | monocle | Monocle：克制、小图大留白 | gap=3 | 一致 | 低 |
| C12 | kinfolk | Kinfolk：极简、大留白 | gap=4 | 一致 | 低 |
| C13 | cereal | Cereal：冷色、旅行感 | muted=true | 关低饱和 | 低 |
| C14 | cookbook | 食谱：步骤号、手写标注 | num=true | 保留编号 | 低 |
| C15 | textbook | 教科书：定义框、例题块 | box=def | 保留框 | 低 |
| C16 | dictionary | 词典：词条、缩进释义 | indent=2 | 一致 | 低 |
| C17 | encyclopedia | 百科：条目标题、交叉引用 | ref=true | 关引用 | 低 |
| C18 | academic-paper | 论文：摘要块、编号引用 | ref=[n] | 一致 | 低 |
| C19 | latex | LaTeX：Computer Modern 感 | serif=cm | 一致 | 低 |
| C20 | ieee | IEEE：双栏、紧凑 | cols=2, tight | 一致 | 低 |
| C21 | acm | ACM：宽栏、宽松 | cols=1, loose | 一致 | 低 |
| C22 | arxiv | arXiv：预印本、水印 | watermark | 关水印 | 低 |
| C23 | thesis | 学位论文：章节编号、页眉 | chapter=true | 一致 | 低 |
| C24 | annual-report | 年报：KPI 大字、图表块 | kpi=big | 一致 | 中 |
| C25 | prospectus | 招股书：表格密集、脚注 | footnote=true | 一致 | 中 |
| C26 | white-paper | 白皮书：编号章节、图注 | num=true | 一致 | 低 |
| C27 | newsletter | 通讯：分块、项目符号 | block=true | 一致 | 低 |
| C28 | zine-print | 独立出版：手剪拼贴 | cut=true | 关拼贴 | 中 |
| C29 | poster | 海报：大标题、强对比 | hero=big | 一致 | 低 |
| C30 | flyer | 传单：密集信息 | dense=true | 一致 | 低 |
| C31 | brochure | 宣传册：三折、图文块 | fold=3 | 一致 | 低 |
| C32 | catalog | 目录：条目+价格列 | price=true | 一致 | 低 |
| C33 | infographic | 信息图：图标+数字 | icon=true | 关图标 | 中 |
| C34 | table-of-contents | 目录页：点线引导 | dots=leader | 保留点线 | 低 |
| C35 | index-page | 索引页：字母分组 | alpha=true | 一致 | 低 |
| C36 | academic-poster | 学术海报：标题条+三栏 | banner=true, cols=3 | 一致 | 低 |
| C37 | proceedings | 会议论文集：连续页码+页眉 | head=true | 一致 | 低 |
| C38 | technical-manual | 技术手册：编号章节+图注 | num=true | 一致 | 低 |
| C39 | user-manual | 用户手册：步骤号+警示框 | step=true | 保留框 | 低 |
| C40 | install-guide | 安装指南：命令块+提示 | code=true | 一致 | 低 |
| C41 | quick-ref | 快速参考卡：双面密排 | dense=true | 一致 | 低 |
| C42 | leaflet | 折页：六面等分 | fold=3 | 一致 | 低 |
| C43 | newspaper-front | 报纸头版：报头+导读 | masthead | 一致 | 低 |
| C44 | newspaper-inner | 报纸内页：五栏密排 | cols=5 | 一致 | 低 |
| C45 | magazine-cover | 杂志封面：刊名+封面图 | cover=true | 一致 | 低 |
| C46 | magazine-spread | 杂志跨页：大图+侧栏 | spread=true | 一致 | 低 |
| C47 | column | 专栏：作者头像+栏线 | byline=true | 一致 | 低 |
| C48 | editorial | 社论：无署名+衬线 | serif=true | 一致 | 低 |
| C49 | book-review | 书评：书名块+评分 | rating=true | 关评分 | 低 |
| C50 | travel-guide | 旅行指南：地图+贴士框 | map=true | 关地图 | 低 |
| C51 | cookbook | 食谱书：配料表+步骤 | step=true | 一致 | 低 |
| C52 | garden-book | 园艺书：图鉴+季节表 | season=true | 一致 | 低 |
| C53 | art-album | 艺术画册：大图+图注 | plate=true | 一致 | 低 |
| C54 | photo-book | 摄影集：出血图+参数 | exif=true | 关参数 | 低 |
| C55 | poetry | 诗集：窄栏+大行距 | narrow=true | 一致 | 低 |
| C56 | novel-page | 小说内页：首行缩进 | indent=2 | 一致 | 低 |
| C57 | screenplay | 剧本：角色名居中+对白 | courier=true | 一致 | 低 |
| C58 | storyboard-script | 分镜脚本：画格+动作 | panel=true | 一致 | 低 |
| C59 | children-book-print | 儿童读物：大字+拼音位 | big=true | 一致 | 低 |
| C60 | textbook-exercise | 教科书习题：题号+答案区 | num=true | 一致 | 低 |
| C61 | lab-manual | 实验手册：器材+步骤+数据表 | table=true | 一致 | 低 |
| C62 | case-book | 案例集：背景+分析+结论 | block=true | 一致 | 低 |
| C63 | yearbook | 年鉴：大事记+统计 | timeline=true | 一致 | 低 |
| C64 | directory | 名录：条目+联系方式 | entry=true | 一致 | 低 |
| C65 | yellow-pages | 黄页：分类+广告位 | ad=true | 一致 | 低 |
| C66 | price-list | 价目表：项目+价格+单位 | price=true | 一致 | 低 |
| C67 | menu | 菜单：菜名+点线+价格 | dot-leader | 保留点线 | 低 |
| C68 | wine-list | 酒单：产区+年份+价格 | vintage=true | 一致 | 低 |
| C69 | program | 节目单：曲目+演出者 | item=true | 一致 | 低 |
| C70 | invitation | 邀请函：居中+烫金边 | centered=true | 关烫金 | 低 |
| C71 | greeting-card | 贺卡：对开+祝词 | fold=1 | 一致 | 低 |
| C72 | postcard | 明信片：地址栏+邮票位 | stamp-box=true | 一致 | 低 |
| C73 | stamp | 邮票：齿孔+面值 | perf=true | 关齿孔 | 低 |
| C74 | ticket | 票券：条码+座位 | barcode=true | 关条码 | 低 |
| C75 | certificate | 证书：边框+印章+签名线 | seal=true | 关印章 | 低 |
| C76 | diploma | 奖状：花边+抬头 | border=ornate | 关花边 | 低 |
| C77 | contract | 合同：条款编号+签署栏 | clause=true | 一致 | 低 |
| C78 | invoice | 发票：表头+明细+合计 | table=true | 一致 | 低 |
| C79 | statement | 报表：期初+流水+期末 | balance=true | 一致 | 低 |
| C80 | desk-calendar | 台历：日期大字+农历位 | date=big | 一致 | 低 |

### 5.5 家族 D：数据工具复刻（90）

> 原则：**复刻"默认外观"，不复刻交互**。每个复刻给"视觉三要素"（配色/网格/字体）与"标志性细节"。

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| D01 | excel | 网格线、灰底、蓝色表头 | grid=#d0d0d0, accent=#4472c4 | 保留网格 | 低 |
| D02 | excel-2013 | 同上浅灰版 | accent=#5b9bd5 | 保留网格 | 低 |
| D03 | libreoffice | 橙色强调、细网格 | accent=#e87b00 | 保留网格 | 低 |
| D04 | google-sheets | 绿强调、无外框 | accent=#0f9d58 | 保留网格 | 低 |
| D05 | matlab | 白底、默认 7 色、框线包围 | box=on | 保留框 | 低 |
| D06 | matplotlib | 同上（tab10 色板） | tab10 | 关色板 | 低 |
| D07 | seaborn | 浅灰底、去框、柔色 | bg=#eaedf0, despine | 关底色 | 低 |
| D08 | ggplot2 | 灰底白格、无框 | bg=#ebebeb, grid=white | 保留网格 | 低 |
| D09 | ggplot-minimal | 白底、无网格 | bg=white | 一致 | 低 |
| D10 | ggplot-classic | 全框、白底 | full-box | 保留框 | 低 |
| D11 | r-base | 白底、框线、小字 | box=on | 保留框 | 低 |
| D12 | d3 | 极简、无默认样式 | bare | 一致 | 低 |
| D13 | observable | 同上 + 交互提示 | hint=true | 关提示 | 低 |
| D14 | vega | 灰框、细线 | border=#ddd | 保留框 | 低 |
| D15 | vega-lite | 简洁、圆点标记 | round=true | 一致 | 低 |
| D16 | echarts | 蓝红绿默认、圆角、阴影 | accent=#5470c6, round=4 | 关阴影 | 低 |
| D17 | highcharts | 蓝金、渐变、阴影 | grad=true | 关渐变 | 低 |
| D18 | chartjs | 柔色、圆角、轻网格 | round=3, grid=light | 一致 | 低 |
| D19 | plotly | 蓝橙、白底、按钮条 | accent=#636efa | 关按钮 | 低 |
| D20 | tableau | 蓝橙、粗轴、大标签 | axis=bold | 一致 | 低 |
| D21 | power-bi | 黄灰、卡片阴影 | accent=#f2c811, card=true | 关阴影 | 低 |
| D22 | looker | 紫强调、圆角卡片 | accent=#4285f4 | 关卡片 | 低 |
| D23 | superset | 深色、荧光强调 | dark=true | 关深色 | 低 |
| D24 | metabase | 蓝白、简洁 | accent=#509ee3 | 一致 | 低 |
| D25 | grafana | 深灰底、黄绿线、面板边框 | bg=#111217, accent=#73bf69 | 关底色 | 低 |
| D26 | grafana-dark | 同上更暗版 | bg=#0b0c0e | 关底色 | 低 |
| D27 | kibana | 紫粉、深色 | accent=#f04e98 | 关深色 | 低 |
| D28 | datadog | 紫、深色、密集 | accent=#632ca6 | 关深色 | 低 |
| D29 | new-relic | 青绿、深色 | accent=#1ce783 | 关深色 | 低 |
| D30 | antv-g2 | 蓝、细线、圆点 | accent=#5b8ff9 | 一致 | 低 |
| D31 | r-shiny | 蓝白、模块卡片 | accent=#2c8cff | 关卡片 | 低 |
| D32 | jupyter | 白底、灰框、输出区 | border=#ddd | 保留框 | 低 |
| D33 | observable-plot | 极简、默认蓝 | bare, accent=#3b5bdb | 一致 | 低 |
| D34 | altair | Vega 系、灰框 | border=#ccc | 保留框 | 低 |
| D35 | bokeh | 蓝橙、可交互控件 | accent=#1f77b4 | 关控件 | 低 |
| D36 | holoviews | 蓝红、网格 | grid=true | 保留格 | 低 |
| D37 | panel | 蓝白、面板布局 | panel=true | 一致 | 低 |
| D38 | dash | 蓝白、回调控件 | accent=#119dff | 关控件 | 低 |
| D39 | streamlit | 红白、大圆角 | accent=#ff4b4b | 关圆角 | 低 |
| D40 | gradio | 橙白、输入区 | accent=#ff7c00 | 一致 | 低 |
| D41 | gnuplot | 白底、框线、点线 | box=on | 保留框 | 低 |
| D42 | origin | 白底、粗轴、图例框 | axis=bold | 一致 | 低 |
| D43 | sigmaplot | 白底、细线 | width=1 | 一致 | 低 |
| D44 | prism | 灰白、误差棒 | errbar=true | 关误差棒 | 低 |
| D45 | spss | 灰蓝、表格风 | table=true | 一致 | 低 |
| D46 | sas | 白底、蓝框、等宽 | mono, box | 保留框 | 低 |
| D47 | stata | 白底、蓝灰、简洁 | accent=#1a476f | 一致 | 低 |
| D48 | jmp | 白底、彩色分组 | group=true | 关分组 | 低 |
| D49 | minitab | 灰白、控制图风 | chart=control | 一致 | 低 |
| D50 | excel-pivot | 透视表：行标签+汇总 | pivot=true | 一致 | 低 |
| D51 | data-studio | 蓝白、圆角卡片 | accent=#4285f4 | 关卡片 | 低 |
| D52 | qlik | 绿灰、关联高亮 | accent=#009845 | 关高亮 | 低 |
| D53 | spotfire | 蓝橙、密集控件 | dense=true | 一致 | 低 |
| D54 | dundas | 蓝银、立体感 | elev=1 | 关立体 | 低 |
| D55 | devexpress | 蓝白、WinForms 风 | accent=#0078d7 | 一致 | 低 |
| D56 | telerik | 橙白、圆角 | accent=#ff6358 | 关圆角 | 低 |
| D57 | syncfusion | 蓝白、细轴 | accent=#0f6cbd | 一致 | 低 |
| D58 | fusioncharts | 蓝渐变、阴影 | grad=true | 关渐变 | 低 |
| D59 | amcharts | 多彩、粗轴 | axis=bold | 一致 | 低 |
| D60 | anychart | 蓝绿、圆角 | accent=#00bfa5 | 关圆角 | 低 |
| D61 | zingchart | 蓝紫、渐变 | grad=true | 关渐变 | 低 |
| D62 | highcharts-stock | 深色、K 线、导航条 | dark=true | 关深色 | 低 |
| D63 | tradingview | 深色、红绿、网格 | dark, candle | 关深色 | 低 |
| D64 | lightweight-charts | 极简深色、细线 | dark, thin | 关深色 | 低 |
| D65 | tradingvue | 深色、紧凑 | dark, tight | 关深色 | 低 |
| D66 | kendo-ui | 蓝白、扁平 | accent=#ff6358 | 一致 | 低 |
| D67 | wijmo | 蓝灰、精细 | accent=#0085ca | 一致 | 低 |
| D68 | ignite-ui | 蓝橙、密度高 | dense=true | 一致 | 低 |
| D69 | recharts | 蓝紫、圆角、轻阴影 | accent=#8884d8 | 关阴影 | 低 |
| D70 | victory | 紫红、细线 | accent=#c43a31 | 一致 | 低 |
| D71 | nivo | 多彩、圆角、柔和 | round=4 | 关圆角 | 低 |
| D72 | visx | 极简、无默认色 | bare | 一致 | 低 |
| D73 | react-chartjs | 柔色、圆角 | round=3 | 一致 | 低 |
| D74 | apexcharts | 蓝橙、渐变、动画多 | grad=true | 关渐变 | 低 |
| D75 | chartist | 紫灰、极简 | accent=#6c5ce7 | 一致 | 低 |
| D76 | c3 | 蓝橙、D3 风 | accent=#1f77b4 | 一致 | 低 |
| D77 | nvd3 | 蓝绿、老 D3 风 | accent=#2ca02c | 一致 | 低 |
| D78 | dimple | 蓝灰、简洁 | accent=#4a90d9 | 一致 | 低 |
| D79 | billboard-js | 蓝红、圆角 | accent=#1f77b4 | 一致 | 低 |
| D80 | frappe-charts | 紫粉、圆角、无轴 | round=4, bare | 关圆角 | 低 |
| D81 | uplot | 极快、深色、细线 | dark, thin | 关深色 | 低 |
| D82 | chartkick | 蓝红、Rails 风 | accent=#e74c3c | 一致 | 低 |
| D83 | roughviz | 手绘风（数据工具里的异类） | jitter=2 | 关抖动 | 中 |
| D84 | datawrapper | 灰白、克制的注释 | annot=true | 关注释 | 低 |
| D85 | flourish | 多彩、故事化 | story=true | 关故事 | 低 |
| D86 | infogram | 蓝紫、卡片 | card=true | 关卡片 | 低 |
| D87 | rawgraphs | 白底、极简 | bare | 一致 | 低 |
| D88 | vizzu | 蓝紫、变形动画 | morph=true | 关动画 | 低 |
| D89 | antv-g6 | 图分析：节点+边 | graph=true | 一致 | 低 |
| D90 | antv-l7 | 地理：地图+热力 | geo=true | 关地图 | 低 |

### 5.6 家族 E：终端与复古计算（120）

> 这一族与 termchart 的"母语平台"最贴合，降级成本最低，**应作为第一批交付**。

| # | 样式 | 视觉特征 | 关键参数 | 成本 |
|---|---|---|---|---|
| E01 | ansi-art | 16 色块、字符拼画 | palette=ansi16 | 低 |
| E02 | ascii-art | 纯 ASCII 字符密度 | charset=ascii | 低 |
| E03 | bbs | 复古 BBS：双线框、菜单 | box=double | 低 |
| E04 | dos | DOS：青字黑底、双线框 | fg=#00aaaa, box=double | 低 |
| E05 | turbo-vision | 蓝底灰框、菜单条 | bg=#0000aa, fg=#aaaaaa | 低 |
| E06 | norton-commander | 双面板、蓝底 | bg=#0000aa | 低 |
| E07 | dbase | 黄字蓝底、表格 | bg=#0000aa, fg=#ffff55 | 低 |
| E08 | lotus-123 | 绿字黑底、单元格 | fg=#00aa00 | 低 |
| E09 | wordperfect | 蓝底白字、状态行 | bg=#0000aa | 低 |
| E10 | cga | 4 色（青/品红/白/黑） | palette=cga4 | 低 |
| E11 | ega | 16 色 | palette=ega16 | 低 |
| E12 | vga | 256 色 | palette=vga256 | 低 |
| E13 | amber-monitor | 琥珀色单色 | fg=#ffb000 | 低 |
| E14 | green-phosphor | 绿色磷光 | fg=#33ff33 | 低 |
| E15 | vt100 | VT100：白字黑底、细框 | box=light | 低 |
| E16 | vt220 | 同上、更细字 | width=1 | 低 |
| E17 | xterm | xterm 默认 16 色 | palette=xterm | 低 |
| E18 | solarized-dark | 深青底、柔彩 | bg=#002b36, fg=#839496 | 低 |
| E19 | solarized-light | 米底、柔彩 | bg=#fdf6e3 | 低 |
| E20 | dracula | 紫黑底、粉绿 | bg=#282a36, accent=#ff79c6 | 低 |
| E21 | nord | 蓝灰、冷调 | bg=#2e3440 | 低 |
| E22 | gruvbox-dark | 暖棕底、橙黄 | bg=#282828, accent=#d79921 | 低 |
| E23 | gruvbox-light | 米黄底 | bg=#fbf1c7 | 低 |
| E24 | tokyo-night | 深蓝紫 | bg=#1a1b26 | 低 |
| E25 | catppuccin | 柔紫棕（Mocha） | bg=#1e1e2e | 低 |
| E26 | one-dark | 深灰蓝 | bg=#282c34 | 低 |
| E27 | monokai | 深灰、亮绿粉 | bg=#272822 | 低 |
| E28 | ayu | 深蓝灰 | bg=#0b0e14 | 低 |
| E29 | everforest | 深绿灰 | bg=#2d353b | 低 |
| E30 | rose-pine | 深紫粉 | bg=#191724 | 低 |
| E31 | kanagawa | 墨蓝、和风 | bg=#1f1f28 | 低 |
| E32 | material-theme | Material 深色 | bg=#263238 | 低 |
| E33 | night-owl | 深蓝夜 | bg=#011627 | 低 |
| E34 | github-dark | GitHub 深色 | bg=#0d1117 | 低 |
| E35 | github-light | GitHub 浅色 | bg=#ffffff | 低 |
| E36 | terminal-classic | 白字黑底、等宽 | fg=#cccccc | 低 |
| E37 | tty-green | 绿字黑底 | fg=#00ff00 | 低 |
| E38 | tty-amber | 琥珀字黑底 | fg=#ffb000 | 低 |
| E39 | commodore-64 | 蓝紫底、浅蓝字 | bg=#4040e0, fg=#a0a0ff | 低 |
| E40 | apple-ii | 黑底绿字、块字 | fg=#33ff33 | 低 |
| E41 | zx-spectrum | 黑底亮彩、8 色 | palette=zx8 | 低 |
| E42 | amiga | 蓝橙、Workbench | bg=#0055aa, accent=#ff8800 | 低 |
| E43 | c64-blue | C64 蓝底浅蓝 | bg=#4040e0 | 低 |
| E44 | trs-80 | 黑底白字、块状 | mono=true | 低 |
| E45 | teletext | 图文电视：双高块字、彩色 | blocks=true | 中 |
| E46 | monokai-pro | 深灰、亮橙粉 | bg=#2d2a2e | 低 |
| E47 | night-owl-light | 浅底、蓝橙 | bg=#fbfbfb | 低 |
| E48 | solarized-256 | Solarized 256 色版 | palette=sol256 | 低 |
| E49 | base16-ocean | 深蓝灰 | bg=#2b303b | 低 |
| E50 | base16-eighties | 深灰、暖调 | bg=#2d2d2d | 低 |
| E51 | base16-mocha | 暖褐 | bg=#3b3228 | 低 |
| E52 | base16-tomorrow | 中灰 | bg=#1d1f21 | 低 |
| E53 | base16-bright | 高对比深 | bg=#000000 | 低 |
| E54 | base16-default | 经典深灰 | bg=#181818 | 低 |
| E55 | base16-atelier | 米灰 | bg=#f5f5f5 | 低 |
| E56 | papercolor | 纸白 | bg=#eeeeee | 低 |
| E57 | iceberg | 冷蓝 | bg=#161821 | 低 |
| E58 | spacemacs | 深紫灰 | bg=#292b2e | 低 |
| E59 | zenburn | 低对比暖灰 | bg=#3f3f3f | 低 |
| E60 | selenized | 护眼米黄 | bg=#fbf3db | 低 |
| E61 | hybrid | 深蓝黑 | bg=#1d1f21 | 低 |
| E62 | oceanic-next | 深青 | bg=#1b2b34 | 低 |
| E63 | palenight | 淡紫蓝 | bg=#292d3e | 低 |
| E64 | horizon | 深棕紫 | bg=#1c1e26 | 低 |
| E65 | synthwave84 | 霓虹紫粉 | bg=#262335 | 中 |
| E66 | vitesse | 深灰、克制 | bg=#121212 | 低 |
| E67 | poimandres | 深蓝紫 | bg=#1b1e28 | 低 |
| E68 | cobalt2 | 深蓝、黄强调 | bg=#193549 | 低 |
| E69 | material-ocean | Material 深蓝 | bg=#0f111a | 低 |
| E70 | material-palenight | Material 紫 | bg=#292d3e | 低 |
| E71 | shades-of-purple | 深紫、亮青 | bg=#1e1e3f | 低 |
| E72 | snazzy | 深灰、亮粉绿 | bg=#282a36 | 低 |
| E73 | wildlife | 深绿灰 | bg=#202020 | 低 |
| E74 | moonlight | 深蓝紫 | bg=#1e2030 | 低 |
| E75 | everblush | 暖深灰 | bg=#141b1e | 低 |
| E76 | melange | 暖褐深 | bg=#292522 | 低 |
| E77 | rose-pine-moon | 深紫 | bg=#232136 | 低 |
| E78 | rose-pine-dawn | 浅粉 | bg=#faf4ed | 低 |
| E79 | catppuccin-latte | 浅米 | bg=#eff1f5 | 低 |
| E80 | catppuccin-frappe | 中灰紫 | bg=#303446 | 低 |
| E81 | catppuccin-macchiato | 深紫灰 | bg=#24273a | 低 |
| E82 | tokyo-night-storm | 深蓝紫 | bg=#24283b | 低 |
| E83 | tokyo-night-light | 浅蓝白 | bg=#d5d6db | 低 |
| E84 | kanagawa-lotus | 浅米和风 | bg=#f2ecbc | 低 |
| E85 | kanagawa-dragon | 深墨 | bg=#181616 | 低 |
| E86 | gruvbox-material | 暖棕、柔化 | bg=#282828 | 低 |
| E87 | everforest-light | 浅绿灰 | bg=#fdf6e3 | 低 |
| E88 | ayu-mirage | 深蓝灰 | bg=#1f2430 | 低 |
| E89 | ayu-light | 浅灰白 | bg=#fafafa | 低 |
| E90 | one-light | 浅灰 | bg=#fafafa | 低 |
| E91 | one-half | 中灰 | bg=#282c34 | 低 |
| E92 | github-dimmed | 深灰蓝 | bg=#22272e | 低 |
| E93 | github-dark-hc | 高对比黑 | bg=#0a0c10 | 低 |
| E94 | xcode-dark | 深灰蓝 | bg=#1f1f24 | 低 |
| E95 | xcode-light | 白底 | bg=#ffffff | 低 |
| E96 | vscode-dark-plus | 深灰 | bg=#1e1e1e | 低 |
| E97 | vscode-light-plus | 白底 | bg=#ffffff | 低 |
| E98 | sublime-monokai | 深灰、橙 | bg=#272822 | 低 |
| E99 | atom-one-dark | 深灰蓝 | bg=#282c34 | 低 |
| E100 | notepad-plus | 白底、经典 | bg=#ffffff | 低 |
| E101 | vim-default | 黑底、绿字 | fg=#00ff00 | 低 |
| E102 | emacs-default | 白底、黑字 | bg=#ffffff | 低 |
| E103 | nano-default | 白底、反白标题 | reverse-title | 低 |
| E104 | midnight-commander | 蓝底双面板 | bg=#0000aa | 低 |
| E105 | dos-norton | 蓝底、黄字 | bg=#0000aa, fg=#ffff55 | 低 |
| E106 | pc-bios | 黑底、灰白、块字 | mono=true | 低 |
| E107 | commodore-vic20 | 白底、蓝字 | bg=#ffffff, fg=#0000aa | 低 |
| E108 | atari-st | 白底、黑字、高对比 | contrast=1.6 | 低 |
| E109 | amstrad-cpc | 黑底、四色 | palette=cpc4 | 低 |
| E110 | msx | 黑底、蓝白 | bg=#000000 | 低 |
| E111 | sharp-x1 | 黑底、青字 | fg=#00aaaa | 低 |
| E112 | nec-pc98 | 黑底、16 色 | palette=pc98 | 低 |
| E113 | fm-towns | 深蓝、精细 | bg=#000040 | 低 |
| E114 | xterm-256 | 标准 256 色 | palette=xterm256 | 低 |
| E115 | linux-console | 黑底、灰白、块字 | mono=true | 低 |
| E116 | freebsd-console | 黑底、白字 | fg=#ffffff | 低 |
| E117 | openbsd-console | 黑底、黄字 | fg=#ffff00 | 低 |
| E118 | sun-console | 黑底、灰 | fg=#cccccc | 低 |
| E119 | sgi-irix | 深蓝、青 | bg=#000060 | 低 |
| E120 | hpux-console | 黑底、白、细框 | box=light | 低 |

### 5.7 家族 F：现代 UI 设计语言（90）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| F01 | material-design | 阴影层次、圆角、主色 | elev=2, radius=4 | 关阴影 | 低 |
| F02 | material-you | 大圆角、柔和色、动态色 | radius=16, tonal | 关圆角 | 低 |
| F03 | fluent | 亚克力、深度、光感 | acrylic=true | 关亚克力 | 中 |
| F04 | fluent-2 | 更扁平、更轻 | elev=1 | 关阴影 | 低 |
| F05 | human-interface | 大留白、SF 字体感、细线 | serif=false, gap=2 | 一致 | 低 |
| F06 | carbon | IBM：网格严格、蓝色 | grid=8, accent=#0f62fe | 保留网格 | 低 |
| F07 | polaris | Shopify：绿、圆角、卡片 | accent=#008060 | 关卡片 | 低 |
| F08 | ant-design | 蓝、细边框、表头灰 | accent=#1890ff | 一致 | 低 |
| F09 | element | 蓝、圆角、浅灰 | accent=#409eff | 一致 | 低 |
| F10 | chakra | 紫、圆角、focus ring | accent=#319795 | 关环 | 低 |
| F11 | tailwind | 中性灰、无阴影、紧凑 | gray, flat | 一致 | 低 |
| F12 | bootstrap | 蓝、圆角、卡片阴影 | accent=#0d6efd | 关阴影 | 低 |
| F13 | foundation | 蓝灰、网格 | accent=#1779ba | 一致 | 低 |
| F14 | bulma | 青、圆角、轻 | accent=#00d1b2 | 一致 | 低 |
| F15 | semantic-ui | 蓝、柔和阴影 | accent=#2185d0 | 关阴影 | 低 |
| F16 | atlassian | 蓝、紧凑、卡片 | accent=#0052cc | 一致 | 低 |
| F17 | salesforce-lightning | 蓝、圆角、白卡片 | accent=#0176d3 | 关卡片 | 低 |
| F18 | microsoft-fluent | 同 fluent，Win11 版 | acrylic=light | 关亚克力 | 低 |
| F19 | ibm-carbon | 同 carbon，深色版 | dark=true | 关深色 | 低 |
| F20 | govuk | 英国政府：黑黄、无圆角、粗字 | accent=#ffdd00 | 一致 | 低 |
| F21 | uswds | 美国政府：蓝、简洁 | accent=#005ea2 | 一致 | 低 |
| F22 | australian-gov | 澳政府：深蓝金 | accent=#ffcd00 | 一致 | 低 |
| F23 | material-3 | M3：大圆角、tonal 色 | radius=20 | 关圆角 | 低 |
| F24 | base-web | Uber：黑白、紧凑 | mono, tight | 一致 | 低 |
| F25 | spectrum | Adobe：灰、精细 | gray=fine | 一致 | 低 |
| F26 | primer | GitHub：灰、蓝、圆角 | accent=#0969da | 一致 | 低 |
| F27 | gestalt | Pinterest：红、圆角 | accent=#e60023 | 关圆角 | 低 |
| F28 | everest | 灰白、极简 | flat=true | 一致 | 低 |
| F29 | news-kit | 新闻风：标题粗、留白 | hero=bold | 一致 | 低 |
| F30 | thread | 细线、灰阶、克制 | line=1 | 一致 | 低 |
| F31 | material-1 | 纸片、阴影、主色 | elev=2 | 关阴影 | 低 |
| F32 | material-2 | 更强阴影、圆角 | elev=3, radius=4 | 关阴影 | 低 |
| F33 | material-3-expressive | 大圆角、动态色、弹性 | radius=24, spring | 关弹性 | 低 |
| F34 | fluent-1 | 亚克力、光感 | acrylic=true | 关亚克力 | 中 |
| F35 | fluent-2 | 更轻、更扁平 | acrylic=light | 关亚克力 | 低 |
| F36 | windows-11 | 圆角、云母、居中 | mica=true | 关云母 | 低 |
| F37 | macos-big-sur | 大圆角、半透明侧栏 | blur=6 | 关模糊 | 中 |
| F38 | macos-sonoma | 更深模糊、柔和 | blur=8 | 关模糊 | 中 |
| F39 | ios-17 | 大圆角、SF 字体感 | radius=12 | 关圆角 | 低 |
| F40 | ipados | 分栏、悬浮 | split=true | 一致 | 低 |
| F41 | watchos | 黑底、圆环、紧凑 | ring=true | 关圆环 | 低 |
| F42 | tvos | 大图、暗底、焦点放大 | focus=big | 关焦点 | 低 |
| F43 | visionos | 玻璃、深度、悬浮 | glass=true | 关玻璃 | 中 |
| F44 | carbon-v10 | IBM 网格严格、蓝 | grid=8 | 保留格 | 低 |
| F45 | carbon-v11 | 同上、更轻 | grid=8, light | 保留格 | 低 |
| F46 | carbon-ibm-com | 品牌页版式 | hero=true | 一致 | 低 |
| F47 | polaris-v12 | 绿、卡片、圆角 | accent=#008060 | 关卡片 | 低 |
| F48 | polaris-v13 | 同上、新色 | accent=#1a1a1a | 一致 | 低 |
| F49 | antd-4 | 蓝、细边、表头灰 | accent=#1890ff | 一致 | 低 |
| F50 | antd-5 | 圆角更大、token 化 | radius=6 | 一致 | 低 |
| F51 | antd-mobile | 移动端、紧凑 | tight=true | 一致 | 低 |
| F52 | element-plus | 蓝、圆角、白卡 | accent=#409eff | 关卡片 | 低 |
| F53 | element-ui | 同上老版 | accent=#409eff | 一致 | 低 |
| F54 | arco-design | 蓝、干净、细线 | accent=#165dff | 一致 | 低 |
| F55 | semi-design | 蓝、圆角、轻阴影 | accent=#0064fa | 关阴影 | 低 |
| F56 | tdesign | 蓝、稳重 | accent=#0052d9 | 一致 | 低 |
| F57 | nutui | 红橙、移动、圆角 | accent=#fa2c19 | 关圆角 | 低 |
| F58 | vant | 绿、移动、轻 | accent=#07c160 | 一致 | 低 |
| F59 | chakra-v2 | 青、圆角、focus ring | accent=#319795 | 关环 | 低 |
| F60 | chakra-v3 | 同上、token 化 | accent=#319795 | 一致 | 低 |
| F61 | mantine | 蓝、密集、圆角 | accent=#228be6 | 一致 | 低 |
| F62 | mui-joy | 灰、克制、圆角 | accent=#0b6bcb | 一致 | 低 |
| F63 | base-web | 黑白、紧凑 | mono=true | 一致 | 低 |
| F64 | spectrum-v2 | Adobe 灰、精细 | gray=fine | 一致 | 低 |
| F65 | primer-v2 | GitHub 灰蓝 | accent=#0969da | 一致 | 低 |
| F66 | primer-brand | 品牌页、大标题 | hero=true | 一致 | 低 |
| F67 | gestalt | Pinterest 红、圆角 | accent=#e60023 | 关圆角 | 低 |
| F68 | evergreen | 绿、轻、卡片 | accent=#0a7a5a | 关卡片 | 低 |
| F69 | blueprint | Palantir 蓝、密集 | accent=#137cbd | 一致 | 低 |
| F70 | fluent-react-v9 | 同上、组件化 | accent=#0078d4 | 一致 | 低 |
| F71 | fast | 中性、可主题化 | neutral=true | 一致 | 低 |
| F72 | fast-element | 同上、Web Components | neutral=true | 一致 | 低 |
| F73 | vaadin | 蓝、企业风 | accent=#1676f3 | 一致 | 低 |
| F74 | vaadin-lumo | 同上、Lumo 主题 | accent=#1676f3 | 一致 | 低 |
| F75 | patternfly | 红蓝、企业、密集 | dense=true | 一致 | 低 |
| F76 | patternfly-v5 | 同上、更轻 | light=true | 一致 | 低 |
| F77 | clarity | VMware 蓝、清晰 | accent=#0072a3 | 一致 | 低 |
| F78 | clarity-core | 同上、Core 版 | accent=#0072a3 | 一致 | 低 |
| F79 | slds-2 | Salesforce 蓝、圆角 | accent=#0176d3 | 关圆角 | 低 |
| F80 | slds-1 | 同上老版 | accent=#0070d2 | 一致 | 低 |
| F81 | uswds-2 | 美国政府蓝 | accent=#005ea2 | 一致 | 低 |
| F82 | uswds-3 | 同上、新版 | accent=#005ea2 | 一致 | 低 |
| F83 | govuk-v5 | 黑黄、无圆角、粗字 | accent=#ffdd00 | 一致 | 低 |
| F84 | govuk-v6 | 同上、微调 | accent=#ffdd00 | 一致 | 低 |
| F85 | nhs-uk | 蓝白、清晰、可访问 | accent=#005eb8 | 一致 | 低 |
| F86 | apple-hig-2024 | 大留白、SF、柔和 | gap=3 | 一致 | 低 |
| F87 | samsung-one-ui | 圆角、柔和、动态色 | radius=20 | 关圆角 | 低 |
| F88 | xiaomi-hyperos | 圆角、浅色、流畅 | radius=16 | 关圆角 | 低 |
| F89 | harmonyos | 卡片、圆角、分布式感 | card=true | 关卡片 | 低 |
| F90 | oppo-coloros | 圆角、渐变、轻 | grad=light | 关渐变 | 低 |

### 5.8 家族 G：设计运动与亚文化（80）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| G01 | bauhaus | 三原色、几何、粗线 | red/blue/yellow, circle | 关色彩 | 中 |
| G02 | swiss | 网格严格、无衬线、左对齐 | grid=strict | 保留网格 | 低 |
| G03 | de-stijl | 红黄蓝+黑线 | mondrian | 关色彩 | 中 |
| G04 | constructivism | 红黑、斜线、粗字 | diagonal=true | 关斜线 | 中 |
| G05 | art-deco | 金色、对称、装饰线 | gold, sym=true | 关金色 | 中 |
| G06 | art-nouveau | 曲线、花卉、柔色 | curve=floral | 关曲线 | 高 |
| G07 | bauhaus-poster | 大字、几何块、强对比 | hero=big | 一致 | 低 |
| G08 | memphis | 高饱和撞色、几何乱序 | clash=true | 关撞色 | 中 |
| G09 | postmodern | 拼贴、引用、反规则 | mix=true | 关拼贴 | 中 |
| G10 | grunge | 脏、噪点、撕边 | tex=grunge | 关纹理 | 中 |
| G11 | punk | 手剪字、黑白红 | cut=true | 关剪字 | 中 |
| G12 | zine-punk | 复印拼贴、错位 | misreg=true | 关错位 | 中 |
| G13 | vaporwave | 粉紫渐变、网格地平线 | grad=pinkpurple, grid | 关渐变 | 中 |
| G14 | cyberpunk | 霓虹青紫、扫描线 | neon, scanline | 关霓虹 | 中 |
| G15 | y2k | 金属渐变、圆润、闪光 | chrome=true | 关金属 | 中 |
| G16 | synthwave | 紫粉、落日、条纹 | sunset, stripes | 关渐变 | 中 |
| G17 | outrun | 同 synthwave，更硬 | hard=true | 关渐变 | 低 |
| G18 | retrowave | 同 synthwave，更柔 | soft=true | 关渐变 | 低 |
| G19 | acid-graphics | 荧光绿、扭曲字、噪点 | acid=true | 关扭曲 | 中 |
| G20 | anti-design | 故意丑、错位、杂乱 | chaos | 关错位 | 低 |
| G21 | brutalist-web | 大粗字、无样式、黑白 | raw=true | 一致 | 低 |
| G22 | neo-brutalism | 粗黑边、亮色块、硬阴影 | border=3, shadow=hard | 关阴影 | 低 |
| G23 | ugly-chic | 丑得时髦：撞色+错版 | mix=true | 关撞色 | 中 |
| G24 | maximalism | 满：纹理叠纹理、色多 | dense=true | 关纹理 | 高 |
| G25 | minimalism | 极简：少色、多留白 | gap=3, muted | 一致 | 低 |
| G26 | swiss-punk | 瑞士网格 + 朋克反色 | grid+clash | 关撞色 | 中 |
| G27 | new-wave | 80 年代新浪潮：渐变+几何 | grad, geo | 关渐变 | 中 |
| G28 | low-fi | 低保真：模糊、噪点、暖色 | blur=1, noise=0.2 | 关噪点 | 低 |
| G29 | hi-fi | 高保真：锐利、精确 | sharp=true | 一致 | 低 |
| G30 | retro-80s | 80 年代：粉蓝、斜纹 | 80s=true | 关斜纹 | 低 |
| G31 | bauhaus-1919 |  Weimar：手工艺+几何 | craft=true | 关手工艺 | 中 |
| G32 | bauhaus-1923 | 展览风格：三原色+粗线 | primary, thick | 关色彩 | 中 |
| G33 | de-stijl-1917 | 蒙德里安：黑格+三原色 | mondrian | 关色彩 | 中 |
| G34 | constructivism-1920 | 红黑斜线、粗字 | diagonal=true | 关斜线 | 中 |
| G35 | suprematism | 黑方块、白底、极少 | square=true | 一致 | 低 |
| G36 | russian-avant-garde | 构成+摄影拼贴 | collage=true | 关拼贴 | 中 |
| G37 | dada | 荒诞拼贴、错位 | chaos=true | 关拼贴 | 中 |
| G38 | surrealism | 梦境、非逻辑并置 | dream=true | 关并置 | 中 |
| G39 | art-deco-1925 | 金黑、几何、对称 | gold, sym | 关金色 | 中 |
| G40 | art-deco-1930 | 流线、阶梯、铬 | chrome, step | 关铬 | 中 |
| G41 | streamline-moderne | 流线型、水平线 | stream=true | 关流线 | 中 |
| G42 | art-nouveau-1890 | 曲线、花卉、柔色 | floral=true | 关曲线 | 高 |
| G43 | vienna-secession | 几何+装饰、金 | gold, geo | 关金色 | 中 |
| G44 | arts-and-crafts | 手工艺、木刻感 | craft=true | 关纹理 | 中 |
| G45 | pre-raphaelite | 细密、饱和、叙事 | dense=true | 关饱和 | 高 |
| G46 | impressionism | 短笔触、光色 | stroke=short | 关笔触 | 高 |
| G47 | pointillism | 点彩、色点混合 | dots=true | 关点 | 高 |
| G48 | fauvism | 野兽派：高饱和撞色 | clash=true | 关撞色 | 中 |
| G49 | cubism | 立体主义：多视角碎片 | facet=true | 关碎片 | 高 |
| G50 | futurism | 速度线、动感 | speedline=true | 关速度线 | 中 |
| G51 | vorticism | 硬边、机械感 | hard=true | 一致 | 中 |
| G52 | op-art | 视错觉、波纹 | wave=true | 关波纹 | 中 |
| G53 | pop-art | 波普：网点+平色+重复 | halftone, repeat | 关网点 | 中 |
| G54 | photorealism | 照片级、细节 | detail=high | 关细节 | 高 |
| G55 | minimalism-1960s | 极少、白底、几何 | bare=true | 一致 | 低 |
| G56 | conceptual-art | 文字为主、观念 | text=true | 一致 | 低 |
| G57 | postmodern-1980s | 引用、拼贴、反规则 | mix=true | 关拼贴 | 中 |
| G58 | memphis-1981 | 撞色几何、波浪、圆点 | clash, wave | 关撞色 | 中 |
| G59 | new-wave-1980s | 渐变+几何+网格 | grad, grid | 关渐变 | 中 |
| G60 | grunge-1990s | 脏、撕边、噪点 | tex=grunge | 关纹理 | 中 |
| G61 | britpop | 米字旗色、拼贴 | flag=true | 关拼贴 | 中 |
| G62 | y2k-2000 | 金属、圆润、闪光 | chrome=true | 关金属 | 中 |
| G63 | frutiger-aero | 玻璃、水感、蓝绿 | glass=true | 关玻璃 | 中 |
| G64 | mcbling | 亮粉、闪片、夸张 | pink, sparkle | 关闪光 | 中 |
| G65 | vaporwave-2010 | 粉紫、网格、日文 | grad, grid | 关渐变 | 中 |
| G66 | synthwave | 紫粉、落日、条纹 | sunset=true | 关渐变 | 中 |
| G67 | outrun | 更硬的 synthwave | hard=true | 关渐变 | 低 |
| G68 | cyberpunk-1980s | 霓虹、雨夜、故障 | neon, glitch | 关霓虹 | 中 |
| G69 | cyberpunk-2020 | 同上、更精细 | neon, detail | 关霓虹 | 中 |
| G70 | steampunk | 铜、齿轮、蒸汽 | brass, gear | 关齿轮 | 中 |
| G71 | dieselpunk | 钢铁、铆钉、灰 | steel=true | 关铆钉 | 中 |
| G72 | solarpunk | 绿、阳光、有机 | green, sun | 关阳光 | 中 |
| G73 | biopunk | 有机、湿润、暗绿 | organic=true | 关有机 | 中 |
| G74 | nanopunk | 微观、网格、银 | micro=true | 关网格 | 中 |
| G75 | brutalist-web | 大粗字、无样式、黑白 | raw=true | 一致 | 低 |
| G76 | neo-brutalism | 粗黑边、亮色、硬阴影 | border=3, hard | 关阴影 | 低 |
| G77 | anti-design | 故意丑、错位 | chaos=true | 关错位 | 低 |
| G78 | maximalism | 满：纹理叠纹理 | dense=true | 关纹理 | 高 |
| G79 | acid-graphics | 荧光绿、扭曲、噪点 | acid=true | 关扭曲 | 中 |
| G80 | corporate-memphis | 大色块人形、扁平 | flat, blob | 关色块 | 低 |

### 5.9 家族 H：东方与传统（80）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| H01 | ink-wash | 水墨：墨分五色、晕染 | tex=wash, ink=5 | 关晕染 | 高 |
| H02 | shanshui | 山水：远淡近浓、留白 | depth=true | 关层次 | 高 |
| H03 | gongbi | 工笔：细线、敷色 | line=fine, fill | 关敷色 | 高 |
| H04 | xieyi | 写意：简笔、墨块 | loose=true | 关墨块 | 中 |
| H05 | seal | 篆刻：朱红印、方框 | accent=#c0392b, box=thick | 关红色 | 低 |
| H06 | calligraphy | 书法：粗细变化、飞白 | taper=true | 关飞白 | 中 |
| H07 | ukiyo-e | 浮世绘：平面色块、粗轮廓 | flat, outline=2, wave | 关色块 | 高 |
| H08 | sumi-e | 日本水墨：更简 | loose=true | 关墨 | 中 |
| H09 | kanji-print | 汉字活字：宋体、竖排 | vertical=true | 关竖排 | 低 |
| H10 | woodblock-jp | 日本木版：和纸、淡彩 | tex=washi | 关纹理 | 中 |
| H11 | dunhuang | 敦煌壁画：土红、矿物色 | palette=earth | 关矿物色 | 高 |
| H12 | blue-white-porcelain | 青花瓷：白底钴蓝、缠枝纹 | bg=#f8f8f0, accent=#1a4a8a | 关纹样 | 中 |
| H13 | celadon | 青瓷：青绿釉、开片 | bg=#a8c8b8, crackle | 关开片 | 中 |
| H14 | lacquer | 漆器：黑底朱纹、光泽 | bg=#1a1a1a, accent=#b03030 | 关光泽 | 中 |
| H15 | paper-cut | 剪纸：红色镂空、锯齿边 | accent=#d02020, cut | 关镂空 | 中 |
| H16 | shadow-puppet | 皮影：牛皮色、关节线 | tan, joint | 关关节 | 中 |
| H17 | new-year-print | 年画：大红大绿、吉祥纹 | vivid, pattern | 关纹样 | 中 |
| H18 | thangka | 唐卡：金线、矿物色、繁复 | gold, dense | 关金线 | 高 |
| H19 | batik | 蜡染：蓝白、冰裂纹 | indigo, crackle | 关裂纹 | 中 |
| H20 | tie-dye | 扎染：晕圈、不规则 | rings=true | 关晕圈 | 中 |
| H21 | korean-minhwa | 韩国民画：粗拙、鲜艳 | naive=true | 关鲜艳 | 中 |
| H22 | persian-miniature | 波斯细密画：金箔、密线 | gold, fine | 关金箔 | 高 |
| H23 | mughal | 莫卧儿：对称花园、细密 | sym, fine | 关细密 | 高 |
| H24 | ottoman | 奥斯曼：郁金香纹、绿金 | tulip, green-gold | 关纹样 | 高 |
| H25 | byzantine | 拜占庭：金底、马赛克 | mosaic=true | 关马赛克 | 高 |
| H26 | 青绿山水 | 石青石绿、勾金边 | mineral=green | 关矿色 | 高 |
| H27 | 浅绛山水 | 赭石淡彩、墨骨 | ochre=true | 关淡彩 | 高 |
| H28 | 界画 | 界尺直线、楼阁 | ruler=true | 一致 | 中 |
| H29 | 白描 | 纯线、无皴染 | line-only | 一致 | 中 |
| H30 | 泼墨 | 大块墨、偶发 | splash=true | 关泼墨 | 高 |
| H31 | 指画 | 指痕、粗拙 | finger=true | 关指痕 | 中 |
| H32 | 壁画敦煌 | 土壁、矿物色、剥落 | bg=#c8a878, peel | 关剥落 | 高 |
| H33 | 壁画永乐宫 | 重彩、铁线描 | heavy-color | 关重彩 | 高 |
| H34 | 年画杨柳青 | 木版套色、娃娃 | woodblock, vivid | 关套色 | 中 |
| H35 | 年画桃花坞 | 同上、更艳 | vivid=true | 关艳色 | 中 |
| H36 | 木版水印 | 水墨套印、层次 | wash-print | 关层次 | 高 |
| H37 | 十竹斋 | 饾版拱花、精细 | fine=true | 关精细 | 高 |
| H38 | 饾版 | 分版套色 | multi-block | 关套色 | 高 |
| H39 | 拱花 | 凹凸压印、无墨 | emboss=true | 关浮雕 | 中 |
| H40 | 笺纸 | 淡雅、花笺 | pale, floral | 关花笺 | 低 |
| H41 | 扇面 | 弧形构图、留白 | arc=true | 关弧形 | 中 |
| H42 | 册页 | 小尺幅、对开 | small=true | 一致 | 低 |
| H43 | 长卷 | 横长构图、连续 | scroll=true | 关连续 | 中 |
| H44 | 屏风 | 多扇、分段 | panel=6 | 一致 | 中 |
| H45 | 碑帖 | 黑底白字、拓痕 | invert=true | 一致 | 中 |
| H46 | 拓片 | 纸纹、墨浓淡 | tex=rubbing | 关纹理 | 中 |
| H47 | 印章朱文 | 红字白底、方框 | seal=zhu | 关红 | 低 |
| H48 | 印章白文 | 白字红底 | seal=bai | 关红 | 低 |
| H49 | 篆书 | 圆转、对称 | round=true | 关圆转 | 中 |
| H50 | 隶书 | 蚕头燕尾、扁方 | flat=true | 关燕尾 | 中 |
| H51 | 楷书 | 端正、提按 | upright=true | 关提按 | 中 |
| H52 | 行书 | 连笔、流动 | flow=true | 关连笔 | 中 |
| H53 | 草书 | 极简、连绵 | cursive=true | 关连绵 | 高 |
| H54 | 瘦金体 | 瘦硬、锋锐 | thin, sharp | 关锋锐 | 中 |
| H55 | 颜体 | 宽博、厚重 | heavy=true | 一致 | 中 |
| H56 | 柳体 | 骨力、清劲 | lean=true | 一致 | 中 |
| H57 | 欧体 | 险峻、严谨 | strict=true | 一致 | 中 |
| H58 | 赵体 | 圆润、流畅 | round=true | 一致 | 中 |
| H59 | 日本琳派 | 金箔、装饰、花木 | gold, floral | 关金箔 | 高 |
| H60 | 日本狩野派 | 汉画、水墨、屏风 | sumi, panel | 关屏风 | 高 |
| H61 | 浮世绘美人画 | 细线、平面、服饰纹 | flat, pattern | 关纹样 | 高 |
| H62 | 浮世绘风景 | 蓝、波纹、远近 | blue, wave | 关波纹 | 高 |
| H63 | 浮世绘役者 | 夸张表情、粗线 | bold=true | 一致 | 高 |
| H64 | 日本剧画 | 写实、强对比、网点 | contrast=1.5 | 关网点 | 中 |
| H65 | 日本少女漫画 | 大眼睛、花卉背景、柔线 | soft, floral | 关花卉 | 中 |
| H66 | 韩国民画册架图 | 书籍陈列、平面 | flat, book | 关书籍 | 中 |
| H67 | 韩国民画文字图 | 汉字构图、吉祥 | text-art | 关文字 | 中 |
| H68 | 波斯细密画帖木儿 | 金箔、密线、平面 | gold, fine | 关金箔 | 高 |
| H69 | 波斯细密画萨法维 | 同上、更柔 | soft=true | 关金箔 | 高 |
| H70 | 印度细密画 | 艳色、金、叙事 | vivid, gold | 关金色 | 高 |
| H71 | 西藏唐卡彩唐 | 矿物色、金线、繁复 | dense, gold | 关金线 | 高 |
| H72 | 西藏唐卡金唐 | 金底、红线 | gold-bg, red-line | 关金底 | 高 |
| H73 | 西藏唐卡黑唐 | 黑底、金线 | bg=#111, gold | 关金线 | 高 |
| H74 | 东南亚蜡染 | 蓝棕、蜡裂纹 | indigo, crackle | 关裂纹 | 中 |
| H75 | 非洲泥布 | 土色、几何、手绘 | earth, geo | 关几何 | 中 |
| H76 | 伊斯兰几何纹 | 八角星、无限重复 | tessellate=true | 关重复 | 高 |
| H77 | 伊斯兰书法纹 | 库法体、几何化 | kufic=true | 关字体 | 高 |
| H78 | 拜占庭马赛克 | 小块、金底、圣像 | mosaic, gold | 关马赛克 | 高 |
| H79 | 哥特彩窗 | 铅条、饱和玻璃 | lead=true, vivid | 关铅条 | 高 |
| H80 | 凯尔特结 | 交织带、无始无终 | knot=true | 关交织 | 高 |

### 5.10 家族 I：现代网页/品牌风格（60）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| I01 | neumorphism | 新拟态：同色浮雕、双向阴影 | shadow=dual, bg=#e0e5ec | 关阴影 | 中 |
| I02 | glassmorphism | 玻璃：半透明+模糊+细边 | blur=8, **density_gain=0.3**（cell 域无 alpha） | 关模糊 | 中 |
| I03 | claymorphism | 黏土：大圆角+内阴影 | radius=24, shadow=inner | 关阴影 | 中 |
| I04 | skeuomorphism | 拟物：纹理+高光+阴影 | tex=leather | 关纹理 | 高 |
| I05 | flat | 扁平：无阴影、纯色 | flat=true | 一致 | 低 |
| I06 | semi-flat | 半扁平：轻阴影 | elev=1 | 关阴影 | 低 |
| I07 | material-flat | 材料扁平：色块层级 | tonal=true | 关色块 | 低 |
| I08 | aurora | 极光：流动渐变背景 | grad=flow | 关渐变 | 中 |
| I09 | bento | 便当盒：格子布局、圆角 | grid=bento, radius=12 | 保留格子 | 低 |
| I10 | gradient-mesh | 网格渐变：多色柔和 | mesh=true | 关渐变 | 中 |
| I11 | duotone | 双色调：两色映射 | duo=true | 关双色 | 低 |
| I12 | monochrome | 单色：一色深浅 | mono=true | 一致 | 低 |
| I13 | high-contrast | 高对比：黑白、粗线 | contrast=2, width=2 | 一致 | 低 |
| I14 | dark-mode | 暗色：深底浅字 | bg=#121212 | 关底色 | 低 |
| I15 | light-mode | 亮色：白底黑字 | bg=#ffffff | 一致 | 低 |
| I16 | pastel | 粉彩：低饱和柔色 | muted, soft | 关色 | 低 |
| I17 | neon | 霓虹：高饱和+发光 | glow=true | 关发光 | 中 |
| I18 | iridescent | 虹彩：角度变色 | shift=true | 关变色 | 中 |
| I19 | holographic | 全息：金属渐变+闪 | holo=true | 关全息 | 中 |
| I20 | chrome | 铬金属：高反光渐变 | chrome=true | 关金属 | 中 |
| I21 | liquid | 液态：流动形状 | flow=true | 关流动 | 高 |
| I22 | grain | 颗粒：细噪点叠加 | grain=0.15 | 关颗粒 | 低 |
| I23 | noise | 噪点：更明显 | grain=0.3 | 关噪点 | 低 |
| I24 | scanline | 扫描线：横线纹理 | scanline=2 | 关纹理 | 低 |
| I25 | crt | CRT：弯曲+扫描线+光晕 | curve=true, scanline | 关弯曲 | 中 |
| I26 | neubrutalism | 粗黑边+亮色+硬投影 | border=3, hard | 关阴影 | 低 |
| I27 | glass-dark | 深色玻璃、模糊 | blur=8, dark | 关模糊 | 中 |
| I28 | frosted | 磨砂、低透明 | blur=12 | 关模糊 | 中 |
| I29 | liquid-glass | 液态玻璃、折射 | refract=true | 关折射 | 高 |
| I30 | soft-ui | 柔光、浅阴影 | soft=true | 关阴影 | 低 |
| I31 | clay-dark | 黏土暗色版 | clay=true, dark | 关黏土 | 中 |
| I32 | 3d-illustration | 立体插画、柔和光 | 3d=true | 关立体 | 高 |
| I33 | isometric-3d | 等距立体、色块 | iso=true | 关等距 | 中 |
| I34 | gradient-border | 渐变描边 | border=grad | 关渐变 | 低 |
| I35 | gradient-text | 渐变文字 | text=grad | 关渐变 | 低 |
| I36 | mesh-blob | 网格渐变团块 | blob=true | 关渐变 | 中 |
| I37 | noise-gradient | 噪点渐变 | noise=0.2 | 关噪点 | 低 |
| I38 | grain-gradient | 颗粒渐变 | grain=0.15 | 关颗粒 | 低 |
| I39 | duotone-dark | 双色暗调 | duo=dark | 关双色 | 低 |
| I40 | duotone-warm | 双色暖调 | duo=warm | 关双色 | 低 |
| I41 | mono-blue | 单色蓝 | mono=blue | 一致 | 低 |
| I42 | mono-green | 单色绿 | mono=green | 一致 | 低 |
| I43 | high-key | 高调：亮、低对比 | bright=true | 一致 | 低 |
| I44 | low-key | 低调：暗、高对比 | dark=true | 一致 | 低 |
| I45 | editorial-serif | 编辑风：大衬线标题 | serif=big | 一致 | 低 |
| I46 | editorial-sans | 编辑风：无衬线 | sans=big | 一致 | 低 |
| I47 | brutal-saas | SaaS 粗野：黑边+大字号 | border=2 | 关边框 | 低 |
| I48 | stripe-like | 紫蓝渐变、精细 | grad=stripe | 关渐变 | 低 |
| I49 | linear-like | 深色、细线、紫 | dark, purple | 关深色 | 低 |
| I50 | vercel-like | 黑白、极简、几何 | mono, geo | 一致 | 低 |
| I51 | notion-like | 白底、衬线、克制 | bg=#fff, serif | 一致 | 低 |
| I52 | figma-like | 多彩、圆角、工具感 | round=8 | 关圆角 | 低 |
| I53 | framer-like | 黑底、动效感 | dark, motion | 关深色 | 低 |
| I54 | arc-like | 渐变、圆润、活泼 | grad, round | 关渐变 | 低 |
| I55 | raycast-like | 深色、红橙强调 | dark, accent=#ff6363 | 关深色 | 低 |
| I56 | superhuman-like | 深紫、快速感 | dark, purple | 关深色 | 低 |
| I57 | retool-like | 深灰、密集、紫 | dark, dense | 关深色 | 低 |
| I58 | dashboard-dark | 深色看板、卡片 | card=true, dark | 关卡片 | 低 |
| I59 | dashboard-light | 浅色看板、卡片 | card=true, light | 关卡片 | 低 |
| I60 | bento-dark | 便当盒暗色版 | grid=bento, dark | 保留格 | 低 |

### 5.11 家族 J：特殊介质（60）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| J01 | thermal-receipt | 热敏收据：浅灰、虚线、卷边 | fg=#666, dashed | 关纹理 | 低 |
| J02 | carbon-copy | 复写纸：紫蓝、重影 | offset=1, tint=purple | 关重影 | 低 |
| J03 | mimeograph | 油印：蓝紫、墨不均 | uneven=true | 关不均 | 低 |
| J04 | ditto | 复印：淡紫、渐淡 | fade=true | 关渐淡 | 低 |
| J05 | spirit-duplicator | 酒精复印：蓝紫、晕开 | bleed=0.3 | 关晕开 | 低 |
| J06 | fax-warm | 传真纸：热敏、灰底 | bg=#f0ece0 | 关底色 | 低 |
| J07 | telex | 电传：等宽、大写、无小写 | upper=true | 一致 | 低 |
| J08 | telegram | 电报：全大写、短句 | upper=true | 一致 | 低 |
| J09 | punch-card | 打孔卡：矩形孔阵列 | holes=true | 关孔 | 中 |
| J10 | ticker-tape | 纸带：连续、圆孔边 | holes=edge | 关孔 | 低 |
| J11 | stock-ticker | 股票报价带：滚动、缩写 | scroll=true | 关滚动 | 低 |
| J12 | seismograph | 地震记录：密集波形+网格 | wave=dense | 保留波形 | 中 |
| J13 | ekg | 心电图：锯齿波形+格 | wave=ekg | 保留波形 | 中 |
| J14 | lie-detector | 测谎仪：多线波形 | multi-wave | 关多线 | 中 |
| J15 | oscilloscope-trace | 示波器轨迹：荧光余辉 | glow=true | 关余辉 | 中 |
| J16 | chalkboard | 黑板：深绿底白粉笔 | bg=#2a3a2a | 关底色 | 低 |
| J17 | whiteboard-ui | 白板：白底彩笔 | bg=#fff, color-pen | 一致 | 低 |
| J18 | corkboard | 软木板：棕色+图钉 | bg=#c8a878, pin | 关图钉 | 中 |
| J19 | sticky-notes | 便利贴：黄方块+轻阴影 | bg=#fff9a0, shadow | 关阴影 | 低 |
| J20 | index-card | 索引卡：横线+红顶线 | rule=true | 保留横线 | 低 |
| J21 | thermal-80mm | 80mm 热敏：宽、浅灰 | width=48 | 关底纹 | 低 |
| J22 | thermal-58mm | 58mm 热敏：窄、密 | width=32 | 一致 | 低 |
| J23 | dot-matrix-9pin | 9 针点阵：粗、稀 | tex=dot9 | 关纹理 | 中 |
| J24 | dot-matrix-24pin | 24 针：细、密 | tex=dot24 | 关纹理 | 中 |
| J25 | daisy-wheel | 菊轮：字模冲击、深 | tex=daisy | 关纹理 | 中 |
| J26 | line-printer | 行打：宽行、连续纸 | wide=true | 一致 | 低 |
| J27 | chain-printer | 链打：字符错位 | jitter=0.8 | 关错位 | 中 |
| J28 | band-printer | 带打：高速、淡 | pale=true | 一致 | 低 |
| J29 | laser-print | 激光：干净、黑 | clean=true | 一致 | 低 |
| J30 | inkjet | 喷墨：微晕、色偏 | bleed=0.1 | 关晕 | 低 |
| J31 | dye-sub | 热升华：连续调 | smooth=true | 一致 | 中 |
| J32 | thermal-transfer | 热转印：锐利、可彩 | sharp=true | 一致 | 低 |
| J33 | label-printer | 标签机：窄、圆角边 | label=true | 关圆角 | 低 |
| J34 | barcode-tag | 条码标签：条码占位 | barcode=true | 关条码 | 低 |
| J35 | shipping-label | 面单：表头+条码+地址块 | block=true | 一致 | 低 |
| J36 | boarding-pass | 登机牌：撕线+条码 | tear=true | 关撕线 | 低 |
| J37 | ticket-stub | 票根：编号+副券 | stub=true | 一致 | 低 |
| J38 | movie-ticket | 电影票：场次+座位 | seat=true | 一致 | 低 |
| J39 | parking-ticket | 停车票：时间戳+条码 | ts=true | 一致 | 低 |
| J40 | prescription | 处方：药名+剂量+签名 | rx=true | 一致 | 低 |
| J41 | lab-report | 检验报告：参考区间 | range=true | 一致 | 低 |
| J42 | xray-film | X 光片：黑底白影 | invert=true | 一致 | 中 |
| J43 | ecg-paper | 心电纸：红格+波形 | grid=red | 关格 | 中 |
| J44 | eeg-paper | 脑电纸：多轨+密格 | track=8 | 关密格 | 中 |
| J45 | polygraph-paper | 测谎纸：多笔+滚轮 | multi-pen | 关多笔 | 中 |
| J46 | seismograph-paper | 地震纸：滚筒+密集波 | drum=true | 关滚筒 | 中 |
| J47 | fax-thermal | 热敏传真：灰、条纹 | tex=fax | 关纹理 | 低 |
| J48 | telex-paper | 电传纸：黄、等宽 | bg=#f5f0d0 | 关底色 | 低 |
| J49 | telegram-form | 电报单：格线+手写位 | form=true | 一致 | 低 |
| J50 | telegram-strip | 电报纸条：窄条+粘贴 | narrow=true | 一致 | 低 |
| J51 | punch-tape | 打孔纸带：圆孔阵列 | holes=tape | 关孔 | 中 |
| J52 | paper-tape | 纸带：连续+导向孔 | feed-holes | 关孔 | 中 |
| J53 | magnetic-stripe | 磁条：黑带+编码位 | stripe=black | 关磁条 | 低 |
| J54 | microfiche | 缩微胶片：网格+标题条 | grid=micro | 关网格 | 中 |
| J55 | microfilm | 缩微卷：连续帧 | frame-seq | 关帧 | 中 |
| J56 | blueprint-diazo | 重氮蓝图：蓝底白线 | bg=#1a3a8a | 关底色 | 低 |
| J57 | ozalid | 奥扎利德：紫线白底 | line=purple | 关紫线 | 低 |
| J58 | sepia-print | 棕晒图：棕线米底 | line=sepia | 关棕线 | 低 |
| J59 | cyanotype | 蓝晒：普鲁士蓝 | bg=#003153 | 关底色 | 低 |
| J60 | vandyke-brown | 范戴克棕：棕调 | brown=true | 关棕色 | 低 |

### 5.12 家族 K：数据新闻（50）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| K01 | pudding | 粉彩、手写标注、大留白 | annot=hand, gap=3 | 关注释 | 低 |
| K02 | reuters-graphics | 橙蓝、克制、数据密集 | accent=#ff8000 | 一致 | 低 |
| K03 | bloomberg-graphics | 黑底橙高亮、密集数字 | dark, accent=#fb8b1e | 关深色 | 低 |
| K04 | nyt-upshot | 蓝灰、大标题、注释线 | annot=true | 关注释 | 低 |
| K05 | wapo-visual | 蓝、简洁、注释框 | accent=#2a6ebb | 关注释 | 低 |
| K06 | guardian-visual | 深蓝、粗标题 | accent=#052962 | 一致 | 低 |
| K07 | ft-visual | 粉纸、衬线、细线 | bg=#fff1e5 | 关底色 | 低 |
| K08 | economist-graphic | 红白、粗衬线、红方块 | accent=#e3120b | 一致 | 低 |
| K09 | propublica | 黑白、严肃、长文 | mono=true | 一致 | 低 |
| K10 | fivethirtyeight | 橙蓝、概率风 | accent=#fc4f30 | 一致 | 低 |
| K11 | axios-visual | 深蓝、短句、卡片 | card=true | 关卡片 | 低 |
| K12 | vox-media | 多彩、解释性图解 | explain=true | 关图解 | 低 |
| K13 | information-is-beautiful | 高密度、多彩、艺术化 | dense, vivid | 关色彩 | 高 |
| K14 | flowingdata | 灰白、教程风 | tutorial=true | 一致 | 低 |
| K15 | observable-hq | 极简、交互提示 | bare, hint | 一致 | 低 |
| K16 | datawrapper-editorial | 灰白、克制的注释 | annot=true | 关注释 | 低 |
| K17 | flourish-story | 多彩、滚动叙事 | story=true | 关故事 | 低 |
| K18 | scmp-visual | 红黑、紧凑 | accent=#c8102e | 一致 | 低 |
| K19 | caixin-visual | 蓝灰、财经风 | accent=#1a4a8a | 一致 | 低 |
| K20 | initium | 黑白、文学感 | mono, serif | 一致 | 低 |
| K21 | the-paper | 黑白、大字、留白 | big=true | 一致 | 低 |
| K22 | 九章 | 中文数据新闻、红蓝 | cn-font=true | 一致 | 低 |
| K23 | 镝数 | 中文、多彩、卡片 | card=true | 关卡片 | 低 |
| K24 | storybench | 教程、分步图解 | step=true | 一致 | 低 |
| K25 | pudding-scroll | 滚动叙事、逐屏 | scroll=true | 关滚动 | 低 |
| K26 | scrollytelling | 滚动驱动、粘性图 | sticky=true | 关粘性 | 中 |
| K27 | stepper | 分步、翻页式 | step=page | 一致 | 低 |
| K28 | annotated-chart | 注释为主、箭头引线 | annot=arrow | 关引线 | 低 |
| K29 | small-multiples | 小倍数、网格排布 | grid=3x3 | 保留格 | 低 |
| K30 | slope-chart | 斜率图、两期对比 | slope=true | 一致 | 低 |
| K31 | bump-chart | 排名变动的凹凸图 | bump=true | 一致 | 低 |
| K32 | dumbbell | 哑铃图、两点一线 | dumbbell=true | 一致 | 低 |
| K33 | lollipop | 棒棒糖图、圆点+线 | lollipop=true | 一致 | 低 |
| K34 | waffle | 华夫图、方格填充 | waffle=10x10 | 关方格 | 低 |
| K35 | unit-chart | 单位图、图标计数 | icon=unit | 关图标 | 中 |
| K36 | dot-density | 点密度图 | dots=true | 关点 | 中 |
| K37 | beeswarm | 蜂群图、避让点 | swarm=true | 一致 | 中 |
| K38 | strip-plot | 条带图、抖动点 | jitter=1 | 关抖动 | 低 |
| K39 | ridgeline | 山脊图、重叠密度 | ridge=true | 关重叠 | 中 |
| K40 | streamgraph | 流图、对称堆叠 | stream=true | 一致 | 中 |
| K41 | horizon-chart | 地平线图、折叠加色 | horizon=3 | 关折叠 | 中 |
| K42 | sankey-editorial | 桑基图、编辑风 | sankey=true | 一致 | 中 |
| K43 | chord-editorial | 弦图、编辑风 | chord=true | 关弦 | 中 |
| K44 | treemap-editorial | 树图、标签优先 | treemap=true | 一致 | 中 |
| K45 | calendar-heat | 日历热力、周列 | cal=true | 关日历 | 低 |
| K46 | hexbin | 六边形分箱 | hex=true | 关六边 | 中 |
| K47 | contour-editorial | 等值线、柔和填充 | contour=true | 关填充 | 中 |
| K48 | quiver | 向量场、箭头 | quiver=true | 关箭头 | 中 |
| K49 | network-editorial | 关系网络、力导向 | force=true | 关力导 | 高 |
| K50 | map-annotated | 地图+标注、引线 | map, annot | 关地图 | 中 |

### 5.13 家族 L：游戏与像素（50）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| L01 | 1-bit | 纯黑白像素 | bits=1 | 一致 | 低 |
| L02 | 2-bit | 4 色像素 | bits=2 | 一致 | 低 |
| L03 | 4-bit | 16 色像素 | bits=4 | 一致 | 低 |
| L04 | 8-bit | 256 色、NES 风 | bits=8 | 一致 | 低 |
| L05 | 16-bit | SNES 风、更多色 | bits=16 | 一致 | 低 |
| L06 | 24-bit | 真彩、平滑 | bits=24 | 一致 | 低 |
| L07 | 32-bit | 真彩+alpha | bits=32 | 一致 | 低 |
| L08 | gameboy | 四阶绿 | palette=gb | 一致 | 低 |
| L09 | gbc | 彩色、鲜艳 | palette=gbc | 一致 | 低 |
| L10 | gba | 更亮、更饱和 | palette=gba | 一致 | 低 |
| L11 | nes | 硬边、有限色 | palette=nes | 一致 | 低 |
| L12 | snes | 柔和、多层 | palette=snes | 一致 | 低 |
| L13 | genesis | 高对比、粗犷 | palette=genesis | 一致 | 低 |
| L14 | master-system | 8 色、硬 | palette=sms | 一致 | 低 |
| L15 | pc-engine | 细腻、多层 | palette=pce | 一致 | 低 |
| L16 | neogeo | 大色板、街机 | palette=neogeo | 一致 | 低 |
| L17 | arcade-crt | 街机 CRT：扫描线+光晕 | scanline, glow | 关光晕 | 中 |
| L18 | scanline-crt | 纯扫描线 | scanline=2 | 关线 | 低 |
| L19 | aperture-grille | 荫栅：竖细线 | grille=true | 关栅 | 中 |
| L20 | shadow-mask | 荫罩：点阵 | mask=dot | 关罩 | 中 |
| L21 | vector-display | 矢量显示：亮线+余辉 | glow=strong | 关余辉 | 中 |
| L22 | wireframe | 线框：仅轮廓 | wire=true | 一致 | 低 |
| L23 | flat-shaded | 平面着色：单色面 | flat=true | 一致 | 低 |
| L24 | gouraud | 高洛德：顶点插值 | smooth=vert | 一致 | 中 |
| L25 | phong | 冯：像素插值 | smooth=pixel | 一致 | 中 |
| L26 | cel-shading | 卡通：分阶明暗 | steps=3 | 一致 | 中 |
| L27 | toon | 卡通：粗边+平色 | outline=2, flat | 一致 | 中 |
| L28 | pixel-art-16 | 16×16 像素风 | grid=16 | 一致 | 低 |
| L29 | pixel-art-32 | 32×32 像素风 | grid=32 | 一致 | 低 |
| L30 | voxel | 体素：立体像素 | iso, cube | 关立体 | 中 |
| L31 | low-poly | 低多边形：三角面 | tri=true | 关三角 | 中 |
| L32 | isometric-game | 等距游戏：2.5D | iso=30 | 关等距 | 中 |
| L33 | hex-grid | 六边网格：战棋 | hex=true | 关六边 | 中 |
| L34 | tile-based | 瓦片地图：网格块 | tile=true | 关瓦片 | 低 |
| L35 | sprite-sheet | 精灵表：帧序列 | sprite=true | 关精灵 | 中 |
| L36 | parallax | 视差：多层景深 | layers=3 | 关视差 | 中 |
| L37 | mode-7 | Mode7：地面透视 | perspective=true | 关透视 | 高 |
| L38 | raycast-2.5d | 光线投射：伪 3D | raycast=true | 关光线 | 高 |
| L39 | doom-like | 第一人称、贴图墙 | fps=true | 关贴图 | 高 |
| L40 | roguelike-ascii | Roguelike：字符地图 | charset=rogue | 一致 | 低 |
| L41 | text-adventure | 文字冒险：纯文本 | text-only | 一致 | 低 |
| L42 | interactive-fiction | 互动小说：段落+选项 | choice=true | 一致 | 低 |
| L43 | visual-novel | 视觉小说：立绘+对话框 | dialog=true | 关立绘 | 中 |
| L44 | jrpg-menu | JRPG 菜单：蓝框白字 | box=blue | 一致 | 低 |
| L45 | crpg-panel | CRPG 面板：羊皮纸+边框 | bg=parchment | 关底色 | 中 |
| L46 | mmo-hud | MMO：血条+技能格 | hud=true | 关 HUD | 中 |
| L47 | esports-hud | 电竞：比分条+小地图 | hud=esport | 关 HUD | 中 |
| L48 | speedrun-timer | 速通计时：毫秒大字 | timer=ms | 一致 | 低 |
| L49 | achievement-toast | 成就弹窗：图标+金光 | toast=true | 关金光 | 低 |
| L50 | loot-rarity | 掉落稀有度：颜色分级 | rarity=5 | 一致 | 低 |

### 5.14 家族 M：科学可视化（50）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| M01 | paraview | 白底、图例条、3D | legend=true | 关 3D | 中 |
| M02 | vtk-default | 灰白、线框+面 | wire=true | 一致 | 中 |
| M03 | visit | 蓝灰、多窗 | multi-view | 一致 | 中 |
| M04 | mayavi | 白底、3D 曲面 | surface=true | 关曲面 | 中 |
| M05 | pyvista | 白底、网格+标量 | scalar=true | 一致 | 中 |
| M06 | matlab-jet | 经典 jet 彩虹 | cmap=jet | 关彩色 | 中 |
| M07 | viridis | 紫绿黄、均匀 | cmap=viridis | 关彩色 | 低 |
| M08 | plasma | 紫橙黄 | cmap=plasma | 关彩色 | 低 |
| M09 | inferno | 黑红黄 | cmap=inferno | 关彩色 | 低 |
| M10 | magma | 黑紫粉 | cmap=magma | 关彩色 | 低 |
| M11 | cividis | 蓝黄、色盲友好 | cmap=cividis | 关彩色 | 低 |
| M12 | turbo | 高对比彩虹 | cmap=turbo | 关彩色 | 低 |
| M13 | scientific-rainbow | 彩虹：争议但常见 | cmap=rainbow | 关彩色 | 低 |
| M14 | coolwarm | 蓝红发散 | cmap=coolwarm | 关彩色 | 低 |
| M15 | rdbu | 红蓝发散 | cmap=rdbu | 关彩色 | 低 |
| M16 | spectral | 全色相、柔和 | cmap=spectral | 关彩色 | 低 |
| M17 | gnuplot-pm3d | 经典 PM3D 色板 | cmap=pm3d | 关彩色 | 低 |
| M18 | gnuplot-classic | 白底、点线、框 | box=on | 保留框 | 低 |
| M19 | idl-default | 蓝红、老派 | cmap=idl | 关彩色 | 低 |
| M20 | ncl-default | 气象、多色 | cmap=ncl | 关彩色 | 低 |
| M21 | grads | 气象、网格+风羽 | barb=true | 关风羽 | 中 |
| M22 | ferret | 海洋、蓝绿 | cmap=ferret | 关彩色 | 低 |
| M23 | panoply | 白底、色标 | colorbar=true | 一致 | 低 |
| M24 | ncview | 快速预览、低精度 | low-res=true | 一致 | 低 |
| M25 | gempak | 气象、密集等值线 | contour=dense | 关等值线 | 中 |
| M26 | metpy | 气象、探空 | skewt=true | 关探空 | 中 |
| M27 | cartopy | 地图投影、海岸线 | proj=true | 关投影 | 中 |
| M28 | basemap | 老版地图 | proj=true | 关投影 | 中 |
| M29 | geopandas | 矢量地图、分层 | layer=true | 一致 | 中 |
| M30 | rasterio | 栅格地图、像元 | raster=true | 一致 | 中 |
| M31 | xarray | 多维、分面 | facet=true | 一致 | 中 |
| M32 | iris | 气象、立方体 | cube=true | 一致 | 中 |
| M33 | cdo | 命令行、统计 | cli=true | 一致 | 低 |
| M34 | nco | 同上、净 CDF | cli=true | 一致 | 低 |
| M35 | hovmoller | 时间-经度图 | hov=true | 一致 | 中 |
| M36 | skew-t | 探空图：斜温+风羽 | skew=true | 关斜温 | 高 |
| M37 | tephigram | T-φ 图 | teph=true | 关斜线 | 高 |
| M38 | emagram | 埃玛图 | ema=true | 关斜线 | 高 |
| M39 | wind-barb | 风羽：杆+羽 | barb=true | 关风羽 | 中 |
| M40 | wind-rose | 风玫瑰：极坐标 | rose=true | 关极坐标 | 中 |
| M41 | hodograph | 速矢端图 | hodo=true | 一致 | 中 |
| M42 | streamplot | 流线：平滑曲线 | stream=true | 关流线 | 中 |
| M43 | quiver-sci | 矢量：箭头场 | quiver=true | 关箭头 | 中 |
| M44 | contour-sci | 等值线：标注 | contour=label | 关标注 | 中 |
| M45 | pseudocolor | 伪彩：连续色 | pcolor=true | 关彩色 | 中 |
| M46 | volume-render | 体渲染：半透明 | volume=true | 关体渲 | 高 |
| M47 | isosurface | 等值面 | iso-surface | 关等值面 | 高 |
| M48 | slice-view | 切片视图 | slice=true | 关切片 | 中 |
| M49 | glyph-sci | 符号：张量/箭头 | glyph=true | 关符号 | 中 |
| M50 | tensor-glyph | 张量符号：椭球/十字 | tensor=true | 关张量 | 高 |

### 5.15 家族 N：金融交易（40）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| N01 | candlestick | K 线：实体+影线 | candle=true | 一致 | 低 |
| N02 | ohlc-bar | 美国线：四价刻度 | ohlc=true | 一致 | 低 |
| N03 | heikin-ashi | 平均 K 线：平滑 | heikin=true | 一致 | 低 |
| N04 | renko | 砖图：价格砖 | renko=box | 关砖 | 中 |
| N05 | kagi | 转折图：Y 形线 | kagi=true | 关转折 | 中 |
| N06 | point-and-figure | 点数图：X/O 列 | pnf=true | 一致 | 中 |
| N07 | line-break | 破线图：三线反转 | linebreak=3 | 一致 | 中 |
| N08 | range-bar | 范围棒：等幅 | range=true | 一致 | 低 |
| N09 | volume-profile | 成交量分布：横条 | vp=true | 一致 | 中 |
| N10 | market-profile | 市场轮廓：TPO | tpo=true | 关 TPO | 中 |
| N11 | footprint | 足迹图：买卖量 | footprint=true | 一致 | 高 |
| N12 | order-book | 订单簿：深度条 | book=true | 一致 | 中 |
| N13 | depth-chart | 深度图：阶梯 | depth=true | 一致 | 中 |
| N14 | tape-reading | 纸带：逐笔 | tape=true | 一致 | 低 |
| N15 | tick-chart | 逐笔图：每笔一点 | tick=true | 一致 | 低 |
| N16 | time-and-sales | 成交明细：表 | tas=true | 一致 | 低 |
| N17 | vwap-band | VWAP 带：均线+包络 | vwap=true | 一致 | 低 |
| N18 | bollinger | 布林带：三线 | boll=true | 一致 | 低 |
| N19 | donchian | 唐奇安通道 | donchian=true | 一致 | 低 |
| N20 | keltner | 肯特纳通道 | keltner=true | 一致 | 低 |
| N21 | ichimoku | 一目均衡：云带 | ichimoku=true | 关云 | 中 |
| N22 | psar | 抛物线 SAR：点阵 | psar=true | 一致 | 低 |
| N23 | adx-panel | ADX 副图 | adx=true | 一致 | 低 |
| N24 | rsi-panel | RSI 副图：0-100 | rsi=true | 一致 | 低 |
| N25 | macd-panel | MACD：柱+双线 | macd=true | 一致 | 低 |
| N26 | stochastic-panel | KD 副图 | kdj=true | 一致 | 低 |
| N27 | obv-panel | OBV：累积量 | obv=true | 一致 | 低 |
| N28 | atr-panel | ATR：波动 | atr=true | 一致 | 低 |
| N29 | risk-heat | 风险热力：矩阵 | heat=true | 关热力 | 中 |
| N30 | var-surface | VaR 曲面 | surface=true | 关曲面 | 高 |
| N31 | greeks-surface | 希腊字母曲面 | surface=true | 关曲面 | 高 |
| N32 | vol-smile | 波动率微笑 | smile=true | 一致 | 中 |
| N33 | term-structure | 期限结构 | term=true | 一致 | 中 |
| N34 | yield-curve | 收益率曲线 | curve=true | 一致 | 中 |
| N35 | credit-spread | 信用利差 | spread=true | 一致 | 中 |
| N36 | correlation-matrix | 相关矩阵：热力 | corr=true | 关热力 | 中 |
| N37 | drawdown | 回撤：水下曲线 | dd=true | 一致 | 低 |
| N38 | equity-curve | 净值曲线+基准 | bench=true | 一致 | 低 |
| N39 | trade-blotter | 交易簿：表+状态 | blotter=true | 一致 | 低 |
| N40 | pnl-attribution | 盈亏归因：瀑布 | waterfall=true | 一致 | 中 |

### 5.16 家族 O：工业仪表 / HUD（40）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| O01 | scada | 灰底、设备图、报警色 | alarm=true | 关报警 | 中 |
| O02 | hmi-panel | 深灰、按钮、指示 | btn=true | 一致 | 低 |
| O03 | dcs | 流程框+连线、浅灰 | flow=true | 一致 | 中 |
| O04 | plc-ladder | 梯形图：左母排+线圈 | rung=true | 一致 | 中 |
| O05 | plc-sfc | 顺序功能：步+转移 | step=true | 一致 | 中 |
| O06 | plc-fbd | 功能块：方框+端口 | block=true | 一致 | 中 |
| O07 | robot-teach | 示教器：关节值+坐标 | joint=true | 一致 | 中 |
| O08 | cnc-dro | 数显：X/Y/Z 大字 | dro=true | 一致 | 低 |
| O09 | cnc-path | 刀具路径：线段+圆弧 | path=true | 一致 | 中 |
| O10 | gcode-view | G 代码：行号+高亮 | code=true | 一致 | 低 |
| O11 | aviation-pfd | 主飞行显示：姿态+速度 | pfd=true | 关姿态 | 高 |
| O12 | aviation-nd | 导航显示：航向+航路 | nd=true | 关航路 | 高 |
| O13 | aviation-eicas | 发动机：N1/EGT 条 | eicas=true | 一致 | 中 |
| O14 | aviation-fms | 飞行管理：航路表 | fms=true | 一致 | 中 |
| O15 | aviation-hsi | 水平状态：罗盘 | hsi=true | 关罗盘 | 中 |
| O16 | radar-ppi | PPI：同心圆+扫描 | ppi=true | 关扫描 | 中 |
| O17 | sonar-display | 声呐：水滴+距离环 | sonar=true | 关环 | 中 |
| O18 | submarine-hud | 潜艇：深度+航向 | hud=sub | 一致 | 中 |
| O19 | spacecraft-hud | 航天：轨道+姿态 | hud=space | 关轨道 | 高 |
| O20 | satellite-tracking | 卫星轨迹：星下点 | track=true | 一致 | 中 |
| O21 | digital-twin | 数字孪生：3D+数据 | twin=true | 关 3D | 高 |
| O22 | iot-dashboard | IoT：卡片+趋势 | card=true | 关卡片 | 低 |
| O23 | energy-grid | 电网：节点+潮流 | grid=true | 一致 | 中 |
| O24 | pipeline-monitor | 管道：压力+流量 | gauge=true | 一致 | 中 |
| O25 | water-treatment | 水处理：池+泵 | flow=true | 一致 | 中 |
| O26 | nuclear-control | 核控：棒位+温度 | rod=true | 一致 | 中 |
| O27 | traffic-control | 交通：路口+流量 | junction=true | 一致 | 中 |
| O28 | railway-signal | 铁路信号：区段+灯 | block=true | 一致 | 中 |
| O29 | airport-ops | 机场：航班+机位 | gate=true | 一致 | 中 |
| O30 | port-ops | 港口：泊位+吊机 | berth=true | 一致 | 中 |
| O31 | warehouse-wms | 仓储：库位+库存 | bin=true | 一致 | 中 |
| O32 | factory-mes | 制造执行：工单+进度 | order=true | 一致 | 中 |
| O33 | quality-spc | SPC：控制图+判异 | spc=true | 一致 | 中 |
| O34 | six-sigma | 六西格玛：DPMO | dpmo=true | 一致 | 低 |
| O35 | control-chart | 控制图：UCL/LCL | ucl=true | 一致 | 低 |
| O36 | pareto-chart | 帕累托：柱+累积线 | pareto=true | 一致 | 低 |
| O37 | fishbone | 鱼骨图：原因分类 | fishbone=true | 一致 | 中 |
| O38 | fmea-matrix | FMEA：严重度×频度 | fmea=true | 一致 | 中 |
| O39 | gauge-cluster | 仪表盘：多表+指针 | gauge=true | 关指针 | 中 |
| O40 | seven-segment | 七段数码：块字 | seg7=true | 一致 | 低 |

### 5.17 家族 P：音乐与音频（40）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| P01 | waveform | 波形：峰值对称 | sym=true | 一致 | 低 |
| P02 | waveform-rms | 波形+包络 | rms=true | 一致 | 低 |
| P03 | spectrogram | 频谱图：时间×频率 | cmap=inferno | 关彩色 | 中 |
| P04 | mel-spectrogram | 梅尔谱：对数频率 | mel=true | 关对数 | 中 |
| P05 | chroma | 色度：12 音级 | chroma=true | 关色度 | 中 |
| P06 | piano-roll | 钢琴卷帘：音高×时间 | roll=true | 一致 | 低 |
| P07 | midi-grid | MIDI 网格：16 分 | grid=16 | 一致 | 低 |
| P08 | tracker-view | 音轨器：行列模式 | tracker=true | 一致 | 低 |
| P09 | notation-staff | 五线谱：符头+符干 | staff=true | 一致 | 高 |
| P10 | guitar-tab | 吉他谱：六线+TAB | tab=true | 一致 | 中 |
| P11 | drum-grid | 鼓机网格：步进 | step=16 | 一致 | 低 |
| P12 | mixer-fader | 调音台：推子+表 | fader=true | 一致 | 中 |
| P13 | vu-meter | VU 表：指针+刻度 | vu=true | 关指针 | 低 |
| P14 | peak-meter | 峰值表：LED 条 | peak=true | 一致 | 低 |
| P15 | lufs-meter | 响度表：LUFS | lufs=true | 一致 | 低 |
| P16 | phase-scope | 相位示波：李萨如 | lissa=true | 一致 | 中 |
| P17 | goniometer | 声场仪：极坐标点云 | gon=true | 关极坐标 | 中 |
| P18 | spectrogram-3d | 3D 频谱：瀑布 | waterfall=true | 关 3D | 高 |
| P19 | waterfall-audio | 音频瀑布：滚动 | scroll=true | 关滚动 | 中 |
| P20 | fft-bars | FFT 柱：实时跳动 | bars=true | 一致 | 低 |
| P21 | octave-band | 倍频程：对数柱 | oct=true | 一致 | 低 |
| P22 | third-octave | 1/3 倍频程 | oct=3 | 一致 | 低 |
| P23 | eq-curve | EQ 曲线：增益点 | eq=true | 一致 | 中 |
| P24 | compressor-curve | 压缩曲线：阀值+比率 | comp=true | 一致 | 中 |
| P25 | reverb-tail | 混响衰减：对数 | decay=true | 一致 | 中 |
| P26 | tempo-map | 速度图：BPM 变化 | bpm=true | 一致 | 低 |
| P27 | beat-grid | 节拍网格：小节线 | beat=true | 一致 | 低 |
| P28 | chord-chart | 和弦谱：和弦名+小节 | chord=true | 一致 | 低 |
| P29 | lyric-karaoke | 卡拉 OK：逐字高亮 | kara=true | 一致 | 低 |
| P30 | pitch-contour | 音高曲线：F0 轨迹 | f0=true | 一致 | 中 |
| P31 | formant-plot | 共振峰：F1×F2 | formant=true | 一致 | 中 |
| P32 | phoneme-timeline | 音素时间轴 | phoneme=true | 一致 | 中 |
| P33 | audio-annotation | 标注轨：区段+标签 | annot=true | 关注释 | 低 |
| P34 | stem-stack | 分轨堆叠：多层波形 | stem=true | 一致 | 中 |
| P35 | loudness-radar | 响度雷达：多指标 | radar=true | 关雷达 | 中 |
| P36 | key-wheel | 调性轮：12 调圆环 | wheel=true | 关圆环 | 中 |
| P37 | circle-of-fifths | 五度圈 | fifths=true | 关圆环 | 中 |
| P38 | player-progress | 播放器：进度+波形 | progress=true | 一致 | 低 |
| P39 | podcast-chapter | 播客章节：时间轴 | chapter=true | 一致 | 低 |
| P40 | dj-deck | DJ 台：双盘+交叉推子 | deck=true | 关双盘 | 中 |

### 5.18 家族 Q：街头与涂鸦（30）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| Q01 | graffiti-throwup | 快速喷涂：单色粗轮廓 | fill=flat | 一致 | 中 |
| Q02 | graffiti-piece | 精细作品：多色+高光 | fill=multi | 关高光 | 高 |
| Q03 | graffiti-bubble | 气泡字：圆润外扩 | bubble=true | 一致 | 中 |
| Q04 | graffiti-wildstyle | 野派：交错字母 | wild=true | 一致 | 高 |
| Q05 | graffiti-stencil | 模板喷漆：硬边单色 | stencil=true | 一致 | 中 |
| Q06 | graffiti-tag | 签名涂鸦：细连续线 | tag=true | 一致 | 中 |
| Q07 | graffiti-drip | 滴落：垂滴痕迹 | drip=true | 关滴 | 中 |
| Q08 | spray-texture | 喷漆颗粒：噪点边 | noise=2 | 关噪点 | 中 |
| Q09 | wheatpaste | 浆糊海报：撕边 | torn=true | 关撕边 | 中 |
| Q10 | sticker-bomb | 贴纸：白边+阴影 | sticker=true | 一致 | 中 |
| Q11 | paste-up | 拼贴：多层错位 | paste=true | 一致 | 中 |
| Q12 | marker-pen | 马克笔：宽笔触+叠色 | pen=marker | 一致 | 低 |
| Q13 | sharpie | 记号笔：细硬边 | pen=fine | 一致 | 低 |
| Q14 | paint-marker | 油漆笔：不透明白 | opaque=true | 一致 | 低 |
| Q15 | chalk-street | 粉笔街绘：粉感 | chalk=true | 一致 | 中 |
| Q16 | chalk-3d | 3D 粉笔：透视错觉 | persp=true | 关透视 | 高 |
| Q17 | mosaic-tile | 马赛克瓷砖：方格 | tile=true | 关方格 | 中 |
| Q18 | yarn-bomb | 毛线：编织纹理 | knit=true | 关纹理 | 高 |
| Q19 | sticker-collage | 拼贴贴纸：密集重叠 | dense=true | 一致 | 中 |
| Q20 | zine-photocopy | 复印杂志：脏点+错位 | copy=true | 关脏点 | 中 |
| Q21 | risograph | 孔版印刷：双色错位 | offset=2 | 关错位 | 中 |
| Q22 | screenprint | 丝网印：厚墨+网纹 | mesh=true | 关网纹 | 中 |
| Q23 | linocut | 木刻版画：刀痕 | carve=true | 关刀痕 | 中 |
| Q24 | woodcut | 木刻：粗黑线 | wood=true | 一致 | 中 |
| Q25 | engraving | 铜版：细密排线 | hatch=fine | 关排线 | 高 |
| Q26 | rubber-stamp | 橡皮章：斑驳边 | stamp=true | 一致 | 中 |
| Q27 | graffiti-arrow | 箭头：粗描边+尾羽 | arrow=bold | 一致 | 中 |
| Q28 | tag-cloud-street | 街头字云：随机角度 | angle=rand | 一致 | 低 |
| Q29 | caution-tape | 警示带：斜条+大字 | tape=true | 关斜条 | 低 |
| Q30 | construction-sign | 施工牌：橙黑+粗字 | sign=true | 一致 | 低 |

### 5.19 家族 R：建筑与空间（30）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| R01 | architectural-plan | 平面图：墙线+门窗 | wall=2px | 一致 | 中 |
| R02 | section-cut | 剖面：填充+标高 | hatch=45 | 关填充 | 中 |
| R03 | elevation | 立面：轮廓+材质线 | elev=true | 一致 | 中 |
| R04 | axonometric | 轴测：三向等角 | axo=true | 关轴测 | 中 |
| R05 | isometric-arch | 等距：30° 双轴 | iso=30 | 关等距 | 中 |
| R06 | perspective-one | 一点透视 | vp=1 | 关透视 | 中 |
| R07 | perspective-two | 两点透视 | vp=2 | 关透视 | 中 |
| R08 | perspective-three | 三点透视 | vp=3 | 关透视 | 高 |
| R09 | exploded-view | 爆炸图：部件分离 | explode=true | 一致 | 中 |
| R10 | assembly-drawing | 装配图：编号+引出线 | balloon=true | 关编号 | 中 |
| R11 | blueprint | 蓝图：白线蓝底 | bg=blue | 关底色 | 低 |
| R12 | cyanotype | 蓝晒：深蓝+白 | bg=prussian | 关底色 | 低 |
| R13 | sepia-plan | 老图纸：黄褐 | bg=sepia | 关底色 | 低 |
| R14 | cad-monochrome | CAD 单色：黑线白底 | mono=true | 一致 | 低 |
| R15 | cad-layer-color | CAD 分层色：多色线 | layer=true | 一致 | 低 |
| R16 | sketchup-style | 白模+边线+阴影 | shadow=true | 关阴影 | 中 |
| R17 | revit-style | 蓝灰、填充、标注 | fill=true | 一致 | 中 |
| R18 | bim-model | BIM：构件+属性 | bim=true | 关属性 | 高 |
| R19 | gantt-construction | 施工甘特：任务+里程碑 | gantt=true | 一致 | 低 |
| R20 | site-plan | 总平面：用地+退线 | site=true | 一致 | 中 |
| R21 | landscape-plan | 景观：植栽符号 | plant=true | 关符号 | 中 |
| R22 | floor-plan-furniture | 家具布置：符号+尺寸 | furniture=true | 关符号 | 中 |
| R23 | hvac-duct | 暖通：风管+风口 | duct=true | 一致 | 中 |
| R24 | electrical-schema | 电气：符号+回路 | circuit=true | 一致 | 中 |
| R25 | plumbing-riser | 给排水：立管图 | riser=true | 一致 | 中 |
| R26 | structural-frame | 结构：梁柱+节点 | frame=true | 一致 | 中 |
| R27 | rebar-detail | 钢筋详图：弯钩+编号 | rebar=true | 关编号 | 高 |
| R28 | steel-connection | 钢节点：螺栓+焊缝 | bolt=true | 关焊缝 | 高 |
| R29 | urban-block | 街区：体块+道路 | block=true | 一致 | 中 |
| R30 | massing-study | 体量研究：单色块 | mass=true | 一致 | 中 |

### 5.20 家族 S：二次元与动漫（50）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| S01 | cel-2d | 赛璐璐：平色块 + 硬边阴影 | flat, hard-shadow | 一致 | 中 |
| S02 | anime-tv | 电视动画：色彩经济、线细 | lines=1px | 一致 | 低 |
| S03 | anime-movie | 剧场版：高细节、多层光影 | layers=3 | 关光影 | 中 |
| S04 | manga-bw | 黑白漫画：墨线 + 纯黑 | mono, ink | 一致 | 中 |
| S05 | manga-screentone | 网点漫画：半调网点 | dot=60lpi | 关网点 | 中 |
| S06 | shoujo | 少女漫：花瓣、闪光、细长眼 | sparkle=true | 关闪光 | 中 |
| S07 | shounen | 少年漫：速度线、粗描边 | speedline=true | 关速度线 | 中 |
| S08 | seinen | 青年漫：写实比例、灰阶 | gray=8 | 一致 | 中 |
| S09 | chibi | Q 版：两头身、圆润 | ratio=2 | 一致 | 低 |
| S10 | moe | 萌系：高饱和、圆眼、腮红 | blush=true | 一致 | 低 |
| S11 | isekai | 异世界：魔法阵、辉光 | glow=true | 关辉光 | 中 |
| S12 | mecha | 机甲：金属块面、警示条 | metal=true | 关金属 | 中 |
| S13 | ghibli | 吉卜力：水彩背景、柔云 | wash=true | 关水彩 | 高 |
| S14 | shinkai | 新海诚：高饱和天空、光斑 | sky=vivid | 关光斑 | 高 |
| S15 | kon | 今敏：拼贴、错位、实拍感 | collage=true | 关拼贴 | 高 |
| S16 | gainax | Gainax：爆炸星、放射线 | burst=true | 关爆炸 | 中 |
| S17 | retro-anime-80s | 80s：柔焦、暖调、赛璐珞颗粒 | grain=2, warm | 关颗粒 | 中 |
| S18 | ova-90s | 90s OVA：高对比、金属反光 | contrast=1.3 | 一致 | 中 |
| S19 | webtoon | 条漫：长竖、留白、对白气泡 | vertical=true | 关气泡 | 低 |
| S20 | manhwa | 韩漫：柔和渐变、写实脸 | soft=true | 一致 | 中 |
| S21 | manhua | 国漫：水墨融合、工笔线 | ink=true | 一致 | 中 |
| S22 | donghua | 国风动画：朱红、金线、云纹 | accent=crimson | 关金线 | 中 |
| S23 | comic-strip | 四格：粗框、简笔、对话 | frame=4 | 保留框 | 低 |
| S24 | newspaper-comic | 报纸漫画：单色网点、灰 | mono, dots | 关网点 | 低 |
| S25 | ligne-claire | 清线派：等粗线、无阴影 | uniform-line | 一致 | 中 |
| S26 | franco-belge | 法比漫画：暖色、圆润 | warm=true | 一致 | 中 |
| S27 | bd-color | 彩色欧漫：饱和平涂 | flat, vivid | 一致 | 低 |
| S28 | fumetti | 意大利漫画：写实、暗调 | dark=true | 一致 | 中 |
| S29 | gekiga | 剧画：硬朗、黑块多 | heavy-ink | 一致 | 中 |
| S30 | doujin | 同人志：复印感、装订线 | copy=true | 关复印 | 中 |
| S31 | pixel-anime | 像素动画：低分辨率放大 | grid=32 | 一致 | 低 |
| S32 | vtuber | 虚拟主播：描边 + 渐变发色 | outline=2 | 关渐变 | 中 |
| S33 | mmd-3d | MMD：卡通渲染 + 轮廓光 | toon, rim | 关轮廓光 | 高 |
| S34 | toon-shader | 卡通着色：分阶明暗 | steps=2 | 一致 | 中 |
| S35 | outline-heavy | 重描边：外粗内细 | outer=3, inner=1 | 一致 | 中 |
| S36 | flat-anime | 平面动漫：无阴影 | flat=true | 一致 | 低 |
| S37 | gradient-anime | 渐变动漫：柔和过渡 | gradient=true | 关渐变 | 低 |
| S38 | soft-shadow | 柔阴影：大半径模糊 | blur=6 | 关模糊 | 中 |
| S39 | hard-edge | 硬边：零抗锯齿 | aa=off | 一致 | 低 |
| S40 | pastel-anime | 粉彩动漫：低饱和、高明度 | pastel=true | 一致 | 低 |
| S41 | neon-anime | 霓虹动漫：荧光边 + 暗底 | neon=true | 关霓虹 | 中 |
| S42 | dark-anime | 暗黑动漫：低明度、血红点缀 | dark, accent=blood | 一致 | 中 |
| S43 | monochrome-anime | 单色动漫：单一色相 | mono=true | 一致 | 低 |
| S44 | duotone-anime | 双色动漫：两色分离 | duotone=2 | 一致 | 低 |
| S45 | sketch-anime | 草稿动漫：铅笔线 + 构造线 | pencil=true | 一致 | 中 |
| S46 | watercolor-anime | 水彩动漫：湿边 + 晕染 | wet=true | 关晕染 | 高 |
| S47 | ink-wash-anime | 水墨动漫：墨分五色 | ink=5 | 一致 | 高 |
| S48 | paper-craft | 纸艺：折痕 + 层叠阴影 | fold=true | 关折痕 | 中 |
| S49 | clay-anime | 黏土动画：指纹质感 | clay=true | 关质感 | 高 |
| S50 | cgi-anime | 3D CG：全局光照 + 景深 | gi=true, dof | 关 DOF | 高 |

### 5.21 家族 T：天文与航天（40）

| # | 样式 | 视觉特征 | 关键参数 | ASCII 降级 | 成本 |
|---|---|---|---|---|---|
| T01 | star-chart | 星图：黑底白点、星等大小 | mag=6 | 一致 | 低 |
| T02 | planisphere | 星盘：圆盘 + 赤经赤纬网格 | polar-grid | 关网格 | 中 |
| T03 | hr-diagram | 赫罗图：双对数、主序带 | log-log | 关对数 | 中 |
| T04 | light-curve | 光变曲线：时间-星等（反向轴） | invert-y | 一致 | 低 |
| T05 | spectra | 光谱：波长-强度、吸收线 | abs-line | 一致 | 中 |
| T06 | radial-velocity | 视向速度：相位折叠 | phase=true | 一致 | 中 |
| T07 | orbit-diagram | 轨道图：椭圆 + 焦点 | ellipse, focus | 一致 | 中 |
| T08 | sky-survey | 巡天：等面积投影 + 密度 | aitoff=true | 关投影 | 中 |
| T09 | constellation | 星座：连线 + 边界 | lines=true | 一致 | 低 |
| T10 | messier | 梅西耶：目标标记 + 类型色 | mark=type | 一致 | 低 |
| T11 | lunar-phase | 月相：圆盘明暗分界 | phase=true | 关圆盘 | 中 |
| T12 | solar-position | 太阳位置：高度-方位极坐标 | polar=true | 关极坐标 | 中 |
| T13 | sunspot | 黑子：蝴蝶图（纬度-时间） | butterfly=true | 一致 | 中 |
| T14 | aurora-oval | 极光卵：极区椭圆 + 强度 | oval=true | 关强度 | 中 |
| T15 | meteor-radiant | 流星辐射点：反向延长线 | radiant=true | 一致 | 中 |
| T16 | exoplanet-transit | 凌星：凹陷曲线 + 误差带 | dip=true | 关误差带 | 中 |
| T17 | habitable-zone | 宜居带：温度区间着色 | zone=true | 关着色 | 中 |
| T18 | galaxy-map | 银河图：银道坐标 + 尘埃带 | gal=true | 一致 | 高 |
| T19 | cmb-map | 宇宙微波背景：偶极 + 色阶 | cmap=planck | 关彩色 | 高 |
| T20 | gw-chirp | 引力波：啁啾信号 | chirp=true | 一致 | 中 |
| T21 | bh-shadow | 黑洞阴影：环 + 亮度不对称 | ring=true | 关亮度 | 高 |
| T22 | iss-track | 空间站轨迹：地面投影 + 时间标 | track=true | 一致 | 中 |
| T23 | ground-track | 星下点：正弦带状 | sinusoid=true | 一致 | 中 |
| T24 | launch-window | 发射窗口：时间-方位二维 | window=true | 一致 | 中 |
| T25 | delta-v | Δv 预算：堆叠条 + 累计 | stack=true | 一致 | 低 |
| T26 | hohmann | 霍曼转移：双切线 + 相位角 | hohmann=true | 关相位 | 中 |
| T27 | gravity-assist | 引力弹弓：双曲飞掠 | hyperbola=true | 一致 | 中 |
| T28 | reentry-corridor | 再入走廊：高度-速度包线 | envelope=true | 关包线 | 中 |
| T29 | attitude | 姿态：三轴 + 欧拉角 | axes=3 | 一致 | 中 |
| T30 | star-tracker | 星敏感器：视场内的星点 | fov=true | 一致 | 中 |
| T31 | telemetry | 遥测：多通道时间序列 | multi=true | 一致 | 低 |
| T32 | mission-timeline | 任务时间线：阶段 + 里程碑 | phase=true | 一致 | 低 |
| T33 | payload-bay | 载荷舱：剖视 + 编号 | cutaway=true | 关剖视 | 中 |
| T34 | antenna-pattern | 天线方向图：极坐标瓣 | lobe=true | 关极坐标 | 中 |
| T35 | link-budget | 链路预算：瀑布式累计 | waterfall=true | 一致 | 低 |
| T36 | space-weather | 空间天气：Kp 指数条 | kp=true | 一致 | 低 |
| T37 | radiation-belt | 辐射带：截面 + 等值线 | contour=true | 关等值线 | 中 |
| T38 | thermal-vac | 热真空：温度循环曲线 | cycle=true | 一致 | 中 |
| T39 | constellation-3d | 星座三维：轨道壳层 | shell=true | 关 3D | 高 |
| T40 | ephemeris | 星历表：时刻-位置表 | table=true | 一致 | 低 |

### 5.22 样式参数模型（★ 关键实现）

**1,221 个样式 ≈ 9 个原语 + 120 个装饰件 + 1,221 组参数 + 约 220 个专属装饰。**

#### 5.22.1 `StyleParams`

```cpp
namespace termchart::style {

enum class Texture {
    None, Grain, Halftone, Scanline, Grid, Paper, Dot, Stripes,
    Wax, Wash, Stone, Carve, Grunge, Chalk, Thermal, Fax, Washi, Mosaic
};

enum class FontFeat { Default, Mono, Condensed, Rounded, Serif, Hand, Cut, Blackletter };

enum class Effect { None, Glow, Shadow, InnerShadow, Emboss, Chrome, Blur, Holographic };

struct StyleParams {
    // 几何
    double jitter        = 0.0;   // 0 无抖动；3.4 手绘级
    double overshoot     = 0.0;   // 0 齐平；9.0 强过冲
    double line_width    = 1.0;   // 1 细；3 粗
    double corner_radius = 0.0;   // 0 直角
    double skew          = 0.0;   // 倾斜
    bool   isometric     = false; // 等距
    bool   ortho         = false; // 正交折线（地铁图）
    // 纹理
    Texture tex          = Texture::None;
    double  tex_density  = 0.0;   // 0..1
    // 颜色
    Rgb    fg            = Rgb{220,220,220};
    Rgb    bg            = Rgb{0,0,0};
    Rgb    accent        = Rgb{80,140,255};
    double contrast      = 1.0;   // 0.5..2.0
    double saturation    = 1.0;   // 0..2
    bool   mono          = false;
    bool   duotone       = false;
    // 字形
    FontFeat font        = FontFeat::Mono;
    double   letter_spacing = 0.0; // em
    bool     upper        = false;
    // 效果
    Effect effect        = Effect::None;
    double effect_strength = 0.5;
    // 布局
    int    grid_step     = 0;     // 0 无网格
    int    gap           = 1;     // 留白
    int    cols          = 1;     // 栏数
    bool   full_box      = false;
    bool   box_double    = false;
};

}  // namespace termchart::style
```

#### 5.22.2 一个样式的完整定义

```cpp
// style/presets/terminal.hpp
Preset solarized_dark() {
    StyleParams p;
    p.fg = Rgb{131,148,150};
    p.bg = Rgb{0,43,54};
    p.accent = Rgb{38,139,210};
    p.font = FontFeat::Mono;
    p.grid_step = 0;
    return Preset{"solarized-dark", p, nullptr};   // 无专属装饰
}

// style/presets/handdrawn.hpp
Preset sketch() {
    StyleParams p;
    p.jitter = 3.4;
    p.overshoot = 9.0;
    p.line_width = 2.0;
    p.tex = Texture::Paper;
    p.tex_density = 0.3;
    p.font = FontFeat::Hand;
    return Preset{"sketch", p, &sketch_extra};     // 有专属装饰
}
```

#### 5.22.3 原语与装饰件（原语 9 个闭合，装饰件 120 个）

这里之前写成"装饰原语 60 个"，是把两层混了：**原语必须是原子的、数量闭合的**，60 条不叫原语，叫"效果"。按三条判据切开后：

**原语的判据**（三条都要过）：

1. 对应**恰好一个** backend 绘制入口（`draw_*`），多一个就不是原语；
2. **不可再拆**——拆开后的两半必然一个是原语、一个不是，否则它本来就是两个；
3. **数量闭合**——能穷举"改变一次绘制结果"的全部自由度，穷举完就停。

**按自由度穷举，只有 5 类自由度、9 个原语：**

| 自由度 | # | 原语 | 签名 | 覆盖的表达 |
|---|---|---|---|---|
| 几何形状 | 1 | `stroke_path` | `(path, width, cap, join, dash)` | 所有线条类：折线、边框、箭头轴、网格 |
| 几何形状 | 2 | `fill_region` | `(path, fill, even_odd)` | 所有面类：柱、面、环、区块 |
| 几何形状 | 3 | `stamp` | `(at, glyph_or_block, scale, rot)` | 一切"落一个东西"：点、像素块、braille 点、符号、图钉 |
| 几何变形 | 4 | `warp` | `(path, field: (x,y)->(x,y))` | 抖动、CRT 弯曲、等距投影、像素量化、球面化 —— **这五个"效果"其实是同一个坐标映射** |
| 几何变形 | 5 | `offset` | `(path, dx, dy, repeat)` | 阴影、过冲、多重描边、错版印刷 |
| 通道调制 | 6 | `modulate` | `(path, ch: width\|color\|alpha, curve)` | 收尖、笔压、渐变、粗细呼吸、淡出 |
| 图层合成 | 7 | `composite` | `(layer, mode, kernel)` | 发光、柔化、浮雕、双色映射、正片叠底 |
| 材质覆盖 | 8 | `tile` | `(region, pattern, origin, angle)` | 半调网点、排线、点绘、扫描线、网格、纸纹、颗粒 —— **这七个是同一个平铺 + 同一个裁切** |
| 裁剪可见 | 9 | `clip` | `(region, anchor)` | 扫描线裁切、打字机、扫出、放大镜、进度揭示 |

**为什么正好 9 个**：一次绘制能被改变的地方只有——**画什么形状**（1–3）、**形状在哪**（4–5）、**通道怎么变**（6）、**和下层怎么合**（7）、**表面铺什么**（8）、**哪里可见**（9）。再往上一层就必须同时动两样，那就已经是组合，不是原语。所以 9 是闭合的，**这个数字从此不该再变**。

**装饰件（ornament）= 原语 × 具名配方 × 默认参数，120 个：**

`halftone_fill`、`glow_effect`、`paper_texture` 这些名字都是**装饰件**，不是原语——`halftone_fill` 实际是 `tile(halftone) + clip(region)`，`glow_effect` 是 `composite(screen, blur) × 3`，`paper_texture` 是 `tile(noise) + composite(multiply)`。给它们名字是因为样式表要引用，不是因为它们是原子的。

| 族 | 数量 | 装饰件 | 主用原语 |
|---|---|---|---|
| 手作 A | 20 | jitter / overshoot / taper / wobble / bleed / blot / smudge / hatch / stipple / cross-hatch / scribble / dry-brush / wet-edge / splatter / eraser / pencil-grain / charcoal-dust / ink-pool / quill / crayon | warp, offset, modulate, tile |
| 印刷 B | 20 | halftone / rosette / misregistration / letterpress / emboss-ink / dot-gain / trapping / overprint / duotone / tritone / riso-grain / screen-tone / moiré / woodcut / engraving / linocut / screenprint / stamp-ink / thermal-fax / docket | tile, offset, composite |
| 显示 C | 20 | scanline / crt-curve / vignette / phosphor / chroma-bleed / aperture-grille / slot-mask / interlace / ghosting / bloom / afterglow / sync-tear / barrel-distort / dot-triad / shadow-mask / pixelate / dither-bayer / dither-floyd / palette-quantize / subpixel-fringe | tile, warp, composite, stamp |
| 材质 D | 20 | grain / paper-fiber / washi / canvas / kraft / vellum / foil / chrome / holographic / glass-blur / frosted / ceramic / clay / concrete / brushed-metal / rubber / leather / fabric-weave / marble-vein / watercolor-wash | tile, composite, modulate |
| 立体 E | 20 | drop-shadow / long-shadow / inner-shadow / bevel / emboss-neumorph / extrude / inner-glow / specular / rim-light / ambient-occlusion / glass-morphism / glass-refraction / frosted-glass / isometric / cabinet / cavalier / voxel-step / depth-fade / parallax-layer / displacing-shade | offset, composite, warp |
| 图形几何 F | 20 | polar-grid / radial-burst / concentric-ring / spiral / hex-grid / triangular-grid / voronoi-cell / delaunay-edge / contour-band / iso-line / stream-line / flow-field / lissajous / moiré-ring / sunburst / guilloche / spirograph / harmonograph / phyllotaxis / turing-pattern | warp, stroke, tile |

**120 条装饰件的三条纪律**：

- 每个装饰件**必须声明它由哪几个原语组成**（写进 catalog 的 `composed_of` 字段），声明不出来的不允许进表——那说明它偷偷写了绘制代码；
- 每个装饰件只暴露**参数**，不暴露绘制逻辑，`render()` 是原语的固定串联；
- 单测打在**原语**上（9 个 × 8–12 条断言），金标打在**装饰件**上（120 个 × 3 组参数），样式层只做"参数 + 装饰件名"的组装。测试量从"60 个原语各测一遍"降到"9 个原语穷测 + 120 个组合抽测"，且覆盖率更高。

#### 5.22.4 复杂度额度（按"做足"设计）

| 部分 | 数量 | 单件 | 说明 |
|---|---|---|---|
| 参数模型 + Preset 接口 | 1 | 400 行 | 一次写好 |
| 原语（闭合 9） | 9 | 40–90 行 | 每个对应一个 backend 入口，数量此后不变 |
| 装饰件（具名组合） | 120 | 10–30 行 | 声明 `composed_of`，只是原语的固定串联 |
| 参数表（JSON + 生成器） | 1,221 组 | 15–25 行 | 数据，不是代码 |
| **专属装饰** | **每个 P0/P1 样式各一个（约 220 个）** | 50–250 行 | **不设上限** |
| 每样式 example | 1,221 个 | 40–120 行 | 一个样式一个可跑例子 |
| 主题系统 | 6 | 200 行 | light / dark / high-contrast / sepia / muted / mono |
| golden | 1,221 × 6 槽 × 4 档 = 29,280 张 | — | 每样式每槽每色深一张 |
| 原语单测 | 9 个 × 8–12 条 | — | 边界 / 单调 / 幂等 / 反转可复原 |
| 装饰件金标 | 120 个 × 3 组参数 | — | 组三档参数，比原语覆盖更宽 |

**放开的地方：**

- 专属装饰不再是"约 10 个"，而是**每个要交付的样式都可以有**，P0/P1 约 400 个必配。
- 每个样式允许 50–250 行**签名细节**代码（见 §5.22.5），不是只靠参数差异。
- 每个样式配一个 example，能单独跑、单独看图。
- golden 从"40 张矩阵"扩到"每样式每槽每档一张"，共 29,280 张。

**仍然保留参数表的原因**（与行数无关）：降级行为统一、原语可单测、catalog 可校验。

#### 5.22.5 签名细节（每样式专属代码）

参数只能表达"通用差异"（颜色、纹理、抖动、圆角）。真正让人一眼认出"这就是那个风格"的，是每样式独有的那一小段代码。

| 样式 | 签名细节 |
|---|---|
| economist | 标题左侧红色竖条、数据点用红方块、右上角红色小三角 |
| financial-times | 粉纸底色压印、衬线数字、顶部与底部各一条细线 |
| wsj | 三栏正文、首字下沉、灰色点线分隔 |
| bloomberg | 橙色高亮行、黑底密集数字、涨绿跌红（反色） |
| vaporwave | 地平线网格、粉紫渐变、落日圆、日文字符点缀 |
| cyberpunk | 霓虹青紫描边、扫描线、故障风错位切片 |
| blueprint | 标题栏（项目/图号/比例/日期）、尺寸标注线、箭头 |
| subway-map | 45°/90° 折线、站点空心圆、线路名沿线排布 |
| excel | 列标 A/B/C、行号 1/2/3、选中单元格蓝框 |
| ggplot2 | 灰底白网格、轴标签灰色小字、图例在右侧 |
| 水墨 | 墨色分五级、边缘晕染、留白比例固定 |
| 浮世绘 | 平面色块、粗轮廓、波浪纹边框、印章红方 |
| 收据 | 顶部店名居中、`- - -` 分隔、底部条码占位 |
| 打孔卡 | 矩形孔阵列、列号、左上角切角 |
| CRT | 四角弯曲、扫描线、中心亮边缘暗 |
| 新拟态 | 同色底、左上白影、右下黑影、微凸起 |
| 玻璃拟态 | 半透明面板、背景模糊、1px 高光边 |
| 包豪斯 | 三原色圆/方/三角、粗黑线、几何构图 |
| 孟菲斯 | 撞色几何碎片、波浪线、随机小圆点 |
| 年报 | 顶部 KPI 大字、增长率箭头、页脚免责小字 |

**规则：**

1. 签名细节必须**可关闭**——ASCII 档自动退化为纯结构。
2. 签名细节必须**幂等**（同 seed 重复施加结果一致）。
3. 签名细节**不改数据语义**——只动外观，不动几何对应的数值。
4. 签名细节由样式自己持有，不写进 `StyleParams`（参数是通用量，细节是个别代码）。

### 5.23 样式组合与降级矩阵

**组合顺序（后覆盖前）：**

```
base scene
  → theme.apply（颜色/尺度/边框）
  → preset.decorate（形状/纹理/抖动）
  → user_override（显式设置优先）
```

**降级矩阵（四档 × 每族）：**

| 族 | 真彩 | 256 色 | 16 色 | ASCII |
|---|---|---|---|---|
| A 手绘 | 全量 | 关纹理 | 关抖动 | 线型区分 |
| B 工程 | 全量 | 关网格 | `+-\|` | `+-\|` |
| C 印刷 | 全量 | 关底色 | 关衬线 | 等宽 |
| D 工具 | 全量 | 关阴影 | 关强调色 | 边框区分 |
| E 终端 | 全量 | 全量 | 全量 | 全量 |
| F UI | 全量 | 关阴影 | 关圆角 | 一致 |
| G 亚文化 | 全量 | 关渐变 | 关撞色 | 一致 |
| H 东方 | 全量 | 关晕染 | 关金线 | 一致 |
| I 网页 | 全量 | 关模糊 | 关渐变 | 一致 |
| J 介质 | 全量 | 关纹理 | 一致 | 一致 |
| K 数据新闻 | 全量 | 关注释框 | 关强调色 | 保留柱线 |
| L 游戏 | 全量 | 降 16 色板 | 关扫描线 | 保留像素块 |
| M 科学 | 全量 | 关连续色阶 | 关色标 | 保留等值线 |
| N 金融 | 全量 | 关热力 | 关副图阴影 | 保留阴阳线 |
| O 工业 | 全量 | 关报警闪烁 | 关七段 | 保留仪表框 |
| P 音频 | 全量 | 关频谱色阶 | 关峰值灯 | 保留波形 |
| Q 街头 | 全量 | 关喷漆颗粒 | 关错位 | 保留粗描边 |
| R 建筑 | 全量 | 关填充 | 关材质线 | 保留墙线 |
| S 二次元 | 全量 | 关网点 | 关渐变 | 保留粗描边 |
| T 天文 | 全量 | 关连续色阶 | 关极坐标网格 | 保留点阵 |

**每格出 golden，共 88 张基准图（20 族 × 4 档）。**

### 5.24 样式交付优先级

| 档 | 数量 | 交付条件 | 代表 |
|---|---|---|---|
| **P0** | 60 | M4 必交付，族内代表 | sketch, minimal, blueprint, paper, mono, excel, matplotlib, ggplot2, echarts, solarized-dark, dracula, gruvbox-dark, material, ant-design, newspaper, economist, vaporwave, cyberpunk, neumorphism, receipt … |
| **P1** | 160 | M5 | 各家族第二、三代表 + 终端族高频 |
| **P2** | 520 | M6 | 族内中长尾 |
| **P3** | 480 | M7–M8 / 社区贡献 | 复古、小众、专业垂直 |

**P0 选择标准（写死）：**

1. 每个家族至少 3 个（20 族 × 3 = 60，P0 正好 60）
2. 终端族（E）至少 12 个（这是母语平台）
3. 数据工具族（D）至少 12 个（这是最直接的对标）
4. 门面展示用得上的优先

### 5.25 样式层防雷

- 抖动最小粒度是**半格**，低于此在字符格上是噪声。
- 过冲不得越过组边界，否则会被 `apply_animation` 当成数据截断。
- 纹理类装饰（纸纹、扫描线）必须在 ASCII 档自动关闭。
- **所有装饰必须幂等**：`decorate(decorate(s)) == decorate(s)`（同 seed）。
- **参数表是数据，不是代码**：1,221 组参数放 `catalog.json`，由生成器出 C++ 头，**不手写 1,221 个函数**。
- **专属装饰必须能降级**：任何一个专属装饰在 ASCII 档不能导致崩溃或不可读。
- **家族边界要清楚**：K/L 与 D 的区别是"编辑排版" vs "工具默认"；N/O 的区别是"交易语义" vs "过程量语义"。跨族重复的样式只允许出现一次，其余以参数别名接入。

---

## 6. 动画内核设计（L1）

### 6.1 时钟模型（8 类）

| 类型 | 语义 | 用途 |
|---|---|---|
| `AbsoluteClock` | `tick(now)`，首 tick 为起点 | GUI（【现状】`Chart::tick(now)`） |
| `IncrementalClock` | `tick(dt)` 累加 | 帧循环（【现状】`AnimationState::tick(dt)`） |
| `ManualClock` | `set(t)` 手动设时刻 | CI / headless / 导出帧序列 |
| `SharedClock` | 一份时间，多订阅者 | 多图联动 |
| `PausedClock` | 包装任意时钟，冻结 | 交互暂停 |
| `ScaledClock` | 包装，时间 × speed | 慢放 / 快放 / scrub 时 speed=0 |
| `ReversedClock` | 包装，`t → 1-t` | 倒放 / 退场反向 |
| `LoopClock` | 包装，`t mod period` | 循环氛围（脉冲、扫描、呼吸） |

**帧率无关性**是硬要求：进度只依赖累计 elapsed，不依赖帧数。所有时钟共用同一接口：

```cpp
namespace termchart::animation {
class Clock {
public:
    virtual ~Clock() = default;
    virtual double now() const noexcept = 0;              // 秒
    virtual void   advance(double real_dt) noexcept = 0;  // 真实时间推进
};

class ManualClock final : public Clock { double t_ = 0.0; /* set(t) */ };
class ScaledClock final : public Clock { Clock* inner_; double speed_; };
class LoopClock   final : public Clock { Clock* inner_; double period_; };
}  // namespace termchart::animation
```

### 6.2 缓动全量目录（63 条内置）

现状只有 7 条（Linear + Quad×3 + Cubic×3），按 easings.net + Penner 原始口径补齐到 63 条：

| 家族 | 成员 | 数学形态 | 输出口径 |
|---|---|---|---|
| Linear | Linear | \(t\) | [0,1] |
| Sine | In / Out / InOut | \(1-\cos(\pi t/2)\)、\(\sin(\pi t/2)\) | [0,1] |
| Quad | In / Out / InOut | \(t^2\) | [0,1] |
| Cubic | In / Out / InOut | \(t^3\) | [0,1] |
| Quart | In / Out / InOut | \(t^4\) | [0,1] |
| Quint | In / Out / InOut | \(t^5\) | [0,1] |
| Sextic | In / Out / InOut | \(t^6\) | [0,1] |
| Septic | In / Out / InOut | \(t^7\) | [0,1] |
| Octic | In / Out / InOut | \(t^8\) | [0,1] |
| Nonic | In / Out / InOut | \(t^9\) | [0,1] |
| Decic | In / Out / InOut | \(t^{10}\) | [0,1] |
| Expo | In / Out / InOut | \(2^{10t-10}\)、\(1-2^{-10t}\) | [0,1] |
| Circ | In / Out / InOut | \(1-\sqrt{1-t^2}\)、\(\sqrt{1-(t-1)^2}\) | [0,1] |
| Back | In / Out / InOut | \(c_3 t^3 - c_2 t^2\)（自身越格） | **钳位 [0,1]** |
| Elastic | In / Out / InOut | 指数衰减 × 正弦（振荡越格） | **钳位 [0,1]** |
| Bounce | In / Out / InOut | 分段抛物线 | [0,1] |
| Power | In / Out / InOut | \(t^n\)，\(n\) 运行时可配 | [0,1] |
| Smoothstep | — | \(3t^2-2t^3\) | [0,1] |
| Smootherstep | — | \(6t^5-15t^4+10t^3\) | [0,1] |
| Parabolic | In / Out | \(2t^2\)、\(1-2(1-t)^2\) | [0,1] |
| Logistic | — | \(1/(1+e^{-k(t-0.5)})\) 归一化 | [0,1] |
| Gaussian | — | \(1-e^{-k t^2}\) 归一化 | [0,1] |
| Hermite | — | 三次 Hermite 基 | [0,1] |
| CatmullRom | — | Catmull-Rom 段，端点切线钳位 | [0,1] |
| Step | — | 阶梯（`t < 0.5 ? 0 : 1`） | {0,1} |
| Impulse | — | 单峰脉冲（有去程与回程） | [0,1] |
| DoubleBack | — | 两段 Back 串联 | **钳位 [0,1]** |
| Anticipate | — | 反向预动后冲出（动画十二法则） | **钳位 [0,1]** |
| Overshoot | — | 冲出后回稳 | **钳位 [0,1]** |
| Spring | — | 解析解采样成曲线（见 §6.3） | **钳位 [0,1]** |
| **合计** | **63 条** | | |

**口径变化（相对 v0.1）**：v0.1 写"刻意不带 Back/Elastic"，v0.2 起改为**带上、但曲线输出钳位到 [0,1]**。越格手感通过**元素级幅度**实现（几何目标 × `(1 + amplitude)`），不由曲线输出越界——这样既拿回手感，又不破坏"输出恒在 [0,1]"的契约与 R4。

**独立条数**：63 条里 4 条非独立——Parabolic In/Out ≡ Quad In/Out（系数 ×2 变体，输出越界已按钳位口径处理）、Smoothstep ≡ Hermite h₀₁（同式不同口径单列）、CatmullRom 是段间插值的缓动化采样。**独立缓动 59 条**（错误清单 E5）；63 仍为内置条数。

**实现结构**：63 条不写 63 份公式，按 §4.2 的 **29 家族口径**展开——10 个基函数（In 版）+ 1 个方向变换 + 1 个钳位（覆盖 Back / Elastic 两族与 DoubleBack / Anticipate / Overshoot / Spring 共 10 条）；Back / Elastic / Anticipate / Overshoot 复用 `poly.hpp` 与 `exponential.hpp`，Smoothstep / Smootherstep / Hermite / CatmullRom 复用 `interp.hpp`。

### 6.3 参数化缓动（8 类）

```cpp
struct CubicBezier { double x1, y1, x2, y2; };

enum class StepJump { End, None, Both };
struct Steps  { int n = 4; StepJump jump = StepJump::End; };

struct Spring { double stiffness = 170.0, damping = 26.0, mass = 1.0; };

struct Keyframe { std::vector<std::pair<double, double>> points; };  // (t, value)

struct Power       { double n = 2.0; };
struct Damped      { double omega = 12.0, zeta = 0.4, amplitude = 1.0; };
struct Ramp        { double hold_in = 0.0, hold_out = 0.0; };        // 两端驻留
struct TableEasing { std::span<const double> samples; };              // 采样表，线性插值

using EasingFn = std::variant<
    math::Easing,          // 63 条内置
    CubicBezier, Steps, Spring, Keyframe,
    Power, Damped, Ramp, TableEasing>;

double apply_easing(const EasingFn& fn, double t) noexcept;   // 恒 ∈ [0,1]
```

- `CubicBezier`：牛顿迭代 3 次 + 二分兜底，保证非单调区间也收敛。
- `Spring`：**三支解析解**（欠阻尼振荡 / 临界 / 过阻尼），无迭代、确定性，可直接 golden。
- `Keyframe`：分段线性或带缓动，端点钳位。
- `Power`：`t^n`，`n` 运行时可配，覆盖所有"某次方"家族的统一入口。
- `Damped`：阻尼振荡，用于相机震动、里程碑脉冲等需要"衰减尾巴"的场合。
- `Ramp`：两端驻留（先等、后走、再等），用于编排层的 hold 段。
- `TableEasing`：外部采样表（例如从设计稿导出的贝塞尔），线性插值 + 端点钳位。
- `math::Easing` 从 7 个扩到 63 个，`uint8_t` 底类型足够（63 < 256），ABI 安全。

### 6.4 插值与空间（6 类）

| 类型 | 空间 | 说明 |
|---|---|---|
| 标量 | 线性 | lerp |
| 点 / 矩形 | 线性 | 逐分量 |
| 颜色 | **Oklab** | 比 LAB 更均匀，蓝紫区不过偏、不过灰 |
| 路径 | 弧长参数化 | 对数轴更准；截断支持三模式（ScreenX / ArcLength / DataSpace） |
| 集合 | key 匹配 + 补位 | 更新动画的增删（新增走 Enter、消失走 Exit） |
| 矩阵 | 分解插值 | 平移 / 旋转 / 缩放分别插，供相机动词使用 |

颜色为什么从 LAB 换 Oklab：RGB 直插在蓝→黄之间过灰；LAB 在蓝紫区有可感知偏移；Oklab 中间更亮更稳。实现约 60 行（矩阵换算 + 立方根）。

### 6.5 时间语义（写死）

- `progress ∈ [0,1]`；`≤0` → 组内几何全丢（组标记保留）；`≥1` → 原样返回。
- `duration ≤ 0` → 瞬间完成；`delay < 0` → 按 0；非有限值 → 忽略、进度按 1.0。
- 支持 `restart()` / `reverse()` / `seek(t)` / `speed(s)`。
- `LoopClock` 的相位定义成 `t mod period`，保证 scrub 之后再做一次 tick 与连续播放结果一致（可测）。

---

## 7. 动画动词目录（L2）

### 7.0 先说结构：1,028 个动画，8 个几何算子

与样式层（§5.0）同一个思路：**动画不是 1,028 个独立实现。**

1,028 个动画归根到底只动八种东西：

| 算子 | 作用 | 覆盖动画比例 |
|---|---|---|
| `clip` | 截断（X / Y / 半径 / 角度 / 遮罩） | 约 26% |
| `scale` | 生长 / 收缩（从锚点） | 约 18% |
| `translate` | 平移 | 约 14% |
| `alpha` | 透明度 | 约 16% |
| `morph` | 顶点 / 形状 / 颜色空间变形 | 约 12% |
| `texture` | 纹理 / 图案 / 色调 | 约 7% |
| `path` | 沿路径行进（轨迹运动） | 约 4% |
| `light` | 亮度 / 发光 / 阴影 / 高光 | 约 3% |

```
1,028 动画 = 8 个算子 + 1,028 组"动画配方"（算子 × 参数 × 锚点 × 顺序 × 方向） + 约 60 个专属实现
```

**为什么必须这样分层**：如果 1,028 个动画各写一套，就会有 1,028 套"什么时候算结束""结束帧是哪一帧"的判断，golden 无法统一断言。算子收敛到 8 个，结束语义就只有 8 种。

**配方的四个自由度**（这是 1,028 能"真实可数"而不是凑数的原因）：

| 自由度 | 取值 | 说明 |
|---|---|---|
| 方向 | up / down / left / right（另有 diagonal / radial / in / out） | 同一动词的几何朝向 |
| 幅度 | subtle 0.5× / normal 1× / strong 1.6× / extreme 2.4× | 位移或缩放倍数 |
| 缓动 | 63 条 + 8 类参数化（见 §6） | 时间曲线 |
| 锚点 | 起点 / 终点 / 中心 / 质心 / 基线 / 指定点 | 变换原点 |

**这四维在实现层面是数据，不是代码**：`AnimationSpec` 里 `verb` 只表示"配方名"，方向 / 幅度 / 缓动 / 锚点全是字段。所以"1,028 个动画"落到代码上是 1,028 行 catalog 记录 + 8 个算子 + 60 段专属代码，与样式层完全同构。

### 7.1 动画目录（12 组，1,028 个）

> **计数口径（错误清单 B14）**：1,028 条 catalog 记录的**基础项是 312**（40+20+30+30+30+20+30+40+20+20+20+12）——方向 / 幅度 / 相位是参数展开。按 §17.29 三问"同一函数换参数不算项"：只在 T1 账计 1,028，能力数计 312（与 §18.1 动画 L1=312 对齐）。

| 组 | 名称 | 数量 | 展开口径 |
|---|---|---|---|
| A | 出现 Enter | 160 | 40 基础 × 4 方向 |
| B | 退场 Exit | 80 | 20 基础 × 4 方向 |
| C | 更新 Update | 60 | 30 基础 × 2 驱动（数据 / 视图） |
| D | 状态过渡 Transition | 60 | 30 基础 × 2 向（前进 / 回退） |
| E | 强调 Emphasis | 120 | 30 基础 × 4 幅度（subtle / normal / strong / extreme） |
| F | 相机 Camera | 40 | 20 基础 × 2 投影（透视 / 正交） |
| G | 氛围 Ambient | 60 | 30 基础 × 2 层（前景 / 背景） |
| H | 图表专项 Chart-specific | 200 | 40 图种 × 5 出场方式 |
| I | 数据叙事 Narrative | 80 | 20 叙事动作 × 4 节奏（快 / 中 / 慢 / 手动） |
| J | 交互反馈 Interaction | 60 | 20 反馈动词 × 3 相位（hover / press / release） |
| K | 加载 / 空态 / 错误 | 60 | 20 状态动词 × 3 场景 |
| L | 庆祝与成就 | 48 | 12 庆祝动作 × 4 强度 |
| **合计** | | **1,028** | |

#### A 出现（Enter，160 = 40 × 4 方向）

| # | 基础动词 | 说明 | 算子 | 典型图种 |
|---|---|---|---|---|
| A01 | `grow` | 从基线生长 | scale | 柱状、面积 |
| A02 | `draw` | 描边绘制（路径按长度出） | path | 折线、面积轮廓 |
| A03 | `clip` | 按轴截断揭开 | clip | 折线、散点、热力 |
| A04 | `fade` | 透明度渐显 | alpha | 通用 |
| A05 | `zoom` | 从中心放大 | scale | 散点、气泡 |
| A06 | `slide` | 从侧推入 | translate | 卡片、标签、图例 |
| A07 | `unfold` | 折叠展开（0→h） | scale | 分组柱、树图 |
| A08 | `sweep` | 扇形扫出（角度扫描） | clip | 饼图、环图、雷达 |
| A09 | `iris` | 圆形开孔揭示 | clip | 强调单区、地图 |
| A10 | `wipe` | 横向擦除揭示 | clip | 面积、地图 |
| A11 | `type` | 打字机 | texture | 标题、注释 |
| A12 | `count-up` | 数字滚动到目标 | morph | KPI 数字 |
| A13 | `word-fade` | 逐词淡入 | alpha | 标题、说明 |
| A14 | `pop` | 从 0 弹性弹出 | scale | 散点、标记 |
| A15 | `drop` | 从上方落下带反弹 | translate | 标记、气泡 |
| A16 | `flip` | 绕轴翻转出现 | morph | 卡片、指标块 |
| A17 | `rotate` | 旋转进入 | morph | 环形图、仪表 |
| A18 | `mask-reveal` | 遮罩逐格揭示 | clip | 位图、热力 |
| A19 | `blur-in` | 从模糊到清晰 | texture | 背景层、大标题 |
| A20 | `focus-in` | 景深从虚到实 | texture | 3D、地图 |
| A21 | `stretch` | 从一线拉宽 | scale | 分隔线、条形 |
| A22 | `squeeze` | 两端闭合后展开 | scale | 面板 |
| A23 | `assemble` | 分块拼装（部件归位） | translate | 复合图、仪表盘 |
| A24 | `trace` | 沿轮廓描线 | path | 手绘、地图边界 |
| A25 | `sketch-in` | 多遍抖动描出 | path + texture | 手绘族专属 |
| A26 | `scatter-in` | 粒子汇聚成形状 | translate | 散点、热力 |
| A27 | `ripple-out` | 从一点扩散出图 | clip | 雷达、极坐标 |
| A28 | `cascade` | 自上而下逐层落位 | translate | 堆叠、桑基 |
| A29 | `domino` | 依次倾倒落位 | morph | 卡片组、KPI 组 |
| A30 | `spring-in` | 弹簧入场（有超调） | scale | 通用（物理时钟） |
| A31 | `inertia-in` | 惯性滑入 | translate | 滑动面板 |
| A32 | `glow-up` | 亮度从 0 亮起 | light | 霓虹、示波器 |
| A33 | `unveil` | 幕布上提 | clip | 整图 |
| A34 | `spin-up` | 自转加速到位 | morph | 饼图、齿轮 |
| A35 | `grow-stack` | 堆叠段自下而上累加 | scale | 100% 堆叠 |
| A36 | `axis-in` | 坐标轴先画出来 | path | 通用（入场第一步） |
| A37 | `legend-in` | 图例逐项出现 | alpha + translate | 通用 |
| A38 | `annot-in` | 注释与引线同步出现 | path + alpha | 数据新闻族 |
| A39 | `band-in` | 置信带从线向上下张开 | scale | 区间图 |
| A40 | `grid-in` | 网格线渐显 | alpha | 通用 |

**× 4 方向**：`up / down / left / right`（`radial`、`diagonal` 归 H 组图表专项，避免重复计数）。例如 `grow-up`、`draw-right`、`slide-in-left`、`wipe-down`。共 40 × 4 = **160**。

#### B 退场（Exit，80 = 20 × 4 方向）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| B01 | `shrink` | 反向生长 | scale |
| B02 | `fade` | 透明度渐隐 | alpha |
| B03 | `slide` | 向侧推出 | translate |
| B04 | `erase` | 反向擦除 | clip |
| B05 | `dissolve` | 溶解（颗粒化消失） | texture |
| B06 | `zoom` | 缩小退场 | scale |
| B07 | `collapse` | 折叠收拢 | scale |
| B08 | `drop` | 下落消失 | translate |
| B09 | `flip` | 翻转消失 | morph |
| B10 | `scatter` | 散开消失 | translate |
| B11 | `blur-out` | 从清晰到模糊 | texture |
| B12 | `shred` | 纵向切条错位消失 | clip |
| B13 | `burn-out` | 燃尽（边缘焦化） | texture |
| B14 | `suck-in` | 被吸入一点 | translate + scale |
| B15 | `retract` | 收回（反向描边） | path |
| B16 | `deconstruct` | 拆解成部件飞出 | translate |
| B17 | `dim-to-ghost` | 淡成残影 | alpha + light |
| B18 | `shrink-to-dot` | 收成一点 | scale |
| B19 | `curtain` | 幕布落下 | clip |
| B20 | `unwrite` | 反向擦字 | texture |

**× 4 方向**：`up / down / left / right`。共 20 × 4 = **80**。

#### C 更新（Update，60 = 30 × 2 驱动）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| C01 | `tween-value` | 柱高 / 点位置 tween | scale |
| C02 | `move` | 平移到新位置 | translate |
| C03 | `morph` | 形状渐变（顶点对应） | morph |
| C04 | `reorder` | 换位（排序变化） | translate + morph |
| C05 | `sort-shuffle` | 洗牌式重排 | translate |
| C06 | `axis-interpolate` | 轴范围平滑变化 | morph |
| C07 | `rescale` | 比例尺切换 | scale |
| C08 | `recolor` | 颜色渐变 | texture |
| C09 | `restack` | 堆叠顺序变化 | translate |
| C10 | `relabel` | 标签跟随移动 | translate |
| C11 | `pulse-update` | 更新瞬间的强调脉冲 | scale |
| C12 | `trail` | 移动拖尾 | texture |
| C13 | `interpolate-path` | 折线路径插值 | morph |
| C14 | `grow-segment` | 新增段从 0 长出 | scale |
| C15 | `shrink-segment` | 删除段收回 | scale |
| C16 | `splice` | 中间插入并被撑开 | translate |
| C17 | `merge` | 两条数据合并成一条 | morph |
| C18 | `split` | 一条拆成两条 | morph |
| C19 | `cross-update` | 旧值淡出、新值淡入（同位） | alpha |
| C20 | `digit-roll` | 数字逐位翻转（里程表） | morph |
| C21 | `needle-swing` | 指针摆到新值 | morph |
| C22 | `bar-race` | 排名竞速位移 | translate |
| C23 | `area-refill` | 面积重填（旧面积下沉） | clip |
| C24 | `heat-shift` | 热力格更新 | texture |
| C25 | `node-reposition` | 力导向节点重排 | translate |
| C26 | `edge-reroute` | 连线改道 | path |
| C27 | `zoom-to-fit` | 更新后自动适配视野 | scale + translate |
| C28 | `window-shift` | 滚动窗口位移（实时流） | translate |
| C29 | `incremental-append` | 追加一点并推挤左侧 | translate |
| C30 | `stale-flash` | 旧数据标记过期（闪一次） | light |

**× 2 驱动**：`data-driven`（数据变了）/ `view-driven`（视图变了，例如窗口缩放、主题切换）。同一动词两种触发源，结束语义不同（前者对齐数据、后者对齐布局），共 30 × 2 = **60**。

#### D 状态过渡（Transition，60 = 30 × 2 向）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| D01 | `theme-fade` | 主题切换渐变 | texture |
| D02 | `reflow` | 布局重排（FLIP） | translate + scale |
| D03 | `morph-chart` | 图表类型切换（柱↔折线） | morph |
| D04 | `crossfade` | 新旧交叉淡入淡出 | alpha |
| D05 | `shared-element` | 共享元素过渡 | translate + scale |
| D06 | `view-transition` | 整视图过渡 | alpha + translate |
| D07 | `border-morph` | 边框样式渐变 | texture |
| D08 | `font-swap` | 字号 / 字重过渡 | morph |
| D09 | `palette-shift` | 调色板迁移 | texture |
| D10 | `density-shift` | 信息密度切换 | translate + alpha |
| D11 | `layout-flip` | 网格列数切换（FLIP） | translate |
| D12 | `aspect-change` | 画布宽高比变化 | scale |
| D13 | `orientation` | 横竖屏切换重排 | translate + morph |
| D14 | `stack-to-group` | 堆叠↔分组 | morph |
| D15 | `lin-to-log` | 线性↔对数轴 | morph |
| D16 | `cartesian-to-polar` | 直角↔极坐标 | morph |
| D17 | `2d-to-3d` | 平面↔立体 | morph |
| D18 | `small-to-large` | 缩略图↔大图 | scale + translate |
| D19 | `panel-swap` | 侧栏内容替换 | translate + alpha |
| D20 | `tabs-slide` | 标签页滑动指示 | translate + clip |
| D21 | `accordion` | 手风琴展开收起 | scale |
| D22 | `modal-in` | 弹窗进入（背景压暗） | scale + alpha |
| D23 | `drawer` | 抽屉滑出 | translate |
| D24 | `toast` | 通知浮入 | translate + alpha |
| D25 | `sheet` | 底部面板升起 | translate + scale |
| D26 | `tooltip-morph` | 提示框跟随并改形 | translate + morph |
| D27 | `selection-move` | 选中框移动到新目标 | translate + scale |
| D28 | `focus-ring` | 焦点环迁移 | translate + light |
| D29 | `step-forward` | 步骤前进（第 n → n+1 屏） | translate + alpha |
| D30 | `stage-swap` | 舞台整场换景 | clip + alpha |

**× 2 向**：`forward`（前进）/ `reverse`（回退，时间轴反向并交换起止）。同一配方双向可用，共 30 × 2 = **60**。

#### E 强调（Emphasis，120 = 30 × 4 幅度）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| E01 | `pulse` | 心跳式缩放 | scale |
| E02 | `flash` | 闪烁 | alpha |
| E03 | `shake` | 抖动 | translate |
| E04 | `swing` | 摆动 | morph |
| E05 | `wobble` | 摇晃 | morph |
| E06 | `jello` | 果冻形变 | morph |
| E07 | `heartbeat` | 双跳 | scale |
| E08 | `tada` | 强调欢呼 | morph |
| E09 | `rubber-band` | 橡皮筋拉伸回弹 | scale |
| E10 | `bounce` | 弹跳 | translate |
| E11 | `head-shake` | 摇头否定 | translate |
| E12 | `glow-pulse` | 发光脉冲 | light |
| E13 | `underline-draw` | 下划线描出 | clip |
| E14 | `marker-bounce` | 标记上下跳 | translate |
| E15 | `badge-pop` | 徽标弹出 | scale |
| E16 | `spotlight` | 聚光（其余变暗） | alpha + light |
| E17 | `dim-others` | 其余降亮（联动高亮） | alpha |
| E18 | `arrow-ping` | 箭头指向并回弹 | translate |
| E19 | `number-flip` | 数字翻牌强调 | morph |
| E20 | `bar-highlight` | 柱子高亮描边 | light + clip |
| E21 | `line-thicken` | 线宽瞬增 | scale |
| E22 | `halo` | 光晕扩散 | light |
| E23 | `vibrate` | 高频微振 | translate |
| E24 | `shimmer` | 掠光扫过 | texture |
| E25 | `breathe` | 缓慢呼吸 | scale + light |
| E26 | `tick-mark` | 刻度线闪一下 | light |
| E27 | `label-kick` | 标签轻踢 | translate |
| E28 | `drop-shadow-pulse` | 阴影脉冲 | light |
| E29 | `color-throb` | 颜色脉动 | texture |
| E30 | `focus-zoom` | 局部放大聚焦 | scale |

**× 4 幅度**：`subtle`（0.5×，几乎察觉）/ `normal`（1×）/ `strong`（1.6×）/ `extreme`（2.4×，用于告警与错误）。共 30 × 4 = **120**。

#### F 相机（Camera，40 = 20 × 2 投影）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| F01 | `orbit` | 环绕 | morph |
| F02 | `rotate` | 自转 | morph |
| F03 | `zoom` | 推拉 | scale |
| F04 | `pan` | 平移视点 | translate |
| F05 | `dolly` | 前后移动 | scale |
| F06 | `turntable` | 转台 | morph |
| F07 | `fly-to` | 飞向目标 | translate + scale |
| F08 | `auto-rotate` | 持续自转（LoopClock） | morph |
| F09 | `tilt` | 俯仰 | morph |
| F10 | `roll` | 侧倾 | morph |
| F11 | `crane` | 升降（垂直移动） | translate |
| F12 | `truck` | 横向平移 | translate |
| F13 | `pedestal` | 垂直平移 | translate |
| F14 | `whip-pan` | 甩镜 | translate |
| F15 | `focus-pull` | 焦点转移（景深） | texture |
| F16 | `rack-focus` | 双向拉焦 | texture |
| F17 | `shake-cam` | 相机震动 | translate |
| F18 | `handheld` | 手持微晃（Loop） | translate |
| F19 | `dolly-zoom` | 推拉变焦（眩晕） | scale + morph |
| F20 | `reset-view` | 复位到默认视角 | morph + scale |

**× 2 投影**：`perspective`（透视）/ `orthographic`（正交）。正交下 `dolly` 退化为 `zoom`、`focus-pull` 关闭——这是降级语义，不是缺功能。共 20 × 2 = **40**。

#### G 氛围（Ambient，60 = 30 × 2 层）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| G01 | `scan-line` | 扫描线移动 | texture |
| G02 | `ripple` | 波纹扩散 | texture |
| G03 | `particle-drift` | 粒子漂移 | translate |
| G04 | `grid-pan` | 背景网格移动 | translate |
| G05 | `starfield` | 星点闪烁 | alpha |
| G06 | `noise-shift` | 噪点变化 | texture |
| G07 | `aurora-flow` | 极光流动 | texture |
| G08 | `cursor-blink` | 光标闪烁 | alpha |
| G09 | `loading-sweep` | 加载扫光 | clip |
| G10 | `skeleton-shimmer` | 骨架微光 | texture |
| G11 | `bokeh` | 散景光斑 | light |
| G12 | `fog-drift` | 雾层漂移 | alpha |
| G13 | `rain` | 雨线 | path |
| G14 | `snow` | 雪点 | path |
| G15 | `ember` | 火星上升 | path + light |
| G16 | `smoke` | 烟缕 | texture |
| G17 | `water-caustics` | 水光折射 | texture |
| G18 | `heat-haze` | 热浪扭曲 | texture |
| G19 | `dust-motes` | 浮尘 | path |
| G20 | `light-ray` | 光束扫过 | light |
| G21 | `vignette-breathe` | 暗角呼吸 | light |
| G22 | `paper-flicker` | 纸面微抖 | texture |
| G23 | `crt-flicker` | CRT 闪动 | light |
| G24 | `crt-roll` | CRT 滚动条 | translate |
| G25 | `signal-jitter` | 信号抖动 | translate |
| G26 | `wave-drift` | 波浪漂移 | morph |
| G27 | `cloud-drift` | 云层漂移 | translate |
| G28 | `fireflies` | 萤火随机亮灭 | alpha + light |
| G29 | `lava-lamp` | 熔岩灯形变 | morph |
| G30 | `plasma-flow` | 等离子流动 | texture |

**× 2 层**：`background`（画布底层，不参与交互命中）/ `foreground`（覆盖层，参与合成但不遮挡数据）。共 30 × 2 = **60**。

#### H 图表专项（Chart-specific，200 = 40 图种 × 5 出场）

每图种 5 种出场方式：`sequential`（逐个）/ `parallel`（同时）/ `by-series`（按系列）/ `by-axis`（按轴顺序）/ `by-rank`（按排名）。

| # | 图种 | 专属出场要点 |
|---|---|---|
| H01 | 柱状 | 从基线长、顶端不抖 |
| H02 | 分组柱 | 组内并发、组间错峰 |
| H03 | 堆叠柱 | 自下而上累加 |
| H04 | 100% 堆叠 | 归一化后再长（避免中途越界） |
| H05 | 条形（横） | 从左端长、标签随动 |
| H06 | 折线 | 描边 + 节点后到 |
| H07 | 多折线 | 按系列色序错峰 |
| H08 | 面积 | 下边界先铺、上边界后描 |
| H09 | 堆叠面积 | 层间依次抬高 |
| H10 | 流图 | 中线先定、两侧对称展开 |
| H11 | 散点 | 由内向外散开 |
| H12 | 气泡 | 半径从 0 涨、位置后定 |
| H13 | 饼图 | 扇形扫出 + 标签跟随 |
| H14 | 环图 | 内外环反向扫 |
| H15 | 玫瑰图 | 半径与角度双维展开 |
| H16 | 雷达 | 轴先立、面后填 |
| H17 | 极坐标柱 | 角度扫描 |
| H18 | 热力 | 逐格点亮（可加波形传播） |
| H19 | 日历热力 | 按周推进 |
| H20 | 树图 | 父块先出、子块填充 |
| H21 | 矩形树图 | 面积按比例涨 |
| H22 | 桑基 | 流带从源到汇流动 |
| H23 | 和弦 | 弦从两端拉出 |
| H24 | 网络 | 节点先落、边后连 |
| H25 | 力导向 | 节点从随机位收敛 |
| H26 | 甘特 | 条从左端长、里程碑后跳 |
| H27 | K 线 | 逐根出现（可加因果链） |
| H28 | 箱线 | 箱体张开、须后伸 |
| H29 | 小提琴 | 密度轮廓从轴向外长 |
| H30 | 山脊 | 每条曲线依次抬起 |
| H31 | 漏斗 | 逐层收窄 |
| H32 | 瀑布 | 累计柱依次抬升 |
| H33 | 子弹图 | 目标线先定、实值后长 |
| H34 | 仪表盘 | 指针从 0 摆到目标 |
| H35 | 地图（分区） | 区域逐个填充 |
| H36 | 地图（点） | 点从中心散开 |
| H37 | 3D 曲面 | 网格先立、面后铺 |
| H38 | 等高线 | 等值线从外向内收 |
| H39 | 平行坐标 | 轴先立、线后穿 |
| H40 | 文字云 | 词逐个落位 |

**合计 40 × 5 = 200。**

#### I 数据叙事（Narrative，80 = 20 × 4 节奏）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| I01 | `chapter` | 章节切换（整场换景） | clip + alpha |
| I02 | `scrolly-step` | 滚动到某步触发 | translate + alpha |
| I03 | `sticky-pin` | 图钉住、文字滚动 | translate |
| I04 | `highlight-step` | 逐步高亮数据子集 | alpha + light |
| I05 | `reveal-annot` | 注释按序浮现 | alpha |
| I06 | `callout-zoom` | 放大到某区域再回来 | scale + translate |
| I07 | `compare-split` | 左右分屏对比 | clip |
| I08 | `wipe-compare` | 拖动比较两期 | clip |
| I09 | `timeline-scrub` | 时间轴拖拽重放 | morph |
| I10 | `story-hold` | 停在某帧等待阅读 | （纯时钟） |
| I11 | `beat` | 节拍推进（等间隔） | alpha |
| I12 | `drill-down` | 下钻一层 | scale + translate |
| I13 | `drill-up` | 上卷一层 | scale + translate |
| I14 | `spotlight-series` | 只留一条系列 | alpha |
| I15 | `restore-all` | 恢复全部系列 | alpha |
| I16 | `question-mark` | 抛出问题后的停顿 | （纯时钟） |
| I17 | `answer-reveal` | 答案数据揭示 | clip |
| I18 | `counter-narrative` | 反例出现（对比色） | texture + alpha |
| I19 | `recap` | 结尾回顾（缩略回放） | scale |
| I20 | `outro` | 收尾落款 | alpha + translate |

**× 4 节奏**：`fast`（0.2s）/ `medium`（0.5s）/ `slow`（1.2s）/ `manual`（scrub，无自动推进）。共 20 × 4 = **80**。

#### J 交互反馈（Interaction，60 = 20 × 3 相位）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| J01 | `hover-lift` | 悬停上浮 | translate + light |
| J02 | `hover-glow` | 悬停发光 | light |
| J03 | `hover-outline` | 悬停描边 | clip |
| J04 | `press-sink` | 按下下沉 | translate |
| J05 | `press-scale` | 按下微缩 | scale |
| J06 | `release-spring` | 松手回弹 | scale |
| J07 | `click-ripple` | 点击波纹 | clip |
| J08 | `click-burst` | 点击爆点 | light |
| J09 | `drag-follow` | 拖拽跟手（带阻尼） | translate |
| J10 | `drag-snap` | 松手吸附 | translate |
| J11 | `wheel-scroll` | 滚轮惯性滚动 | translate |
| J12 | `pinch-zoom` | 双指缩放 | scale |
| J13 | `brush-select` | 刷选区域变形 | clip |
| J14 | `lasso-select` | 套索路径跟随 | path |
| J15 | `tooltip-appear` | 提示浮现 | alpha + translate |
| J16 | `tooltip-follow` | 提示跟随（低延迟） | translate |
| J17 | `cursor-trail` | 光标拖尾 | path |
| J18 | `focus-pulse` | 键盘焦点脉冲 | light |
| J19 | `disabled-dim` | 禁用态灰化 | alpha |
| J20 | `error-shake` | 输入错误抖动 | translate |

**× 3 相位**：`hover` / `press` / `release`。同一动词在三相位下参数不同（例如 `hover-lift` 在 press 相位是下沉而非上浮），共 20 × 3 = **60**。

#### K 加载 / 空态 / 错误（60 = 20 × 3 场景）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| K01 | `spinner` | 旋转指示 | morph |
| K02 | `dots` | 三点跳动 | translate |
| K03 | `bar-indeterminate` | 不确定进度条 | clip |
| K04 | `progress-fill` | 确定进度 | clip |
| K05 | `skeleton` | 骨架屏 | texture |
| K06 | `shimmer` | 骨架掠光 | texture |
| K07 | `placeholder-pulse` | 占位块呼吸 | alpha |
| K08 | `empty-illustration` | 空态插画入场 | scale + alpha |
| K09 | `empty-hint` | 空态提示文字浮现 | alpha |
| K10 | `retry-button` | 重试按钮脉冲 | scale |
| K11 | `error-shake` | 错误抖动 | translate |
| K12 | `error-fade-in` | 错误卡片淡入 | alpha |
| K13 | `error-icon-draw` | 错误图标描出 | path |
| K14 | `toast-in` | 提示浮入 | translate + alpha |
| K15 | `toast-out` | 提示浮出 | translate + alpha |
| K16 | `stale-badge` | 过期标记 | light |
| K17 | `reconnect-pulse` | 重连中脉冲 | light |
| K18 | `timeout-countdown` | 超时倒计时收缩 | clip |
| K19 | `degraded-banner` | 降级横幅滑入 | translate |
| K20 | `partial-warning` | 部分数据告警 | light + alpha |

**× 3 场景**：`loading` / `empty` / `error`。共 20 × 3 = **60**。

#### L 庆祝与成就（48 = 12 × 4 强度）

| # | 基础动词 | 说明 | 算子 |
|---|---|---|---|
| L01 | `confetti` | 彩纸雨 | path |
| L02 | `fireworks` | 烟花 | light + path |
| L03 | `sparkle` | 星光四溅 | light |
| L04 | `badge-unlock` | 徽章解锁翻转 | morph |
| L05 | `level-up` | 升级条充满并爆闪 | clip + light |
| L06 | `checkmark-draw` | 对勾描出 | path |
| L07 | `ribbon-spin` | 缎带旋转 | morph |
| L08 | `trophy-rise` | 奖杯升起 | translate |
| L09 | `streak-flame` | 连续达标火焰 | texture |
| L10 | `milestone-pulse` | 里程碑脉冲 | scale + light |
| L11 | `coin-pop` | 金币弹出 | translate + scale |
| L12 | `praise-text` | 赞誉文字弹入 | scale + alpha |

**× 4 强度**：`small`（单点）/ `medium`（局部）/ `large`（整屏）/ `grand`（整屏 + 时长加倍 + 音效挂钩）。共 12 × 4 = **48**。

**合计 160 + 80 + 60 + 60 + 120 + 40 + 60 + 200 + 80 + 60 + 60 + 48 = 1,028。**

### 7.2 统一入口（`AnimationSpec` 扩 `verb`）

```cpp
enum class Phase { Enter, Exit, Update, Transition, Emphasis, Camera, Ambient };

enum class Verb : std::uint8_t {
    GrowUp, GrowDown, GrowLeft, GrowRight, Draw, ClipX, ClipY, FadeIn, /* ... 1,028 个 */
};

enum class Anchor { Baseline, Center, TopLeft, BottomLeft, TopRight, BottomRight, Custom };

struct ElementSpec {
    Verb       verb      = Verb::GrowUp;
    Phase      phase     = Phase::Enter;
    double     delay     = 0.0;
    double     duration  = 0.6;
    EasingFn   easing    = math::Easing::EaseOutCubic;
    double     amplitude = 1.0;                 // 生长/强调幅度（越格手感靠这里）
    Anchor     anchor    = Anchor::Baseline;
    SceneAnimationOptions geom{};
};

struct AnimationSpec {
    std::vector<std::pair<std::string, ElementSpec>> per_group;
    ElementSpec fallback{};
    bool exact_if_done = true;
};

void apply_animation(scene::Scene& s, const AnimationSpec& spec,
                     std::span<const GroupProgress> progress);
```

不破坏现有两参重载；按组名（图例文本）而非指针；`exact_if_done` 把"结束 == 没有动画"写成可断言行为。

### 7.3 专属实现（12 个）

以下动词有独立状态机，不能只靠算子配方：

| 动词 | 为什么专属 | 状态 |
|---|---|---|
| `sweep` | 角度扫描需按扇形分段裁剪 | 累计角度 |
| `type` | 打字机需按字符推进 | 已出字符数 |
| `count-up` | 数字需按数值插值并格式保持 | 当前值 |
| `orbit` / `turntable` / `auto-rotate` | 相机矩阵持续累积 | 角度 |
| `fly-to` | 起终点 + 弧线路径 + 朝向 | 路径参数 |
| `reflow`（FLIP） | 需先测旧位置、再测新位置 | 首末快照 |
| `morph-chart` | 柱→折线需几何对应表 | 配对表 |
| `particle-drift` | 粒子池 | 每粒子状态 |
| `scan-line` / `ripple` | 相位循环 | 相位 |
| `trail` | 历史轨迹缓冲 | 环形缓冲 |
| `sort-shuffle` | 排序动画需中间排列序列 | 排列 |

每个 100–300 行，独立单测。

### 7.4 能力对照（animate.css / GSAP / ECharts）

| 能力 | animate.css | GSAP | ECharts | termchart |
|---|---|---|---|---|
| 入场动词 | 30+ CSS 类 | 任意补间 | 内置 3 类 | **160 个（A 组）** |
| 强调动词 | 20+ | 任意 | 无 | **120 个（E 组）** |
| 时间轴 | 无 | Timeline | 有限 | **Timeline DSL（§8）** |
| Stagger | 无 | `stagger` | `animationDelay` 回调 | **6 策略（§8.1）** |
| 物理动画 | 无 | `InertiaPlugin` | 无 | **Spring / 惯性 / SmoothDamp（§9.4）** |
| 共享元素 | 无 | `Flip` | 无 | **FLIP（§9.5）** |
| 进度擦洗 | 无 | `scrub` | 有 dataZoom | **`seek(t)` + ScaledClock（§9.6）** |
| 循环 | CSS infinite | `repeat` | 无 | **LoopClock（§6.1）** |
| 退场 / 更新 / 过渡 | 部分 | 任意 | 部分 | **80 / 60 / 60（B / C / D 组）** |
| 图表专项出场 | 无 | 手写 | 内置约 5 种 | **200（40 图种 × 5 出场，H 组）** |
| 叙事 / 交互 / 加载 / 庆祝 | 无 | 手写 | 无 | **80 / 60 / 60 / 48（I / J / K / L 组）** |
| 缓动条数 | 无（CSS 关键字） | 任意 | 5 条 | **63 条 + 8 类参数化（§6.2–6.3）** |

---

## 8. 编排层设计（L3）

### 8.1 Stagger（6 策略）

```cpp
enum class StaggerFrom { First, Last, Center, Random, Edges, FromPoint };
struct Stagger {
    double step = 0.03;              // 相邻元素延迟
    StaggerFrom from = StaggerFrom::First;
    std::uint64_t seed = 0;          // Random 用
    double origin_x = 0.5;           // FromPoint 用（归一化坐标）
    double origin_y = 0.5;
};
double stagger_delay(const Stagger& s, std::size_t i, std::size_t n) noexcept;
```

| 策略 | 延迟公式 | 效果 |
|---|---|---|
| `First` | `i × step` | 从左到右依次 |
| `Last` | `(n-1-i) × step` | 从右到左 |
| `Center` | `|i - (n-1)/2| × step` | 从中间向两端 |
| `Random` | `perm(i, seed) × step` | 随机顺序（固定 seed 可复现） |
| `Edges` | `min(i, n-1-i) × step` | 从两端向中间 |
| `FromPoint` | `dist(i, point) × step` | 从鼠标 / 焦点位置辐射（散点、地图） |

落点：`GroupProgress` → `ElementProgress`（组内每元素一个进度）。

### 8.2 组合算子（7 个）

```cpp
struct Sequence  { std::vector<AnimationSpec> steps; };          // 顺序
struct Parallel  { std::vector<AnimationSpec> steps; };          // 同时
struct Delay     { AnimationSpec inner; double by; };            // 延后
struct Repeat    { AnimationSpec inner; int times; };            // 重复 n 次
struct PingPong  { AnimationSpec inner; int cycles; };           // 来回
struct Reverse   { AnimationSpec inner; };                       // 反向
struct Speed     { AnimationSpec inner; double factor; };        // 变速
```

运行期统一展开成事件表（`start`/`end` 区间），交给 `Timeline` 求值。组合算子之间可任意嵌套。

### 8.3 Timeline DSL（全量）

```cpp
auto tl = animation::timeline()
    // 相对：接在末尾
    .add("line",  {.verb=Verb::Draw,   .duration=0.8, .geom={.clip_lines=true}})
    .then("bars", {.verb=Verb::GrowUp, .duration=0.6, .stagger={.step=0.03}})
    .parallel("legend", {.verb=Verb::FadeIn, .duration=0.2})
    // 绝对：指定时刻
    .at(0.4, "title", {.verb=Verb::Type, .duration=0.5})
    // 循环与变速
    .loop(3)            // 整条时间轴循环 3 次
    .speed(0.5);        // 半速播放
```

```cpp
struct TimelineEvent {
    std::string group;
    double start;      // 秒（绝对）
    double end;
    ElementSpec spec;
};

class Timeline {
public:
    Timeline& add(std::string group, ElementSpec spec);          // 末位接续
    Timeline& then(std::string group, ElementSpec spec);         // 同 add
    Timeline& parallel(std::string group, ElementSpec spec);     // 与上一条同起
    Timeline& at(double t, std::string group, ElementSpec spec); // 绝对时刻
    Timeline& loop(int times);
    Timeline& speed(double factor);

    double total() const noexcept;
    std::vector<GroupProgress> progress_at(double t) const;      // 纯函数
    double seek(double t) noexcept;                              // 单帧求值入口
};
```

`progress_at(t)` 是纯函数——golden 与帧率无关性的基础；`seek(t)` 供 scrub 使用。

### 8.4 状态机编排（交互态）

| 状态 | 进入动画 | 离开动画 |
|---|---|---|
| `hover` | `dim-others` 200ms | 还原 160ms |
| `select` | `underline-draw` + `pulse` | `fade-out` |
| `focus` | `spotlight` 240ms | 还原 |
| `disabled` | `fade-out` 到 40% | `fade-in` |
| `loading` | `loading-sweep` 循环 | `skeleton-shimmer` 停止 |
| `error` | `shake-x` 300ms | 还原 |

状态机与时间轴正交：时间轴管"数据怎么出场"，状态机管"交互怎么响应"。

### 8.5 能力对照（GSAP / Framer Motion / ECharts）

| 能力 | GSAP | Framer Motion | ECharts | termchart |
|---|---|---|---|---|
| 顺序 / 并行 | Timeline | `delay` | 隐式 | **Sequence / Parallel** |
| 绝对时刻 | `.add(..., t)` | 有限 | 有限 | **`.at(t, ...)`** |
| 循环 | `repeat` | `repeat` | 无 | **`loop(n)` / LoopClock** |
| 变速 / 倒放 | `timeScale` / `reverse` | 有限 | 无 | **`speed()` / `Reverse` / `ReversedClock`** |
| Stagger | `stagger` 配置 | `staggerChildren` | 回调 | **6 策略** |
| 进度擦洗 | `scrub` | `useScroll` | dataZoom | **`seek(t)` + `ScaledClock`** |
| 状态机 | 无 | `variants` | 无 | **§8.4 表** |

---

## 9. 联动、物理与调度（L4）

### 9.1 SharedClock

```cpp
class SharedClock {
public:
    void attach(AnimationState* s);
    void detach(AnimationState* s);
    void tick(double dt) noexcept;
    double now() const noexcept;
};
```

### 9.2 ChartSync（四类同步）

| 同步类型 | 语义 | 对应 ECharts |
|---|---|---|
| `axis` | 轴刻度 / 范围一致 | `connect` + `axisPointer.link` |
| `selection` | 刷选区间共享 | `brush` + `connect` |
| `highlight` | 悬停高亮同一数据点 | `highlight` + `connect` |
| `zoom` | 缩放窗口共享 | `dataZoom` + `connect` |

```cpp
struct SyncGroup {
    std::vector<Chart*> charts;
    std::string shared_axis;
    unsigned mask = SyncAxis | SyncSelection;   // 位掩码
};

void sync_from(SyncGroup& g, std::size_t source_index, SyncKind kind);
```

"折线走到第 7 个点，条形从第 7 个点开始长"——`SharedClock` 管进度，`ChartSync` 管轴与选区。

### 9.3 交互联动（终端约束版）

| 联动 | 现状 | 规划 |
|---|---|---|
| 悬停高亮单线 | 有基础（HitRegion + Highlight + HoverLayer） | Scene 重画把 payload 映射成"该线亮宽、其余灰窄"（50–100 行） |
| 十字线 | `interaction/crosshair.hpp` | 多图共享 |
| 刷选 | `interaction/brush.hpp` | 多图共享 |
| 图例开关 | `interaction/legend_toggle.hpp` | 多图共享 |
| 混合色 | braille 单格单色 | 前景/背景双色位区分 |

终端约束：鼠标是离散事件，联动以"键盘焦点 + 离散跳转"为主；无鼠标终端只做进度联动。

### 9.4 物理动画（3 类）

| 类型 | 语义 | 公式 | 确定性 |
|---|---|---|---|
| `Spring` | 弹簧到目标 | 三支解析解（欠/临界/过阻尼） | **解析解，逐位确定** |
| `Inertia` | 惯性滑动 | \(v_{t+1} = v_t \cdot d\)，\(d\) 为减速系数 | 固定步长 |
| `SmoothDamp` | 平滑跟随 | Game Programming Gems 经典式 | 固定步长 |

```cpp
struct SpringParams { double stiffness, damping, mass; };
double spring_at(const SpringParams& p, double t, double from, double to) noexcept;

struct InertiaParams { double velocity0; double deceleration; };
double inertia_at(const InertiaParams& p, double t) noexcept;

struct SmoothDampParams { double smooth_time, max_speed; };
double smooth_damp(...) noexcept;
```

**关键约束**：物理动画必须用**解析解或固定步长积分**，不能用可变 dt 积分——否则不同帧率下轨迹不同，直接违反 R7。Spring 用解析解天然满足；Inertia / SmoothDamp 内部固定 1/240 s 子步，渲染帧率只决定采样点。

### 9.5 共享元素过渡（FLIP）

```
First  → 记录元素旧位置（getBounds）
Last   → 布局完成后的新位置
Invert → 计算位移/缩放差，先反向变换回原位
Play   → 释放变换，播放到新位置
```

```cpp
struct FlipSnapshot { std::string key; Rect before, after; };
void flip_play(scene::Scene& s, std::span<const FlipSnapshot> snaps, double progress);
```

用于：图表类型切换（柱→折线）、布局重排、面板开合。**key 必须稳定**（用数据主键而非序号），否则跨帧会错配。

### 9.6 进度擦洗（scrub）

```cpp
chart.seek(t);        // 直接跳到时刻 t（ScaledClock speed=0）
chart.scrub(0.42);    // 等价：时间轴总时长 × 0.42
```

终端场景的三个用途：
1. **回放**：把一次数据更新录成时间轴，用户按键逐帧看。
2. **调试**：golden 按 t 采样，不依赖真实时间。
3. **演示**：幻灯片式按空格推进。

### 9.7 帧调度与预算

```cpp
struct FrameBudget {
    double target_ms = 16.0;     // ~60fps 上限，终端一般 30fps 足够
    double max_commands_full = 2e4;   // 超过则走脏区
};
```

| 机制 | 说明 |
|---|---|
| 脏区重绘 | 复用 `render/damage.hpp`，只重画变化的命令区间 |
| 时间预算 | 单帧超预算 → 自动降采样（跳过中间帧，按 elapsed 直接求值） |
| 批量提交 | 一次 tick 内多个图的重画合并成一次终端写入 |
| 自适应帧率 | 命令数大 → 降到 30fps；命令数小 → 提到 60fps |
| 非 TTY 短路 | 无 TTY / `TERM=dumb` → 直接求 t=1 的终态，不跑动画 |

### 9.8 联动与帧率

一次 tick，一次批量重画。`SharedClock::tick` 之后统一收集需要重画的图，合并成一次渲染。多图联动的误差要求：同一时刻 `progress` 差 ≤ 1e-12。

### 9.9 时序联动：ECharts 式"折线走到哪、柱子长到哪"

这是 v0.3 里最值钱的一处能力，也是最容易被写成"两个动画各自播"的地方。ECharts 的条形图能"自己长起来"、并且"折线走到某个位置后条形才开始一个个长"，靠的不是两段独立动画，而是**把折线的几何进度换算成时间，再去驱动柱子**。

#### 9.9.1 换算关系

折线 `draw` 的进度 \(p \in [0,1]\) 对应 X 轴上的位置：

\[
x(p) = x_0 + p \cdot (x_1 - x_0)
\]

反过来，想让柱子在折线经过 \(x_i\) 的**那一刻**开始长：

\[
t_i = \frac{x_i - x_0}{x_1 - x_0} \cdot D_{\text{line}}
\]

这个 \(t_i\) 就是柱子在时间轴上的 `at()` 时刻。它有两个性质：

- **数据驱动**：横轴改成时间轴、对数轴、类目轴，\(t_i\) 自动跟着变（因为用的是像素位置，不是索引）。
- **可 scrub**：`seek(t)` 时柱子进度由 \(t\) 直接求值，与连续播放逐位一致（R5 要求）。

#### 9.9.2 完整配方

```cpp
using namespace termchart;

// 1) 折线：先画完，作为"时间基准"
auto line = chart::series(xs, ys);
auto spec_line = chart::AnimationSpec{}
    .verb("draw")
    .direction(chart::Direction::Right)
    .duration(1.6)
    .easing(math::Easing::EaseInOutCubic);   // 注意：InOut 时 t_i 要反解

// 2) 柱子：每个柱子的开始时刻 = 折线走到该 x 的时刻
auto bars = chart::bar_series(xs, ys2);
Timeline tl;
tl.add("line", spec_line);
for (std::size_t i = 0; i < xs.size(); ++i) {
    const double ti = timeline::time_at_x(xs[i], /*x0=*/plot.left(), /*x1=*/plot.right(),
                                          /*dur=*/1.6, math::Easing::EaseInOutCubic);
    tl.at(ti, "bar" + std::to_string(i),
          chart::AnimationSpec{}
              .verb("grow").direction(chart::Direction::Up)
              .duration(0.35)
              .amplitude(chart::Amplitude::Normal));
}

// 3) 联动高亮：折线经过时那一列变亮（E 组 bar-highlight）
tl.on("line", 0.50, [&]{ chart.highlight("bar7"); });
```

**关键点**：

- `time_at_x` 必须走**逆缓动**。折线用 `EaseInOutCubic` 时，`x` 与 `t` 不是线性关系，直接用 \(p\) 当时间会"柱子等错地方"。实现上用 §6.2 的逆函数（31 条解析缓动都能解析求逆；参数化缓动走二分，3 次迭代足够）。
- 默认 `EaseInOutCubic` 会让中间快、两端慢——这正好是"折线先慢、中间冲、末尾收"的观感，柱子跟着这个节奏长，比统一 stagger 自然。
- 柱子 `duration` 要显著小于折线 `duration`，否则后几根柱子会在折线结束时还没长完，观感是"没对齐"。

#### 9.9.3 反向联动（柱子 → 折线）

```cpp
tl.on("bar7", 0.0, [&]{ chart.seek_to_x(xs[7]); });   // 点柱子，折线定位到该点并闪一下
```

终端里没有 hover，用两种替代：

| 终端输入 | 映射 |
|---|---|
| 方向键 ←/→ | 在相邻数据点间移动焦点（等价 hover 移动） |
| `Tab` | 在系列间切换焦点 |
| `Enter` | 触发点击（等价 click-burst + 定位） |
| 数字键 | 直跳第 n 个数据点 |

#### 9.9.4 三种时序模式

| 模式 | 时间关系 | 适用 |
|---|---|---|
| `follow`（跟随） | 柱子 `t_i` 由折线位置反解 | 主推：折线领跑、柱子跟随 |
| `chase`（追赶） | 柱子比折线延迟固定 \(\Delta t\)，不反解 | 折线非单调（多系列交叉）时更稳 |
| `broadcast`（广播） | 折线到终点后统一发出"开始"事件，柱子按 stagger 依次长 | 数据量大（>200 点）时避免抖动 |

模式选择写进 `AnimationSpec::linkage`，默认 `follow`；点数 > 200 自动降到 `broadcast` 并在文档里说明原因（不是悄悄变）。

#### 9.9.5 验收

| 项 | 判据 |
|---|---|
| 对齐 | 折线经过 \(x_i\) 的帧，第 \(i\) 根柱子进度必须 ∈ [0, 0.05] |
| scrub 一致 | `seek(k/60)` 与连续播放第 k 帧逐位相同 |
| 逆缓动精度 | `time_at_x(x(t)) == t`，误差 ≤ 1e-12（31 条解析缓动全覆盖） |
| 序列帧 golden | 8 帧序列：2 帧折线中段 + 4 帧柱子依次长 + 2 帧收尾 |
| 大数退让 | 240 点自动转 `broadcast`，且 stderr 有一次性提示 |

---

## 10. 与现有代码的接口点（落地清单）

| # | 文件 | 改动 | 兼容性 |
|---|---|---|---|
| 1 | `chart/scene_animation.hpp` | 加第三参重载 `apply_animation(scene, spec, progress)` | 纯增量 |
| 2 | `chart/animation.hpp` | `AnimationTrack.easing` → `EasingFn`（保留隐式构造） | 源码兼容 |
| 3 | `math/scalar/easing.hpp` | 扩为「10 基函数 + 方向变换」；新增 `math/scalar/bezier.hpp` | 纯增量 |
| 4 | `chart/scene_animation.hpp` | `GroupProgress` → 加 `ElementProgress` | 纯增量 |
| 5 | 新增 `animation/clock.hpp` | Manual / Shared / Paused | 新文件 |
| 6 | 新增 `animation/timeline.hpp` | DSL + 事件表 | 新文件 |
| 7 | 新增 `style/params.hpp` + `style/primitives.hpp` + `style/ornaments.hpp` | 参数模型 + 9 原语 + 120 装饰件 | 新文件 |
| 8 | 新增 `style/preset.hpp` + `style/theme.hpp` + `style/catalog.json` | 1,221 预设 + 6 主题 | 新文件 |
| 9 | `style/presets/*.hpp` | 由 `catalog.json` 生成 | 生成物 |
| 10 | `examples/CMakeLists.txt` | 每档加 demo 目标 | 纯增量 |
| 11 | `tools/gen_components.py` | **不动**（动画不进生成链） | — |
| 12 | 新增 `tools/gen_style_presets.py` | 从 catalog 生成预设头 | 新工具 |
| 13 | 新增 `chart/narration.hpp` | `NarrationStep` 表行 + `NarrationState`（`tick(dt)`/`tick_at(now)` 双口径 + 未 start 恒 1.0）+ `validate()` 返 `Result` | 新文件，与 `animation.hpp` 同构 |
| 14 | 新增 `api/narration.hpp` | `render_narration` / `print_narration` / `narration_to_svg` 三态入口 | 新文件，与 `api/chart.hpp` 同构 |

**明确不改的：** `scene/command.hpp`（动画不进 IR）、`widget/core/animation_driver.hpp`（生成文件）。

### 10.1 多后端适配：2 个采样器、1 份纹理、N 张能力表（v0.5b）

问题：1,221 条样式怎么对上多个后端？**答案是不是 1,221 × 7，而是 1,221 × 1 × 2 × N。**

```
catalog.json（1,221 条 = 纯参数 + 装饰算子组合，数据不是代码）
      ↓
Scene IR（后端无关）
      ↓
Sampler{ cell 域 | pixel 域 }          ← 现有字符光栅器只是 cell 采样器的一个实现
      ↓
Backend{ ansi / sixel / png / svg / web / tk / headless / host }
```

现成的后端面已经不小：236 个身份件里 backend/adapter 130 个（web 42+33、tk 38、ansi 21、png 17、headless 12、host 10）。按样式数去乘是 8,547 份实现，必然炸。

| # | 新增/改动 | 内容 | 兼容性 |
|---|---|---|---|
| 1 | 新增 `render/sampler.hpp` | `Sampler` 接口：`plot(Point, Density)`、`shade(Rect, float v, TexId)`、`capability()`；cell 与 pixel 两个实现 | 新文件；现有字符光栅器改为其 cell 实现，**不重写** |
| 2 | 新增 `render/capability.hpp` | `Capability{color_depth, alpha, subpixel, glyph_atlas, tex_bandwidth}`；每后端出一张 manifest | 新文件 |
| 3 | 新增 `style/tex.hpp` | `TexId` + `f(u,v) → density delta` 的**连续域**纹理函数表（~20 个）；cell 按格心求值、pixel 按像素中心求值，函数本体一份 | 新文件 |
| 4 | 改 `style/params.hpp` | 参数分三类：`geometry`（域无关）/ `density`（两域通用）/ `device`（仅 pixel 域，如 blur 半径）；`device` 类在 cell 域必须给降级值 | 纯增量 |
| 5 | 改 `tools/gen_style_presets.py` | 生成时同时输出 `required_caps` 与 `degrade_chain` | 生成物 |
| 6 | 改 §13 golden 矩阵 | "每样式 × 四档色深" → "**每族 1 代表 × 能力位矩阵**"，全量降到 8,547 → 约 140 张 + 每后端 1 张 sentinel | 测试口径 |

**三条不变量（1,221 条不被后端锁死的唯一办法）**

1. **样式不含绘制代码**：只准组合 9 原语 + 120 装饰件，装饰件必须声明 `composed_of`（D8）；样式条目里出现坐标/像素逻辑即 fail。
2. **纹理与抖动只在归一化连续域定义**：`tex=velvet` 是一个 `f(u,v)` 函数，采样率无关；cell 与 pixel 的差别只是采样点密度。样式里禁止自己做量化（量化只发生在"归一化 → 采样"之间）。
3. **降级靠能力位 + 一条固定链**：真彩 → 256 → 16 → 2 → 纯 ASCII 线型；后端缺能力就沿链降，不许写后端分支。

**成本**：纹理 2k + 采样器 1k–1.5k + 能力表 1.5k–2.5k ≈ **4.5k–6k 行**。

**参数口径修订（cell 域没有 alpha，只有密度）**：A07 `alpha=0.85` → `density_gain=0.85`；A08 `alpha=0.4` → `density_gain=0.4, overprint=true`；A14 `multiply=true` → `overprint=true`；I02 `alpha=0.3` → `density_gain=0.3`。`alpha=` 在 cell 域不成立，任何新样式出现该字段即按 §11 R29 fail。

---

## 11. 防雷点（Risk Register）

> 每条：现象 → 成因 → 对策 → 验收。

### R1 单帧重画成本随命令数线性增长
- **现象**：1e5 命令每帧全量重画卡顿。**成因**：`apply_animation` 全量遍历。**对策**：复用 `render/damage.hpp` 做命令级 diff（截断动画天然前缀变化）。**验收**：bench 1e4/1e5 单帧 ≤ 16ms。

### R2 字符格量化导致"跳格"
- **现象**：亚格插值一跳一跳。**成因**：最终落整格。**对策**：Scene 保留浮点，渲染期四舍五入。**验收**：10/30fps 逐帧轨迹一致。

### R3 非线性比例尺下截断与数据插值差异
- **现象**：对数轴视觉进度不同。**成因**：截断在屏幕空间。**对策**：`clip_mode = {ScreenX, ArcLength, DataSpace}`。**验收**：对数轴三档 golden。

### R4 overshoot 越格
- **现象**：Back/Elastic 越出目标格。**成因**：曲线越界。**对策**：`apply_easing` 输出钳位 + 几何组边界裁剪。**验收**：fuzz 断言输出 ∈ [0,1]。

### R5 确定性破坏 golden
- **现象**：跑两次不同。**成因**：wall clock / `rand()` / 无序遍历。**对策**：时钟注入、seed 驱动、不依赖 unordered 遍历序。**验收**：同 seed 两次 md5 一致。

### R6 动画进 IR 破坏黄金与序列化
- **对策**：写死——动画不进 IR。**验收**：`command.hpp` diff 为空（PR 检查）。

### R7 帧率无关性
- **对策**：progress 只依赖 elapsed。**验收**：1/10/30/60/120 fps 末态差 ≤ 1e-12。

### R8 无头环境无终端
- **对策**：`ManualClock` + 固定 Canvas + 帧序列比对。**验收**：无 TTY 下 ctest 全绿。

### R9 API 膨胀
- **对策**：单一入口 `apply_animation`；其余为 spec 字段。**验收**：公开动画函数 ≤ 5 个。

### R10 降级一致性
- **对策**：每档后端 golden 矩阵；颜色类动画在低色深降级为几何表达。**验收**：88 张基准图（20 族 × 4 档）。

### R11 主题切换在 CI/管道输出里刷乱码
- **对策**：非 TTY / `NO_COLOR` / `TERM=dumb` 自动禁用动画与颜色过渡。**验收**：`TERM=dumb` 输出与静态路径逐字节一致。

### R12 与 `widget/core/animation_driver.hpp` 混淆
- **对策**：文档写死（§3.6）；真正驱动落 `animation/`。**验收**：该文件 diff 为空。

### R13 样式参数爆炸（v0.2 新增）
- **现象**：1,221 组参数无序增长，没人维护得动。**成因**：参数表没有 schema。**对策**：`catalog.json` 有 JSON Schema，CI 校验每个条目；新样式必须过 schema。**验收**：`tools/check_style_catalog.py` 绿。

### R14 样式与动画互相干扰（v0.2 新增）
- **现象**：抖动改了组边界，动画截断错位。**成因**：装饰在动画之后执行。**对策**：**装饰必须在动画之前**（base → theme → preset → 动画后处理 → 渲染）。**验收**：sketch + grow_bars 的 golden 无错位。

### R15 物理动画破坏帧率无关（v0.2 新增）
- **现象**：不同帧率下 Spring / Inertia 轨迹不同。**成因**：用可变 dt 做数值积分。**对策**：Spring 走解析解；Inertia / SmoothDamp 内部固定 1/240 s 子步，渲染帧率只影响采样点。**验收**：1/10/30/120 fps 同一时刻位置差 ≤ 1e-12。

### R16 动词爆炸（v0.2 新增）
- **现象**：1,028 个动画各写一套，结束语义分裂成 1,028 种。**成因**：没做算子收敛。**对策**：8 个几何算子 + 1,028 组配方（数据）+ 60 个专属实现；结束判定只在算子层写 8 份。**验收**：`verb_registry.json` 过 schema；任意动画的 `verb == 终态` 与 8 算子之一对齐。

### R17 FLIP 与共享元素错配（v0.2 新增）
- **现象**：重排后元素飞错位置。**成因**：key 用序号，数据顺序一变就错。**对策**：key 必须来自数据主键；无主键时显式声明 `positional` 并接受错配。**验收**：排序变化 + 新增删除混合场景的 golden。

### R18 catalog 与代码双向漂移（v0.3 新增）
- **现象**：文档写 1,221 个样式、1,028 个动画，代码里只实现了一部分，且没人知道差哪些。**成因**：catalog 是手写 JSON，没有反向校验。**对策**：`check_style_catalog.py` / `check_verb_catalog.py` 双向比对——catalog 里每一条必须在 `preset.hpp` / `verbs.hpp` 里能解析到，反之亦然；未实现的条目必须显式标 `status: planned` 并有里程碑归属。**验收**：`check_all` 绿；随机抽 20 条做"名字→能出图"端到端验证。

### R19 专属装饰越权改几何（v0.3 新增）
- **现象**：某个样式的签名代码偷偷改了柱高或点位，导致同一份数据在不同样式下"长得不一样"，golden 无法跨样式比对。**成因**：装饰接口拿到了可写的几何数据。**对策**：`decorate()` 只接收只读几何 + 只写外观通道（填充、纹理、线型、描边、光效）；几何写入通道在样式层不开放。**验收**：同一份 `Series` 在 20 族各一个代表样式下，`bounds()` 与数据映射结果逐位相等。

### R20 主题矩阵把 CI 时长打爆（v0.3 新增）
- **现象**：1,221 × 6 槽 × 4 档 = 29,280 张 golden，一次全跑要几小时，CI 直接超时。**成因**：把"组合数"当成"必须全测的数量"。**对策**：分层抽样——全量只跑"每族 × 每槽 × 1 档（真彩）"共 108 张；P0/P1 的 200 个跑满 6 槽共 1,200 张；每样式 × 4 档只在样式自己变更时跑（增量触发）。**验收**：全量样式门禁 ≤ 10 分钟；单样式变更触发的 golden ≤ 4 张。

---

### R21 `NodeHandle::valid()` 不校验代际（v0.3 新增）
- **现象**：槽被回收复用后仍持旧句柄，`valid()` 返回 true，代码照常往下走。**成因**：`valid()` 只看 `index != 0`，`version` 不参与判断——注释里那句"索引 0 是空句柄"保证了空判唯一，但没保证"还是原来那个"。**对策**：叙事表里凡持 `ByWidget`，`resolve` 与每帧使用前都比对 **index + version 两项**；只比 `index` 等于没校验。**验收**：构造"槽复用后使用旧句柄"的单测，必须报 `InvalidArgument` 而不是静默命中新对象。

### R22 group 的名字两个都做，但不能靠纪律同步（v0.3 新增）
- **现象**：`ByGroupId{7}` 反查不出"7 号是谁"，日志只能打裸数字。
- **两条路都做**：`GroupOp` 加 `std::string_view name`（IR 内的表达）；`Chart::group_name(std::uint32_t) -> std::string_view`（侧表的表达）。一份数据，两处可读。
- **不漂移的唯一办法是让两边同源、且同步由机器做**：`catalog` 里声明 `groups: [{id: 7, name: "series:retail"}]` → 生成器吐两个东西：① `constexpr std::array<std::string_view, N> kGroupNames`（静态表，编译期定，寿命无限）；② `Chart::group_name()` 直接索引这张静态表。**人一次都不手写名字**，所以不存在两份手写字漂移的问题。
- **`operator==` 必须手写并排除 `name`**：`GroupOp` 现在是 `= default`，加了字段就参与比较，golden 全量跟着抖。手写成只比 `id` 与 `begin`，并在注释里写死理由——**名字是给人看的，不进逐字节比较**。
- **分工边界**：`GroupOp.name` 只承载**编译期已知**的组名（`string_view` 指向静态表，零分配）；运行时动态生成的名字（用户改 `Series.name`）不进 IR，只进 `Chart` 侧的 `std::string` 表。这条边界不是洁癖，是 `string_view` 挂不住动态存储（见 R25）。
- **校验**：`check_all` 加一条——遍历某图 `Scene` 里所有 `GroupOp.name`，与 `Chart::group_name(id)` 逐条相等；不相等即红。
- **验收**：任取一条 `ByGroupId` 表行，日志里出 `series:retail` 而不是 `7`；`GroupOp` 手写 `operator==` 里 `grep 'name'` 只出现在注释行。

### R23 `ByRef` 指向容器内元素（v0.3 新增）
- **现象**：表持 `std::vector<Series>` 里某个元素的引用，容器扩容重排或 `std::sort` 交换后，引用仍合法但指向已换对象。**成因**：左值校验只拦右值，拦不住"左值被搬走"。**对策**：表只许持**独立对象**（栈上或单独 new）的引用；`resolve` 时把 `ByRef` 的地址与该对象首次登记的地址比对一次，不一致即 `InvalidArgument`。**验收**：`push_back` 触发扩容后再 `resolve`，必须报错。

### R24 相对时间成环（v0.3 新增）
- **现象**：`AfterStep` / `SyncTo` 互相引用，时间永远算不出来。**成因**：相对时间基准构成有向图，书写时不设防。**对策**：`resolve` 阶段做拓扑排序，有环即 `InvalidArgument` 并打印环上的 `id` 链条；运行时只读已展开的绝对时间，零检查。**验收**：构造 `a→b→a` 的三行表，必须报错且错误信息含 `a`、`b`。

---

### R25 `GroupOp.name` 的 `string_view` 挂空（v0.3 新增）
- **现象**：`GroupOp` 里 `std::string_view name` 指向了某个短命 `std::string`，`Scene` 还在、名字已经是一片野内存。
- **成因**：`string_view` 不持所有权，谁都能塞进来一个指向局部的视图。
- **对策**：① 生成器只给**静态存储期**的字面量表（`constexpr std::array<std::string_view, N>`），编译期就定死；② 构造 `GroupOp` 的入口收窄到 `begin_group(id, name)` 一个函数，它只接受 `string_view`，并在调试构建里断言 `name.data()` 落在静态表区间内；③ 动态名字一律不进 IR（走 `Chart::group_name()`），从源头上不产生悬空视图。
- **验收**：ASan 下跑全部 golden，无 stack-use-after-scope；另加一条单测——把临时 `std::string` 拼出来的名字传进 `begin_group`，调试构建必须断言失败。

---

### R26 整族只有 L2 没有 L1（v0.3 新增）
- **现象**：某个样式家族列了 80 条，但没有一条能单独出图、单独 golden；对外宣称"我们有 80 个 X 风格"，实际一个都拿不出来。
- **成因**：数字按"参数展开"堆，没人负责"落成一个能看的图"。
- **对策**：每个族至少保 **1 个 L1 代表**（实现 + example + golden + catalog 四件齐），否则整族视为未交付；`check_all` 按族扫，缺代表即红。
- **验收**：20 个族 × 至少 1 个 L1 = 至少 20 张能给别人看的图；少一个族红一次。

---

### R27 combo 混进主数字（v0.3 新增）
- **现象**：对外说"320 个图种"，被追问时发现里面夹着 twin-axis、残差图、多图拼版这类"把两个拼起来"的东西；工作量、质量、门面三处同时失真。
- **成因**：只数"名字"，不数"内核"。
- **对策**：catalog 强制 `kernel` 字段，描述里不得出现别的图种名；`combo: true` 时 `kernel` 必须是 `null` 且必须带 `composed_of` + `layout`；`check_all` 只把原语型计入主数字，combo 单列一行报。
- **验收**：任一图种条目缺 `kernel` 即红；`combo:true` 却没 `composed_of` 即红；主数字与 combo 数字相加不等于宣称总数即红。

### R28 手抖漂移（v0.5a 新增）
- **现象**：手绘族样式在静态图里好看，一动起来整条线在"呼吸"；导出 GIF 逐帧 diff 全红，帧体积暴涨；同一张图两次渲染像素不一致，golden 永远红。
- **成因**：抖动取自遍历顺序或全局 `rand()`，与"这一条路径的这个弧长位置"无关；重绘次数、渲染分辨率、采样密度一变，抖动就变。
- **对策**：抖动只由 `(seed, path_id, quantize(arc_len))` 决定（§5.2 A 族族级规则），第 n 遍叠描用 `seed ^ k*n`；输出钳回 `[0,1]`。A 族以外若也要手抖，一律复用同一个 `jitter_path()`，禁止第二份实现。
- **验收**：① 同 seed 下第 1 帧与第 N 帧对同一 line 逐格 diff = 0；② 换 seed 后差异格数 ≥ 笔画格数的 8%；③ 同一路径在 80/160/320 列下抖动幅度 max 相差 ≤ 1 格；④ `grep -r "rand\|random_device" src/style/` 为空。

### R29 同一参数在 cell 域与 pixel 域语义不一致（v0.5b 新增）
- **现象**：样式在终端好看，导出 PNG 变了味；或同一个 `alpha` 在终端无效果、在 PNG 有效果，两域 golden 永远对不上。1,221 条样式里只要有一条写死绘制逻辑，就会长成第二套实现。
- **成因**：参数里混进了只在某一域成立的语义（`alpha`、`blur`、`multiply`），而字符格只有"密度"，没有透明度也没有卷积。
- **对策**：参数分 `geometry` / `density` / `device` 三类（§10.1）；`device` 类在 cell 域必须给降级值；纹理一律写成归一化连续域函数 `f(u,v)`；量化只发生在"归一化 → 采样"之间，样式内禁止量化；样式不含绘制代码（`composed_of` 必填）。
- **验收**：① `grep -r "alpha=" style/` 为空；② 同一 `TexId` 在 cell 与 pixel 两域的归一化输出相关性 ≥ 0.95；③ `capability` 缺项时能沿降级链走完整条（真彩→256→16→2）且无后端分支 `#if`；④ 全量样式条目 `grep -r "Point\|pixel\|Rect" style/catalog.json` 为空。

---

## 12. 里程碑（依赖有序）

工程纪律沿用现有做法：**每个里程碑先出 skeleton → 填实到语义层 → 接 golden → 过门禁 → 提交**，不允许"先堆壳后补语义"跨里程碑。

### M0 —— 缓动 63 条 + 交错 + 算子骨架（1–2 周）
**交付**：`math/scalar/bezier.hpp`（CubicBezier + Steps + Spring 三支解析解，依赖 §4.2 的 Math-1…Math-4）；`math/scalar/easing.hpp` 按「10 基函数 + 方向变换」扩到 **63 条**；`EasingFn` 的 **8 类参数化**；`ElementProgress`；`Stagger` **6 策略**；`apply_animation` 第三参骨架；**8 个几何算子**的接口占位（`clip / scale / translate / alpha / morph / texture / path / light`）。
**验收**：63 条缓动的单调/边界/钳位单测（Back/Elastic 输出必须 ≤1）；Spring 三支解析解比对；6 策略延迟序列；条形图 stagger golden；帧率无关（1/10/30/120 fps 末态差 ≤ 1e-12）。
**风险**：R4、R7。

### M1 —— A/B 组核心 + 物理（2–3 周）
**交付**：**A 组 40 个基础动词 × up 方向（40 个配方）**、**B 组 20 个基础动词 × up 方向（20 个配方）**；`ManualClock`；`Keyframe`；`Inertia` / `SmoothDamp`（固定子步）；Oklab 颜色插值；`Exit` / `Update` / `Transition` 三类 Scene 合法性保证。
**验收**：Exit 后 Scene 合法（组在、几何空）；Update 增删改三种 golden；60 个配方逐一有 golden；四方向展开后 240 个配方名可解析；物理动画帧率无关（R15）；CI 无 TTY 全绿。
**风险**：R1、R8、R15。

### M2 —— C 组 + 编排全量（2–3 周）
**交付**：**C 组 30 基础 × 2 驱动（60 个）**；`Timeline` DSL（add / then / parallel / **at** / **loop** / **speed**）；**7 个组合算子**（Sequence / Parallel / Delay / Repeat / PingPong / Reverse / Speed）；`progress_at(t)` 纯函数；`seek(t)` 擦洗；状态机编排（§8.4）；完整 demo（折线完 → 柱子 stagger）。
**验收**：纯函数逐位一致；复合时间轴 golden；loop×speed 组合 golden；seek 后继续播放与连续播放一致；demo 出图。
**风险**：R2、R10。

### M3 —— D/E/F/G 组 + 联动 / FLIP / 调度（3–4 周）
**交付**：**D 组 60（30 × 2 向）、E 组 120（30 × 4 幅度）、F 组 40（20 × 2 投影）、G 组 60（30 × 2 层）**；`SharedClock`；`ChartSync` 四类同步（axis / selection / highlight / zoom）；悬停高亮单线；brush / crosshair / legend 联动（离散事件版）；**FLIP 共享元素过渡**；**帧调度**（脏区、时间预算、自适应帧率、非 TTY 短路）。
**验收**：两图进度同步误差 ≤ 1e-12；命中→改写→重画端到端；FLIP 排序/增删混合 golden（R17）；1e4 命令单帧 ≤ 16ms；`TERM=dumb` 直接输出终态；280 个配方有 golden。
**风险**：R1、R9、R17。

### M4 —— 样式骨架 + P0 的 60 个（3–4 周）
**交付**：
1. `style/primitives.hpp`（**9 个闭合原语**）+ `style/ornaments.hpp`（**120 个装饰件**，声明 `composed_of`）
2. `style/preset.hpp` + `style/catalog.json`（JSON Schema 校验）
3. `style/theme.hpp`（**6 个主题槽位**：light / dark / high-contrast / sepia / muted / mono）
4. **P0 的 60 个样式**（跨 20 族，每族至少 3 个）
5. `tools/gen_style_presets.py`（1,221 组参数 → C++ 头）
**验收**：60 个样式 × 4 档降级 = 240 张 golden；60 个 example 各自能跑出图；60 个签名细节实现且可关闭；装饰幂等性单测；`TERM=dumb` 自动降级；R14（装饰先于动画）验证。
**风险**：R10、R11、R13、R14。

### M5 —— 样式 P1 的 160 个 + H 组图表专项（4 周）
**交付**：样式 P1 160 个（每族补第二、三代表）；**H 组 200 个图表专项动画**（40 图种 × 5 出场），与 40 个图种的绘制落地同步推进，每落一个图种就接上它的 5 个出场配方。
**验收**：160 × 4 = 640 张降级 golden；40 图种 × 5 出场各一张序列帧 golden（每序列 8 帧）；联动 demo（折线到点 → 条形逐个长）出图。

### M6 —— 样式 P2 的 520 个 + I/J/K 组（4–6 周）
**交付**：样式 P2 520 个（族内中长尾）；**I 组 80（叙事 20 × 4 节奏）、J 组 60（反馈 20 × 3 相位）、K 组 60（加载/空态/错误 20 × 3 场景）**。
**验收**：520 × 4 = 2,080 张降级 golden（分批入库，单批 ≤ 200 张以控 CI 时长）；I 组 4 节奏各一条完整故事线 demo；J 组三相位切换无跳变；K 组三场景可静态预览。

### M7 —— 样式 P3 的 480 个 + L 组 + 全量主题矩阵（4–6 周）
**交付**：样式 P3 480 个（复古 / 小众 / 垂直专业）；**L 组 48（庆祝 12 × 4 强度）**；**1,221 × 6 槽的主题矩阵**首批落地（先把 P0/P1 的 220 个 × 6 槽跑通）。
**验收**：1,320 张主题矩阵 golden；P0–P3 台账与 catalog 一致（无幽灵样式）；L 组 4 强度各一张。

### M8 —— 自动化闭环与性能回归（2–3 周）
**交付**：`catalog.json` → 头文件 → golden → 文档四者由脚本串联（一条 `make style-all`）；`tools/check_style_catalog.py`、`tools/check_verb_catalog.py` 进 `check_all`；**编译开销基线**（单头语法编译、全量重建）纳入 CI 趋势记录；§17 第二、三曲线按 §17.19 的阶段顺序立项，先落地叙事时间轴表（`NarrationStep` + `NarrationState`）+ 图种补到 220。
**验收**：`check_all` 退出码 0；catalog 与代码双向一致；编译开销相对本次基线（单头 14.91 s、全量 460.8 s）不劣化超过 10%；文档中的每个数字都能由脚本复算。

### 依赖图

```
M0 ──► M1 ──► M2 ──► M3
  └────► M4（只依赖 M0 的 easing 与 stagger，可与 M1–M3 并行）
           └──► M5 ──► M6 ──► M7 ──► M8
```

---

## 13. 测试与验收策略

| 类型 | 范围 | 工具 |
|---|---|---|
| 单测 | 63 条缓动（单调/边界/钳位）、Spring 三支解析解、stagger 6 策略、clock 帧率无关、timeline 纯函数、装饰与动词幂等 | `tools/tests/` |
| golden | 每动画 × 三档后端（1,028 组）；每样式 × 四档降级（1,221 组）；降级矩阵 20 族 × 4 档（88 张） | 现有 golden 机制 |
| fuzz | 随机 `AnimationSpec` / 随机 `Verb` 不崩、Scene 合法、输出 ∈ [0,1]；随机 `StyleParams` 不崩 | 现有 fuzz 设施 |
| 性能 | 1e4/1e5 命令单帧耗时 | `bench/` |
| catalog 一致性 | 1,221 条样式 + 1,028 条动画：名字唯一、家族归属存在、必需字段齐全、无幽灵条目（文档有代码无 / 代码有文档无） | `tools/check_style_catalog.py`、`tools/check_verb_catalog.py` |
| 主题矩阵 | 6 槽 × 20 族，每格至少 1 个代表样式；共 120 张抽样 golden；P0/P1 的 220 个样式跑满 6 槽 = 1,320 张 | golden 机制 + 分片 CI |
| 样式降级 | 每族 × 4 档必须出图且可读（ASCII 档不得出现乱码或越界） | golden + 人眼抽检 88 张 |
| 动画配方 | 1,028 条中每条至少 1 张序列帧（8 帧）golden；四方向/四幅度/三相位等展开维度各抽 1 例验证参数生效 | golden 序列 |
| 幂等 | `decorate(decorate(s)) == decorate(s)`；`apply_animation(progress=1)` 与原 Scene 逐位相等 | 单测 |
| 端到端 | example 跑通、出图、md5 稳定 | `examples/` |
| Schema | `catalog.json` 每条目过 JSON Schema | 新脚本 `check_style_catalog.py` |

**门禁接入：** `check_disciplines`（动画不进 IR、生成文件禁手改）、`check_layers`（L0–L4 依赖方向）、`check_acceptance`（里程碑逐条绑定）、`check_headers`（新头独立编译）、`check_style_catalog`（v0.2 新增）。

---

## 14. API 草案汇总

### 14.1 缓动统一入口

```cpp
// math/scalar/bezier.hpp —— 纯数学，不依赖 scene/animation
namespace termchart::math {
struct CubicBezier { double x1, y1, x2, y2; };
enum class StepJump { End, None, Both };
struct Steps  { int n = 4; StepJump jump = StepJump::End; };
struct Spring { double stiffness = 170.0, damping = 26.0, mass = 1.0; };
struct Keyframe { std::vector<std::pair<double, double>> points; };

double eval(math::Easing,  double t) noexcept;   // 63 条：10 基函数 + 方向变换
double eval(const CubicBezier&, double t) noexcept;
double eval(const Steps&,      double t) noexcept;
double eval(const Spring&,     double t) noexcept;
double eval(const Keyframe&,   double t) noexcept;
}

// animation/easing_dispatch.hpp —— 组合层
namespace termchart::animation {
using EasingFn = std::variant<math::Easing, math::CubicBezier,
                              math::Steps, math::Spring, math::Keyframe,
                              math::Power, math::Damped, math::Ramp,
                              math::TableEasing>;
double apply_easing(const EasingFn& fn, double t) noexcept;   // 恒 ∈ [0,1]
}
```

`math::Easing` 扩到 63 条：Sine / Quad / Cubic / Quart / Quint / Sextic / Septic / Octic / Nonic / Decic / Expo / Circ / Back / Elastic / Bounce / Power 各 In/Out/InOut，加 Linear 与 Smoothstep / Smootherstep / Parabolic / Logistic / Gaussian / Hermite / CatmullRom / Step / Impulse / DoubleBack / Anticipate / Overshoot / Spring。**实现是 10 个基函数 + 1 个方向变换 + 1 个钳位，展开口径是 29 家族（§4.2，错误清单 B1）。**

### 14.2 元素级进度

```cpp
// chart/scene_animation.hpp（扩展）
struct ElementProgress {
    double progress = 1.0;
    std::size_t index = 0;
    std::size_t count = 0;
};
```

### 14.3 Timeline

```cpp
// animation/timeline.hpp
namespace termchart::animation {
class Timeline {
public:
    Timeline& add(std::string group, chart::ElementSpec spec);
    Timeline& then(std::string group, chart::ElementSpec spec);
    Timeline& parallel(std::string group, chart::ElementSpec spec);
    Timeline& at(double t, std::string group, chart::ElementSpec spec);
    Timeline& loop(int times);
    Timeline& speed(double factor);

    double total() const noexcept;
    std::vector<chart::GroupProgress> progress_at(double t) const;   // 纯函数
    double seek(double t) noexcept;
};
}
```

### 14.3.1 动词与物理

```cpp
// animation/verbs.hpp —— 组合层
namespace termchart::animation {
enum class Verb : std::uint16_t { /* 1,028 个 */ };
enum class Anchor { Baseline, Center, TopLeft, BottomLeft, TopRight, BottomRight, Custom };

const VerbRecipe* verb_recipe(Verb v) noexcept;   // 从 verb_registry.json 生成
}

// math/physics/spring.hpp —— 纯数学（Elastic 与 SmoothDamp 共用）
namespace termchart::math {
struct SpringParams { double stiffness, damping, mass; };
double spring_at(const SpringParams&, double t, double from, double to) noexcept;
}

// math/physics/inertia.hpp —— 复用 math/scalar/exponential.hpp
namespace termchart::math {
struct InertiaParams { double velocity0, deceleration; };
double inertia_at(const InertiaParams&, double t) noexcept;
}

// math/physics/smooth_damp.hpp —— 复用 spring_at(critical)
namespace termchart::math {
double smooth_damp(double current, double target, double& velocity,
                   double smooth_time, double max_speed, double dt) noexcept;
}

// animation/flip.hpp —— 组合层
namespace termchart::animation {
struct FlipSnapshot { std::string key; Rect before, after; };
void flip_play(scene::Scene& s, std::span<const FlipSnapshot> snaps, double progress);
}
```

### 14.4 样式

```cpp
// style/preset.hpp
namespace termchart::style {
class Preset {
public:
    std::string_view name() const noexcept;
    void decorate(scene::Scene& s, const StyleContext& ctx) const;
    const StyleParams& params() const noexcept;
private:
    std::string_view name_;
    StyleParams params_;
    void (*extra_)(scene::Scene&, const StyleContext&) = nullptr;
};
const Preset* find_preset(std::string_view name) noexcept;   // 1,221 个按名查
std::span<const Preset* const> all_presets() noexcept;
}
```

### 14.5 主题

```cpp
// style/theme.hpp
namespace termchart::style {
struct Palette { Rgb fg, bg, accent, grid, axis, text; };
enum class BorderStyle { None, Light, Heavy, Double };
enum class MotionTone { Calm, Normal, Snappy };

struct Theme {
    Palette palette;
    double font_scale = 1.0;
    BorderStyle border = BorderStyle::Light;
    MotionTone motion = MotionTone::Normal;
};

Theme light(), dark(), high_contrast();
void theme_transition(scene::Scene& s, const Theme& from, const Theme& to, double p);
}
```

---

## 15. 门面叙事对齐

**一句话**：能把柱子在终端里长起来、跟着折线走进度、用 1,221 种皮里的任意一种画出来的 C++ 终端图表引擎。

**三个 10 秒判断点**

1. **动起来**：**1,028 个动画**（生长 / 描边 / 扫出 / 打字机 / 弹跳 / 聚光 / 相机 / 扫描线），**63 条内置缓动** + 8 类参数化（cubic-bezier / steps / spring / keyframe / power / damped / ramp / table），柱状图可交错生长，PingPong 循环，进度可暂停可倒放。
2. **连起来**：多图共享时钟，轴 / 选区 / 高亮 / 缩放四类同步，刷选、十字线、图例联动（终端离散事件版）。
3. **换个样**：1,221 种样式（20 家族：手绘 / 工程 / 印刷 / 数据工具 / 终端 / UI / 亚文化 / 东方 / 网页 / 介质 / 数据新闻 / 游戏 / 科学 / 金融 / 工业 / 音频 / 街头 / 建筑 / 二次元 / 天文），ASCII 到真彩四档自动降级。

**三个可验证承诺**

- 动画结束 == 没有动画（逐位一致，golden 可测）
- 时钟可注入，物理动画走解析解或固定子步，1 fps 与 120 fps 同一时刻位置差 ≤ 1e-12
- 1,221 个样式 = 9 原语 + 120 装饰件 + 参数表，1,028 个动画 = 8 算子 + 配方表

---

## 16. 开放问题

1. ~~Back/Elastic 要不要~~ —— **已定**：带上，曲线输出钳位 [0,1]，越格手感靠 `amplitude`（§6.2）。
2. 主题切换是否需要动画——CI 不需要，TTY 需要；半交互场景（`watch` 循环）策略待定。
3. 是否需要 GIF/APNG 导出——可复用 `ManualClock` 逐帧截图，放 M6 待定。
4. `widget/core/animation_driver.hpp` 是否改名——影响面小但要同步生成器。
5. Web 后端调度是否复用 `SharedClock`。
6. Update 动画的元素 key 用什么（序号/主键）——R17 已要求主键，无主键时的降级策略待定。
7. **1,221 个样式里，哪些是"参数可覆盖"、哪些必须"专属装饰"**——先做 P0 的 60 个，用实际代码反推。
8. **`catalog.json` 的字段设计**——是否直接把 `StyleParams` 的每个字段都暴露为可配置，还是只暴露常用字段 + `extra` 覆盖。
9. **1,028 个动画的第一批切分**——建议 M1 只做 A/B/C 三组的 normal 幅度子集（40 + 20 + 30 = 90 个），E 组强调留到 M3 后，F 组相机随 3D 图种推进，H 组图表专项跟 40 个图种落地同步推进。
10. **`verb_registry.json` 与样式 `catalog.json` 是否合并**——两者都是"配方数据"，合并可减少一套校验脚本，但耦合样式与动画版本，倾向分开。
11. **1,221 / 1,028 还要不要继续加**——两处都能再加（加家族、加维度），但边际收益会从"补缺口"变成"凑数量"。判据建议：每个新增项必须能说出"哪个现有功能因此从假变真"，说不出的不进 catalog。
12. **§17 第二曲线要不要插到样式长尾之前**——叙事时间轴表能让 I 组 80 个叙事动画立刻有语法可用，a11y 40 条与 i18n 96 条又完全正交于样式。是否把 M5–M7 的样式长尾与这三块并行推进，待定。
13. **`style/` 与 `graph/style/sketch.hpp` 的关系**——当前 `SketchPen` 在 `graph/style/` 下（工作树未提交），是否上移为 `style/` 的第一个正式样式，还是保留在 graph 层作为"图专用装饰"，待定。

---

## 17. 第二、三、四增长曲线（下一轮扩什么）

现在这部库有两个已经很硬的维度：**1,221 个样式**（外观）× **1,028 个动画**（时序）。这两个维度都做到了"名字真实、数量可数、每项都有 golden"，是真正撑得起规模的地方。

但两个维度只覆盖了"怎么画"和"怎么动"。真正的大规模还差三条线：**说得清**（表达力）、**谁都看得见**（可及性）、**带得走**（交付面）。这一节就是把这三条线按同样的规格铺开——每项都有名字、有数量、有判据。

### 17.1 第二曲线总账

| 线 | 维度 | 目标规模 | 与现有关系 |
|---|---|---|---|
| 表达力 | 图种 | 140+ → **320** | +180，按 9 类视觉语法展开 |
| 表达力 | 叙事 | **`NarrationStep` 表 + 8 个 verb 枚举 + 1 个状态机** | 与 `AnimationTrack`/`AnimationState` 同构，表是唯一载体 |
| 可及性 | a11y 规则 | **40** 条 | 全新，与样式正交 |
| 可及性 | 国际化 | **24 locale × 4 类格式 = 96** | 全新 |
| 交付面 | 导出格式 | **6 种 × 8 选项** | 矢量导出已有，动图/录像/幻灯片是新的 |
| 交付面 | 主题生成器 | **8 种算法 × 12 种来源** | 把 6 槽从手写变成可生成 |
| 交付面 | 插件接口 | **3 类** | 图种 / 后端 / 主题 |
| 性能 | LOD 分级 | **5 级** | 百万点渲染的前置 |
| 交互 | 手势语法 | **6 类 × 20 = 120** 条 | 终端里的"手势语言" |
| **合计** | | **约 740 个可数新增项**（叙事由 30 条自由指令收为 1 张表 + 8 个 verb 枚举，语义覆盖反而更宽） | 与 1,221 + 1,028 同规格 |

加上已有的 1,221 样式 + 1,028 动画 + 63 缓动 + **9 个原语**（闭合）+ **120 个装饰件**（由原语组合），整库可数项到 **约 3,100**。

---

### 17.2 表达力（一）：图种 140+ → 320（原语型优先，combo 单列）

**先修一个账**：这一节原来写"9 类，每类给到 20–40 个，净增 180"，但表里九个数加起来是 280——**加不上**。重算一遍，并同时引入下面这条主线纪律。

**主线纪律：图种分两类，数字分开报。**

- **原语型（Primitive）**：有**独立数学内核**，与任何已有图种不存在"拼起来就是它"的关系。判据是能写出一句"它的算法是什么"，且这句话里不出现另一个图种的名字。例如螺旋时间线：时间 → 周期角，数值 → 半径，这是一个独立的极坐标映射，不是"折线加个极轴"。
- **组合型（Combo）**：由 ≥2 个图种或视图拼装而成，自身没有新内核——堆叠/分组的正交组合、残差图（主图 + 残差条）、twin-axis、降维散点（散点 + 预计算降维）、small multiples 拼版、仪表盘。
- **规矩**：Combo 可以做，但**必须标 `combo: true` 并声明 `composed_of`**；不占"图种数"的主数字，不进 MVP-0，不进 R0/R1 门面门禁。**主数字只算原语型。**

| 类 | 净增 | 原语型 | combo | 原语型各自的内核 |
|---|---|---|---|---|
| 基础几何 | 26 | 16 | 10 | 弧/环/弦的独立参数化；堆叠分组正交组合归 combo |
| 统计变换 | 30 | 27 | 3 | 蜂群（力松弛）、山脊（KDE + 偏移）、2D 密度、六边分箱（六边哈希）、影响图（杠杆值） |
| 层级 | 18 | 18 | 0 | 冰柱、圆堆积、树环、缩进树、双树对比，各自独立布局算法 |
| 网络 | 22 | 22 | 0 | 蜂巢、邻接矩阵、边捆绑（层次 + 力导）、社区着色、时序网络 |
| 地理 | 22 | 20 | 2 | 流向（流量守恒）、cartogram（扩散/连续）、等时圈、蜂窝地图 |
| 时序 | 20 | 16 | 4 | 周期图（周期折叠）、螺旋（极坐标）、地平线（分段折叠+双色带）、事件带 |
| 多维 | 14 | 8 | 6 | 星图、SOM 网格、热力矩阵；降维散点归 combo（散点 + 预计算降维） |
| 文本 | 10 | 8 | 2 | 主题河流（流守恒）、共现网络、情感带 |
| 3D / 4D | 18 | 18 | 0 | 体渲染切片、等值面（marching cubes）、4D 投影、切片动画 |
| **合计** | **180** | **153** | **27** | 320 = 140 已有 + 180 净增 |

**判据（进 catalog 就校验）**：

1. `kernel` 字段必须非空，且**指向一个数学内核**（`math/` 下的某个模块，或图种自己的一段算法）；填"由 A 和 B 组合"的，一律判为 combo；
2. `kernel` 的描述里**不得出现另一个图种的名字**——出现了就说明它不是原语型；
3. `combo: true` 的条目必须同时有 `composed_of: [chart:a, chart:b]` 与 `layout: split|overlay|small_multiples|twin_axis`；
4. combo 条目**不计入** §18.1 的 L1 图种数，也不进 MVP-0。

**已有 140 个里混着多少 combo，需要一次核实**（比如 twin-axis、残差图、仪表盘拼版）；核完把数字改成"原语型 140 → 293 / combo 27 → N"，改完再对外报。这条写进 §18.1 的待办。

### 17.3 表达力（二）：叙事 = 一张时间轴表，不是一套脚本语言

**先认错。** 上一版把这层写成了 `chapter(...) / say(...) / reveal(...)` 一串自由函数调用，那是"又在他库外面长了一个库"：不可 `render_`、不可序列化、不可 undo、没状态、没安全阀。看 `chart/animation.hpp` 就知道这种写法在 termchart 里根本不成立——它把动画拆成 **`AnimationTrack`（配置）+ `AnimationState`（状态机）**，两个 `tick` 口径（`tick(now)` 绝对 / `tick(dt)` 增量）共用同一份实现算出逐位一致的进度，还立了条安全阀：**未 start 时 `progress()` 恒为 1.0**，免得静态渲染因为"登记过动画"变空白。

叙事必须长成同一个形状，否则它就不属于这个库。

#### 17.3.1 载体：表行，不是调用

```cpp
namespace termchart::chart {

// 时间基 —— 5 种，穷举完就停。与"原语 9 个闭合"同一条纪律：
// 一行能被放到时间轴的哪个位置，只有这 5 种放法，没有第 6 种。
struct Abs        { double t = 0.0; };                    // 绝对秒：表的主轴
struct ChapterRel { double after = 0.0; };                // 本章起点之后 N 秒
struct AfterStep  { std::string id; double gap = 0.0; };  // 某步结束之后（链式书写最常用）
struct ChapterEnd { double before = 0.0; };               // 本章结束之前（倒着排片尾）
struct SyncTo     { std::string id; };                    // 与某步同时开始（联动/对拍）

using NarrativeTime = std::variant<Abs, ChapterRel, AfterStep, ChapterEnd, SyncTo>;

// 寻址：三种全留。不是三选一 —— 各有各的场合，谁也不替谁。
struct ByName    { std::string qualified; };          // "series:retail" —— 人写、进 catalog、给 mermaid 翻译
struct ByGroupId { std::uint32_t id = 0; };           // to_scene / begin_group 的编号 —— 图种内部、生成器产出
struct ByRef {
    // 地址只做加速，不做身份 —— 所以必须同时给出语义名，少给一个都不构造。
    // 只收左值：右值编译不过（表是跨帧的，指向临时对象的引用必炸）。
    // 名字与地址指向不同对象，在 resolve 时报错，不静默采用任一方。
    ByRef(Series& s, std::string_view qualified) noexcept : series(&s), qualified(qualified) {}
    ByRef(Series&&, std::string_view) = delete;       // ByRef(Series{...}, "x") → 编译错误
    Series*          series    = nullptr;
    std::string_view qualified;                       // "series:retail" —— 语义跟着地址走
};

// 第四个入口：组件树上的节点。叙事不只需要指数据，还要能指 UI——
// `Focus` 一个图例、`Reveal` 一根坐标轴、`Exit` 前让整个 frame 淡出。
struct ByWidget {
    // NodeHandle 只按 index 判 valid()，**不校验 version**：槽被复用时旧句柄依然
    // valid()，指向的却已经是新对象。所以这里必须把 version 一起钉住，
    // resolve 时比对 "index + version" 两项，只比 index 等于没校验。
    NodeHandle handle;
    explicit ByWidget(NodeHandle h) noexcept : handle(h) {}
};

using NarrationTarget = std::variant<ByName, ByGroupId, ByRef, ByWidget>;

// 叙事的一步 —— 与 AnimationTrack 同构：只有"何时、多长、怎么缓、对谁、做什么"。
struct NarrationStep {
    std::string     id;                      // 可选；空则自动分配 "s<index>"，供 AfterStep/SyncTo 引用
    NarrativeTime   at = Abs{0.0};           // 何时
    double          dur = 0.5;               // 秒；<= 0 或非有限 → 瞬间到位
    Easing          ease = Easing::EaseOutCubic;
    NarrationTarget target;                  // 对谁（四种寻址）
    Narrate         verb = Narrate::Reveal;  // 8 个语义动词之一（枚举，闭合）
    NarrateArg      arg;                     // variant：筛选谓词 / 排序键 / 目标区间 / 文案…
};

// 三种输入归一化成同一个东西：Chart 扁平表的下标 + 它的语义名。
// 运行层只持下标（零字符串比较、零指针解引用、零哈希），
// 但语义名永远跟着走 —— 日志、报错、golden 文件名、SVG 的 a11y label，
// 一律打名字，绝不出现裸的 7 号。
struct ResolvedTarget {
    TargetKind       kind  = TargetKind::Series;  // Series / Layer / Group / Channel
    std::uint32_t    index = 0;                   // Chart 扁平表下标
    std::string_view qualified;                   // 永远非空，指向 Chart 内稳定存储
};

// 一张表就是一个故事。**没有第二种表达方式**：
// 脚本、mermaid sequence、录制回放、手写代码 —— 最终都只是往这张表里 push 行。
using NarrationTimeline = std::vector<NarrationStep>;

}  // namespace termchart::chart
```

**寻址四种都留，各自的位置（谁也替不了谁）：**

| 写法 | 谁在用 | 能存盘 | 查找 | 寿命要求 |
|---|---|---|---|---|
| `ByName{"series:retail"}` | 人写、`catalog.json`、mermaid 翻译 | 能 | `resolve` 时一次 O(n) | 无 |
| `ByGroupId{7}` | 图种内部、生成器产出、golden 用例 | 能（数字） | O(1) 直取 | 无 |
| `ByRef{series, "series:retail"}` | C++ 内嵌、性能路径、交互实时改 | **不能** | 零 | 被引对象必须活得比表长 |
| `ByWidget{handle}` | 指 UI：图例、坐标轴、整个 frame | **不能** | 比对 index + version | 须在组件树建好之后 |

**四套身份，边界得说清（这块比想象中乱，是库里现有的三套 + 叙事要的一套）：**

| 身份 | 是什么 | 寿命 | 有名字吗 | 谁在用 |
|---|---|---|---|---|
| `Series::name`（`std::string`） | 数据对象上的标签 | 随对象 | 名字本身就是它 | `add_animation`、图例 |
| `GroupOp::id`（`std::uint32_t`） | Scene IR 里的图元分组号 | 随 Scene | **没有，裸数字** | `animation_groups`、`begin_group` |
| `NodeHandle`（32 槽 + 32 代际） | 组件树节点身份 | 跨帧，同进程 | 没有 | widget / layout / 事件命中 |
| `ByRef`（`Series*`） | 数据对象的直接引用 | 随对象 | 要**额外写**才有 | C++ 内嵌路径 |

它们的重叠只在"都能定位一个东西"，**但指向的是不同层的对象**：`Series` 是数据，`GroupOp` 是 IR 图元，`NodeHandle` 是 UI 组件。所以**不建议合并成一个 `Ref64`**——合并的唯一收益是"序列化统一成 8 字节"，代价是把三种寿命语义（随对象 / 随 Scene / 跨帧但会 ABA）压成一个，类型系统再也分不出你拿的是哪一种。叙事表恰好是三者都要指的地方，压平了以后每次 `resolve` 都得先猜"这 64 位是哪种"，反而更容易错。

**`ByGroupId` 有一个现成的洞，是这次设计撞出来的**：`GroupOp` 只有 `id` 和 `begin`，**group 天生没有名字**，所以 `ByGroupId{7}` 在 `resolve` 时根本反查不出"7 号是谁"——"出口必是名字"这条铁律在 group 上落不了地。两条补法，二选一：给 `GroupOp` 加一个 `std::string_view name`（只给 a11y / 调试 / 日志用，不进渲染，但要注意它是 `default` 的 `operator==` 成员，得显式排除否则 golden 会跟着变）；或在 `Chart` 侧加虚函数 `group_name(std::uint32_t) -> std::string_view`，由每个图种自己登记。前者改 IR，后者改图种，但后者不动 golden。

**一条贯穿的铁律：不管从哪个门进来，出去一定是名字。**

- 从 `ByName` 进：名字就是语义，`resolve` 只加下标；
- 从 `ByGroupId` 进：**必须在 `resolve` 时反查回名字**，查不到就报 `InvalidArgument`——编号是入口，不许直接当身份用，因为读表的人没法从 `7` 看出这是谁。名字两处都可读：`GroupOp.name`（IR 内）+ `Chart::group_name(id)`（侧表），但都索引同一张由 catalog 生成的静态表，人一次都不手写名字，所以同源不漂移——**一份数据，两种表达**；
- 从 `ByRef` 进：**地址和名字必须同时给**，`resolve` 校验两者指向同一对象（地址查出来的下标 vs 名字查出来的下标，相等才过），不等就报错，不许“以地址为准”悄悄纠正。

有了这条，任何一行表在**任何时刻**都能回答“这是谁”：写的时候是名字，跑的时候 `ResolvedTarget.qualified` 还是那个名字，日志里打的是 `series:retail` 而不是 `7`，golden 文件名、SVG 的 a11y label、报错信息全部同源。语义一次都不丢。

`ByRef` 那条的代价写死在类型里：**右值编译不过**（`ByRef(Series&&) = delete`）。表是跨帧的，指向临时对象的引用必炸；如果等到运行期才发现，就是最难查的一类悬挂。这一条不进运行期检查，直接让编译器拦。

- `ByRef` 只收左值只解决了"右值"这一种死法，还有第二种：左值本身被搬走（`std::vector<Series>` 扩容重排、`std::sort` 交换、`std::move` 赋值）——引用还在，指向的东西已经换了。这一条编译器管不了，靠两条纪律兜：表不得持有"容器内元素"的引用，只许持有**独立对象**（栈上、或单独 new 出来的那个）的引用；`resolve` 时把 `ByRef` 的地址与该对象的首次登记地址比对一次，不一致就报 `InvalidArgument`（代价一次比较，只在加载时做）。

**归一化**：`Chart::resolve_target(NarrationTarget)` 把四种输入统统一成一个 `ResolvedTarget{kind, index, qualified}`——`Chart` 内部给所有可寻址对象编一张扁平表，建表时**发现两个不同对象撞同一个限定名就报 `InvalidArgument` 并指名道姓**；`ByName` 查不到、`ByGroupId` 越界、`ByRef` 为空指针、`ByWidget` 的 version 与当前槽不符（ABA），同样在这一步报。之后 `NarrationState` 只持 `ResolvedTarget`，**同一目标被多条表行反复提及是合法的**（`Reveal` → `Focus` → `Transform` 本就该写三行），只有"两个对象一个名字"才算错。

**相对与绝对两个都做，但不是两套并存——书写用相对，运行用绝对。**
`resolve(timeline)` 做一趟线性扫描，把每一行的 `NarrativeTime` 全展开成 `resolved_at` / `resolved_end` 两个绝对秒缓存，之后 `seek(t)` 只在绝对轴上二分，永不重算。这跟编译器把相对跳转解析成绝对地址是一回事：**相对是语法糖，绝对是运行时形态**。

一趟扫描能同时解决的（这也是"两个都做"换来的额外收益）：

- `Chapter` 行建 `chapter_start[]` 前缀索引 → 供 `ChapterRel` / `ChapterEnd` 用，**不再有"本章起点由谁定义"的循环**：章起点永远是 `Chapter` 行的绝对时刻；
- `AfterStep` / `SyncTo` 引用 `id`，彼此构成有向图，**拓扑排序一趟算完；有环直接 `ErrorCode::InvalidArgument`**，不在运行时死锁；
- 前置行还没算出来就先算它（拓扑序天然保证），所以表里的书写顺序可以跟时间顺序不一致 —— 允许把片尾那几行写在文件最前面。

#### 17.3.2 状态机：两个 tick，一条安全阀

```cpp
class NarrationState {
public:
    explicit NarrationState(const NarrationTimeline* tl = nullptr) noexcept;

    void tick(double dt) noexcept;                       // 增量步进（帧循环天然拿 dt）
    void tick_at(double now) noexcept;                   // 绝对时刻（暂停/续播/跳转友好）
    void seek(double t) noexcept;                        // 擦洗：只在 resolved_at 上二分，不重算相对时间
    void reset() noexcept;

    [[nodiscard]] double progress() const noexcept;      // 未 start 恒 1.0 —— 同 animation 的安全阀
    [[nodiscard]] bool   finished() const noexcept;
    [[nodiscard]] const NarrationTimeline& timeline() const noexcept;
};
```

**`resolve()` 是 `NarrationState` 的前置条件**，返回 `Result<std::vector<double>>`（每行的绝对起点/终点）：环、悬空 `id`、`dur` 非法、`Chapter` 缺失时的 `ChapterRel` —— 全部在这一步显式报错，运行时零检查、零分支。

三条硬约束，全是 `animation.hpp` 已经验证过的：

1. **双时钟共用一份实现**：`tick_at(now)` 内部把 `now` 差分成 `dt` 再喂 `tick(dt)`，两条路算出的每一帧逐位一致（同 animation 的做法，不另写一套）；
2. **未 start 时 `progress() == 1.0`**：headless 的 `render_*` 从不 tick，它必须直接拿到"讲完的样子"，而不是空帧；
3. **脏时钟不污染时间轴**：`dt <= 0` 或非有限一律忽略；表里 `at` 倒流的行在 `validate()` 阶段就报错，不在运行时漂。

#### 17.3.3 8 个 verb 是枚举列，不是 8 个函数

上一版把"筛到 8 个动词"这件事做对了，做错的是把它当函数。8 个动词的正当性没变——它们是**语义分类**，且闭合：

| `Narrate` | 语义 | `NarrateArg` 真正承载的东西 |
|---|---|---|
| `Chapter` | 本章起点、清场 | `role: open/body/recap/outro`、`title` |
| `Say` | 说一句 | `form: caption/annotation/arrow/callout/counter`、`text`、`hold` |
| `Focus` | 把注意力放哪 | `target`、`mode: spotlight/dim/isolate/point` |
| `Reveal` | 让什么出现/消失 | `target`、`mode: draw/sweep/type/fade/pop` |
| `Transform` | 改当前视图 | `op: filter/sort/zoom/drill/roll_up/morph`、`arg` |
| `Compare` | 并置两物 | `layout: side/overlay/small_multiples`、`against` |
| `Pace` | 控制呼吸 | `beats`、`mode: hold/sync/stagger` |
| `Exit` | 收尾落款 | `sign`、`mode: freeze/fade/loop` |

判据也不变，但改成"表能写出来"而不是"函数能调出来"——下面这段必须只用这张表表达 §9.9 的"折线领跑、柱子跟随"：

```cpp
chart::NarrationTimeline talk = {
  {.id="c0", .at=Abs{0.0},        .verb=Narrate::Chapter, .arg=ChapterArg{"body","三年增长"}},
  // 按名（能存盘、能提交）
  {.id="a",  .at=ChapterRel{0.0}, .dur=1.2, .target=ByName{"series:retail"},
                                  .verb=Narrate::Reveal, .arg=RevealArg{"draw"}},
  // 按组号（图种内部、生成器产出）
  {.id="b",  .at=AfterStep{"a"},  .dur=0.6, .target=ByGroupId{7},
                                  .verb=Narrate::Reveal, .arg=RevealArg{"pop","by_index"}},
  {.id="p",  .at=AfterStep{"b"},  .verb=Narrate::Pace,    .arg=PaceArg{2,"hold"}},
  {.id="t",  .at=SyncTo{"p"},     .verb=Narrate::Transform, .arg=TransformArg{"sort","by_value"}},
  // 按引用（C++ 内嵌、零查找；右值编译不过，表必须比它短命）
  {.id="s",  .at=AfterStep{"t"},  .target=ByRef{retail_series},
                                  .verb=Narrate::Say,     .arg=SayArg{"caption","三年复合增长 41%",1.0}},
  {.id="x",  .at=ChapterEnd{0.0}, .verb=Narrate::Exit,    .arg=ExitArg{"termchart","freeze"}},
};
auto plan = chart::resolve(talk, chart);  // Result<vector<double>>：悬空 id / 环 / 缺 Chapter / 撞名 / 越界 → 显式报错
```

表写不出来的话，说明动词不够；表写得别扭，说明 `NarrateArg` 缺字段——**补 variant，不补动词、不补函数**。

#### 17.3.4 三态消费者：一次写完，三处可用

表驱动最大的收益是它天然对齐你 Scene 那套"同一份 Scene 三种消费者"：

| 消费者 | 入口 | 说明 |
|---|---|---|
| 字符格渲染 | `render_narration(tl, t, opts)` → `Result<std::string>` | headless / golden / 单测 |
| stdout | `print_narration(tl, t, opts)` → `Status` | 与库内所有 `print_*` 成对 |
| 矢量导出 | `narration_to_svg(tl, t, ...)` | 复用 `chart_to_scene` 通路，把 `t` 时刻的表解成 Scene |
| 交互 | `NarrationState` + keymap | 每个 `Narrate` 一个 Action 绑定，←/→ 就是 `seek()`，Space 是 `tick` 开关；undo 栈、macro 录制、序列化全部白拿 |
| 外部语法 | `dsl/mermaid_sequence` → 表行 | 不发明语法，只做翻译 |

**契约与库内一致**：`render_*` 返回 `Result<std::string>`、`print_*` 返回 `Status`、非法表返回 `ErrorCode::InvalidArgument` 而不是静默降级；每个函数 `noexcept` + `[[nodiscard]]` + 逐参数 doxygen；`NarrationOpts{width=80, height=24, depth=TrueColor, t=0.0}` 带默认值，位置参数一个都不留。

### 17.4 可及性（一）：40 条 a11y 规则

这一块现在基本是空的，而它恰好是"终端图表"最容易被忽略、又最容易做出差异的地方。

**视觉（18 条）**

| # | 规则 |
|---|---|
| 1–8 | 8 种色觉类型模拟（protan/deutan/tritan × 强/弱，+ 全色盲、蓝黄色盲），每种给"是否仍可区分系列"的判定 |
| 9–12 | 对比度自动校验：正文 / 次要文字 / 网格线 / 数据色，各按 WCAG AA（4.5:1）与 AAA（7:1）双档 |
| 13 | 对比度不足时自动加深或加描边（不只报警，要给修正） |
| 14 | 强制纹理区分：色觉不可辨时，用线型/点形/填充图案替代颜色 |
| 15 | 动效减弱（`prefers-reduced-motion` 的终端等价：环境变量 + 设置项） |
| 16 | 闪烁频率上限（≤3 Hz，防光敏性癫痫） |
| 17 | 高对比模式（黑底纯白 + 粗线 + 无渐变） |
| 18 | 字号下限与可缩放（不假设 80×24） |

**结构（8 条）**

| # | 规则 |
|---|---|
| 19 | 每张图必须有可读标题（无标题时自动生成"X 对 Y，N 条记录"） |
| 20 | 层级语义：标题 > 副标题 > 轴标签 > 注释 > 数据标签 |
| 21 | 焦点顺序与视觉顺序一致（阅读顺序可预测） |
| 22 | 分组边界可辨（不靠颜色，靠框线或间距） |
| 23 | 表格化等价物（每张图都能导出"数据表视图"） |
| 24 | 空态与错误态有明确文本，不是空白 |
| 25 | 单位与量纲必须显式（不写裸数字） |
| 26 | 截断/降级必须提示（"已降为 16 色""已抽样 1/100"） |

**文本（6 条）**

| # | 规则 |
|---|---|
| 27 | 每图种一个自然语言摘要模板（"柱状图：7 个类目，最高 A=42，最低 D=8"） |
| 28 | 摘要必须给出极值与趋势，不只罗列 |
| 29 | 数字朗读友好（千分位、单位、正负号） |
| 30 | 缩写展开可配（"yoy" → "同比"） |
| 31 | 多语言摘要（与 §17.5 的 24 locale 联动） |
| 32 | 摘要可复制为纯文本（无 ANSI 转义） |

**输入（5 条）**

| # | 规则 |
|---|---|
| 33 | 全键盘可达（方向键 / Tab / Enter / Esc 覆盖全部交互） |
| 34 | 焦点可见（高对比焦点环） |
| 35 | 快捷键可查（`?` 弹出键位表） |
| 36 | 无鼠标可用（所有 brush/zoom 有键盘等价操作） |
| 37 | 粘贴/输入容错（非法输入不崩、给提示） |

**状态（3 条）**

| # | 规则 |
|---|---|
| 38 | 加载中可感知（不只转圈，要有文字） |
| 39 | 降级可感知（能力缺失时明说缺什么） |
| 40 | 错误可恢复（给下一步动作，不只报错） |

### 17.5 可及性（二）：24 locale × 4 类格式 = 96

四类格式：**数字 / 日期时间 / 货币单位 / 复数与列表**。

| 区域 | locale |
|---|---|
| 东亚 | zh-CN、zh-TW、zh-HK、ja-JP、ko-KR |
| 东南亚 | th-TH、vi-VN、id-ID、ms-MY、fil-PH |
| 南亚 | hi-IN、bn-IN、ta-IN、ur-PK（RTL） |
| 中东 | ar-SA（RTL）、he-IL（RTL）、fa-IR（RTL）、tr-TR |
| 欧洲 | de-DE、fr-FR、es-ES、ru-RU、it-IT |
| 美洲 | en-US、pt-BR |

**每 locale 必须覆盖的四个坑**：

1. **数字分组**：`1,234,567`（en）vs `12,34,567`（hi-IN 的 2,2,3）vs `1 234 567`（fr 用窄空格）vs `١٬٢٣٤٬٥٦٧`（ar 用阿拉伯数字）。
2. **小数点与负号**：`,` 作小数（de/fr/es）vs `.`；负号 `-` vs `−`（U+2212）vs 括号 `(123)`（会计）。
3. **日期**：`2026-12-20` / `20/12/2026` / `12/20/2026` / `2026年12月20日` / `٢٠٢٦/١٢/٢٠`。
4. **单位与复数**：`1 item` / `2 items`；`1 项` / `2 项`；俄语的 1/2–4/5+ 三套复数规则；阿拉伯语的零/一/二/少数/多数/全部六套。

**判据**：每个 locale 一组 golden（同一份数据 4 类格式的各 5 个边界值），共 24 × 4 × 5 = 480 条断言。

---

### 17.6 交付面（一）：6 种导出 × 8 种选项

矢量导出（SVG/PDF/EPS/LaTeX）已有，缺的是"动的东西怎么带走"：

| # | 格式 | 说明 | 关键点 |
|---|---|---|---|
| 1 | GIF | 逐帧 + 调色板优化 | 256 色量化 + 帧间差分 |
| 2 | APNG | 真彩 + alpha | 比 GIF 少一代损失 |
| 3 | WebM | VP9，体积小 | 需要编码器（可复用仓库里的 AV1/HEVC 基础设施思路） |
| 4 | MP4 | H.264 兜底兼容 | 同上 |
| 5 | ASCII 录像 | asciinema v2 格式（`.cast`） | 终端原生，带真实时序 |
| 6 | 幻灯片 | 每帧一页的演示稿 | 复用 `document/` 模型 |

**8 种选项**（每种格式都要支持）：帧率（10/15/24/30/60）、分辨率、循环次数、背景色、主题槽、DPI、是否带字幕（叙事文本）、是否带时间码。

### 17.7 交付面（二）：主题生成器 8 算法 × 12 来源

6 个主题槽现在是手写的。把它变成"从任何东西生成一套 6 槽"：

**8 种算法**

| # | 算法 | 输入 → 输出 |
|---|---|---|
| 1 | k-means（Oklab 空间） | 图片 → 主色 6 个 |
| 2 | 中位切分（median cut） | 图片 → 调色板 |
| 3 | 品牌色扩展 | 单个品牌色 → 6 槽全套（明度阶梯 + 对比度约束） |
| 4 | 对比度约束求解 | 任意色 → 满足 AA/AAA 的最近色 |
| 5 | 色相旋转 | 一个主题 → 同族变体（12 个色相） |
| 6 | 明度反转 | light ↔ dark 双向一致 |
| 7 | 饱和度衰减 | vivid → muted → mono 三档 |
| 8 | 历史配色映射 | 从已收录的 1,221 个样式反推主题 |

**12 种来源**：品牌 logo、屏幕截图、网页、照片、配色网站导出（ASE/GPL/JSON）、CSS 变量、Tailwind 配置、Figma token、终端配色（iTerm/Alacritty/Windows Terminal）、壁纸、渐变。

### 17.8 交付面（三）：3 类插件接口

| 类 | 接口 | 沙箱要求 |
|---|---|---|
| 图种插件 | 注册 `Chart` 子类 + 声明所需数据形状 | 不碰 `render/`，只产 `Command` |
| 后端插件 | 注册 `Backend` 子类 + 声明能力位 | 不碰 `chart/`，只消费 `Scene` |
| 主题插件 | 注册 6 槽 + 参数覆盖 | 不碰几何，只写外观通道（与 R19 同一条纪律） |

**判据**：三类插件都必须在"不重新编译主库"的前提下加载（动态库或脚本绑定），且违规越界时编译期或加载期就拒绝。

### 17.9 性能：LOD 5 级

百万点渲染不是"更快"，是"分级"：

| 级 | 点数 | 策略 |
|---|---|---|
| L0 | ≤ 2k | 全量绘制 |
| L1 | 2k–20k | 抽稀（等距）+ 全量保留极值 |
| L2 | 20k–200k | 分箱（binned）+ 中位数/极值带 |
| L3 | 200k–2M | LTTB / M4 降采样到 2k 点 |
| L4 | > 2M | 预聚合（hexbin/2D 直方）+ 按需下钻 |

**判据**：每级都要有"降级前后关键点不丢"的测试（极值、拐点、首尾）。

### 17.10 交互：手势语法 120 条

终端没有鼠标手势，但有键盘 + 鼠标 + 触控板三类输入。把它组织成 6 类 × 20 条：

| 类 | 例子 | 数量 |
|---|---|---|
| 导航 | 平移、跳首尾、翻页、按索引跳、按值跳 | 20 |
| 选择 | 单点、区间、套索、按条件、反选、累加选 | 20 |
| 缩放 | 框选放大、滚轮、双指、双击归位、轴向单独缩放 | 20 |
| 筛选 | 图例开关、阈值拖拽、时间窗、类别勾选 | 20 |
| 编辑 | 拖点改值、增删点、改标签、改颜色、撤销重做 | 20 |
| 视图 | 切图种、切主题、切密度、全屏、分屏、导出当前视图 | 20 |

**每条手势必须有**：主操作（鼠标/触控）+ 键盘等价（§17.4 第 33 条）+ 反馈动画（J 组）。

---

### 17.12 联动（二）：brushing & linking 六类

§9.9 只解决了"折线走到哪、柱子长到哪"这一种**时序**联动。真正让多视图变成一个整体的，是**选择**的联动——你在 A 图框选一段，B 图跟着只显示这段，C 图的高亮同步过去。这是数据可视化里最值钱的一层，也是终端里最容易做到"别人做不到"的一层（因为终端没有鼠标拖拽的惯性，反而必须把选择做成显式状态机）。

**六类联动，每类给 8–12 种，合计 60 条：**

| 类 | 数量 | 具体能力 |
|---|---|---|
| 选择传播 S | 12 | 框选 / 点选 / 区间选 / 反向选 / 增量加选 / 减选 / 全选 / 清空 / 按谓词选 / 按名选 / 按图例选 / 恢复上次选择 |
| 高亮投影 H | 10 | 同系列 / 同类别 / 同实体 / 同时间 / 同分组 / 同拓扑邻域 / 同簇 / 反向高亮（选中之外）/ 无命中降亮 / 高亮强度分级 |
| 过滤传播 F | 10 | 硬过滤（行消失）/ 软过滤（淡出但保留轴范围）/ 保持轴域过滤 / 重算轴域过滤 / 跨视图一致过滤 / 单向过滤 / 级联过滤 / 过滤冻结 / 过滤快照 / 过滤回滚 |
| 缩放对齐 Z | 10 | 共享 X / 共享 Y / 共享 XY / 单向驱动 / 双向锁定 / 缩放比例保持 / 缩放到选择 / 缩放回全景 / 多视图等比 / 缩放阻尼 |
| 轴域同步 A | 8 | 域对齐 / 域包含 / 域互斥 / 域并集 / 域交集 / 域归一 / 对数域对齐 / 离散域对齐 |
| 排序同步 O | 10 | 排序键传播 / 排序方向传播 / 排序稳定性保持 / 排序动画同步 / 反序 / 按当前选择排序 / 排序锁 / 局部排序 / 分组内排序 / 排序回滚 |

**核心机制**：一张 `LinkGroup` 表，每个视图注册进组，组里声明"哪些通道联动"。

```cpp
struct LinkChannel {                       // 6 位掩码，一位一类
    bool selection : 1, highlight : 1, filter : 1,
         zoom : 1, domain : 1, sort : 1;
};
struct LinkGroup {
    std::string name;                      // "sales-panel"
    std::vector<ViewHandle> views;         // 参与的视图
    LinkChannel channels{};                // 哪几类联动
    LinkMode    mode = LinkMode::Broadcast; // Broadcast / OneWay / Locked
};
```

**判据（必须全过）**：

1. **无环**：`LinkGroup` 之间可以嵌套（视图既属于 A 组又属于 B 组），但**传播必须有向无环**——`resolve` 阶段建图做拓扑排序，有环即 `InvalidArgument`（与 R24 同一条纪律，只是对象从时间换成视图）；
2. **幂等**：同一选择广播两次，第二次不产生任何新事件（否则动画会重放，看着像抽搐）；
3. **可重放**：选择状态是**可序列化**的（`{group, channel, payload}`），存进 `.cast` 能原样回放；
4. **不抢焦点**：联动广播不得改变键盘焦点，否则方向键会跳图。

**代价**：每类通道一次广播是 O(视图数 × 该通道的脏区)，与图种数无关；`LinkGroup` 表在 `resolve` 后编译成一串 `if (dirty & kSelection) {...}` 的扁平分派，运行期无虚调用、无字符串。

**落点**：`link/link_group.hpp`（表）+ `link/dispatch.hpp`（编译后的分派）+ `link/select.hpp`（选择状态机，可序列化）。

---

### 17.13 终端渲染精度阶梯：一个字符单元 8 档

同一个字符格能承载多少信息，取决你用哪个 Unicode 块。这是终端图表区别于 PNG 的核心约束，也是"同一份数据在不同终端看起来不一样"的根源。把它显式化成**8 档精度阶梯**，让库能在运行时按能力选档、并且**在同一张图里混档**（标题用 block、数据区用 braille）。

| 档 | 单元 | 子像素 | 每格点数 | 适合 |
|---|---|---|---|---|
| P0 | `█` 全块 | 1×1 | 1 | 极简、`TERM=dumb` |
| P1 | `▀▄` 半块 | 1×2 | 2 | 低色深、条形图 |
| P2 | `▖▗▘▙…` 四分之一块（16 种） | 2×2 | 4 | 统计色块、热力 |
| P3 | `⠁⠂⠄…` Braille | 2×4 | 8 | 折线、散点（默认档） |
| P4 | `🬀…` Sextant（Unicode 13） | 2×3 | 6 | 横向更密的折线 |
| P5 | 八分之一块（Unicode 13） | 2×4 | 8 | 与 P3 同密度但实心，适合面积 |
| P6 | 象限 + 前景/背景双色 | 2×2×2 色 | 4×2 色通道 | 双变量（高度+类别） |
| P7 | 真彩 + 亚字符定位（kitty/iTerm2 图像） | 任意 | 像素级 | 缩略图、热力全彩 |

**三条判据**：

1. **同密度不重复**：P3 与 P5 都是 2×4，但一个是点阵一个是实心——判据不是"点数"而是"覆盖面积 × 边沿锐度"，两者在这两项上必须可区分（否则合并成一档）；
2. **档间单调**：P(n) 的表达能力必须是 P(n−1) 的超集，任意图在 P(n) 能画出来的，在 P(n−1) 必须能退化出来（退化规则写进表，不靠各图种自己 if）；
3. **可混档**：同一 `Scene` 内不同 `GroupOp` 可以声明不同档，渲染器按组切换；切换点必须落在组边界上，不许一组内混档（否则 golden 无法对齐）。

**落点**：`render/precision.hpp`（8 档定义 + 退化规则表）+ `render/precision_select.hpp`（按 `capability_probe` 选档）；每档一张 golden 基准 + 每对相邻档一张"退化等价"golden。

---

### 17.14 自省：让库能回答"为什么画成这样"

这一层现在完全没有，但对"用户觉得图不对"这类问题，价值比任何新图种都高。目标是**任何一次渲染，都能被追问出完整因果链**。

**12 类可查询**（每类一个 `explain_*` 入口，全部返回 `Result<std::string>` 或结构化 `ExplainNode`）：

| # | 问题 | 回答内容 |
|---|---|---|
| 1 | 这个样式为什么是这个样式？ | 命中的 preset 名 → 哪条 fallback 规则生效 → 哪一档降级 |
| 2 | 这个颜色为什么是这个颜色？ | 主题槽 → 色深降级链（TrueColor→256→16→8→无）→ 最终码 |
| 3 | 这个图种为什么选它？ | 数据形状 → 规则命中 → 候选得分（若是 autoviz） |
| 4 | 为什么这里是空格？ | 该格被哪个 `GroupOp` 覆盖 → 是否被 `clip` 裁掉 → 是否亚像素内无点 |
| 5 | 为什么这行是折的？ | 画布宽度 vs 终端可视宽 → 折行点 → 建议宽度 |
| 6 | 为什么动画没动？ | 轨道未登记 / 未 tick / 已完成 / `prefers-reduced-motion` 强制关闭 |
| 7 | 为什么这步叙事没生效？ | `resolve` 的 target 解析结果 → verb 的 guard 是否拦住 |
| 8 | 为什么这个字符是 `⠿`？ | 该格 8 个子像素的点亮位图（逐位打印） |
| 9 | 为什么导出比屏幕宽？ | 矢量后端的字号/单位换算链 |
| 10 | 为什么慢？ | 本帧命令数 / 脏区数 / 各阶段耗时（见 17.15） |
| 11 | 为什么降级了？ | `capability_probe` 的探测结果 → 降级决策表命中的那一行 |
| 12 | 这份表里谁没被用到？ | 叙事表 / 样式表里未被任何行引用的条目清单 |

**机制**：所有决策点（样式命中、颜色降级、精度选档、目标解析、guard 判定）在**编译期**通过一个 `WhyLog` 开关登记；关闭时是 `if constexpr (kExplain)` 完全消失（零开销）；开启时每条决策 push 一个 `{kind, input, chosen, rejected[], reason}` 记录。`explain_*` 只是对这份记录做查询。

**判据**：

1. **关闭时零成本**：`kExplain=false` 的构建，二进制大小与不开启逐字节相同（CI 直接比 `size`）；
2. **每条决策都有 reason**：`reason` 不许为空字符串，空即视为未实现（`check_all` 扫）；
3. **可重放**：`WhyLog` 可导出 JSON，同一输入两次导出的 JSON 必须逐字节相等（不许带时间戳、地址、迭代序）。

**落点**：`diag/why.hpp`（记录 + `kExplain` 开关）+ `diag/explain.hpp`（12 个查询）+ `diag/dump_json.hpp`。

---

### 17.15 可测量性：库自己的性能计数器

**16 个指标 × 3 个粒度**（帧 / 阶段 / 单次调用），全部用 `std::atomic<uint64_t>` 累加，零锁：

| 指标 | 说明 |
|---|---|
| `frames` / `commands` / `dirty_cmds` | 帧数、命令总数、脏区命令数（算增量重绘收益） |
| `cells_painted` / `cells_skipped` | 实际写格数 vs 跳过格数 |
| `bytes_written` | 输出字节（含 ANSI 转义） |
| `t_scene` / `t_layout` / `t_paint` / `t_encode` / `t_write` | 五阶段耗时（纳秒） |
| `anims_active` / `tracks_ticked` | 活跃动画数、本帧 tick 的轨道数 |
| `degrade_hits` | 降级命中次数（按档细分） |
| `precision_switches` | 精度档切换次数（切换太频繁说明选档策略抖） |
| `allocs` / `peak_bytes` | 分配次数与峰值（可选，`kProfile` 开关） |

**判据**：

1. **零开销**：全部是累加，不做除法、不算百分比（百分比由调用方自己算）；关闭时编译为空；
2. **可重置、可快照**：`reset()` / `snapshot()` 成一个 POD，可直接 memcpy 进共享内存给外部监控；
3. **不撒谎**：五项阶段耗时之和必须在 `t_frame` 的 ±2% 内（CI 断言），否则说明有段没记账。

**用途**：`termchart --explain=perf` 一行输出；bench 套件直接读它做回归；用户报"卡"时能立刻定位到是 scene 慢还是写 stdout 慢（这两个的治法完全相反）。

**落点**：`diag/perf.hpp`。

---

### 17.16 叙事模板库：12 种故事结构

8 个 verb 是语法，但没人愿意从零写一张表。给 12 个**结构模板**，每个是一段预置 `NarrationTimeline`（平均 6 步），用户填数据就能讲：

| # | 模板 | 结构 |
|---|---|---|
| 1 | 趋势 | 全景 → 折线描出 → 标拐点 → 说增速 → 收尾 |
| 2 | 对比 | 分屏 → 两侧同时揭示 → 差值与倍数 → 结论 |
| 3 | 异常 | 全景 → 正常区弱化 → 异常点聚光 → 放大 → 归因 |
| 4 | 分布 | 直方 → 中位线 → 尾部高亮 → 分位读数 |
| 5 | 占比 | 整体 → 逐块长出 → 累计到 80% 处标记 → 长尾折叠 |
| 6 | 排名竞速 | 初榜 → 时间推进 → 交叉换位 → 终榜定格 |
| 7 | 生命周期 | 引入 → 成长 → 峰值 → 衰退 → 退出 |
| 8 | 地理流动 | 全国 → 收拢到区域 → 流线展开 → 净流入/出 |
| 9 | 因果 | 前置指标 → 滞后指标 → 两条叠放 → 时滞标注 |
| 10 | 聚类 | 散点全景 → 按簇着色 → 逐簇展开 → 离群标注 |
| 11 | 极值 | 全量 → 最大 N 逐名展开 → 最小值反转 → 区间读数 |
| 12 | 时间线事件 | 轴上打点 → 逐事件旁白 → 区间带 → 收束到当下 |

**每步必须自带 alt-text**：`NarrationStep` 多一个 `alt` 字段（可选，空则用模板的默认句）。屏幕阅读器在每一步播报 `alt`，所以**模板的价值一半在句子本身**——12 个模板 × 6 步 = 72 句可直接用的中文/英文旁白，且这 72 句要能过 i18n 的 24 locale（见 §17.5），也就是 **72 × 24 = 1,728 条译文**，全部进 catalog。

**判据**：模板必须只由 8 个 verb 组成（不许偷偷加动词）；任一模板换掉数据后不改一行代码就能跑；每步 `alt` 非空。

**落点**：`chart/story_templates.hpp`（12 个模板函数）+ `chart/story_text.hpp`（72 句 × 24 locale 的句子表，由 catalog 生成）。

---

### 17.17 样式插值：两个 preset 之间连续过渡

1,221 个 preset 是**离散点**。但"从 sketch 渐变到 blueprint"这种需求真实存在（切主题、切风格、做对比演示）。参数空间插值是天然的解答，且完全可数：

**8 个参数类 × 4 种插值空间 = 32 条规则**，每条给"能不能插、怎么插、插不了的怎么办"：

| 参数类 | 可插值？ | 插值空间 | 不可插时 |
|---|---|---|---|
| 连续标量（jitter、width、alpha、overshoot） | 是 | 线性 | — |
| 颜色 | 是 | **Oklab**（不是 sRGB，否则中途发灰） | — |
| 角度/色相 | 是 | 最短弧 | — |
| 时长/延迟 | 是 | 线性 | — |
| 缓动曲线 | 是 | 曲线间按控制点插值，或按采样表 cross-fade | 退化为 `Easing::Linear` |
| 枚举（cap/join/mode） | 否 | 离散：按 `t` 阈值切换（默认 0.5） | 阈值切换 |
| 字体特性（FontFeat 位集） | 否 | 离散：按权重最高的那项 | 取权重高者 |
| 装饰件集合 | 否 | **交集渐入 + 差集渐出**（同时渲染两套，按 `t` 调 alpha） | 只保留共有项 |

**机制**：`blend(a, b, t) -> Preset`，纯函数，`t ∈ [0,1]`，`t=0` / `t=1` 必须**逐位等于** `a` / `b`（不是"近似"，是逐位，否则切主题会有一帧抖动）。

**判据**：

1. **端点严格**：`blend(a,b,0) == a` 且 `blend(a,b,1) == b`，逐字段相等（`operator==` 手写，排除浮点噪声用 `bit_cast` 比较）；
2. **对称**：`blend(a,b,t) == blend(b,a,1-t)`（颜色与标量必须满足；装饰件集合不要求，因为渐入渐出不对称）；
3. **单调无回摆**：`t` 从 0 到 1 单调推进时，任一标量参数不得出现方向反转（Oklab 的色相弧要走最短，否则中途会绕一圈）；
4. **不产生非法中间态**：任何 `t` 组合出来的 `Preset` 都必须能通过 §5.22 的参数校验（比如 `jitter` 不能变成负数）。

**落点**：`style/blend.hpp`；代价是每新增一个参数类就要补一行插值规则（catalog 里声明 `interpolable`），**不加规则的新参数默认不可插值**（fail-closed，而不是默默线性）。

---

### 17.18 第三曲线总账

| 线 | 维度 | 目标规模 |
|---|---|---|
| 联动 | brushing & linking | **6 类 / 60 条** |
| 渲染 | 精度阶梯 | **8 档 + 退化规则表** |
| 自省 | 因果查询 | **12 类** |
| 测量 | 性能计数器 | **16 指标 × 3 粒度** |
| 叙事 | 故事模板 | **12 模板 × 6 步 = 72 句 × 24 locale** |
| 样式 | 插值规则 | **8 参数类 × 4 空间 = 32 条** |
| **合计** | | **约 300 个可数新增项**（1,728 条译文单列，不算进项） |

加上 §17 的 740 与原有 2,311（1,221 + 1,028 + 63），整库可数项到 **约 3,400**。

**为什么这六块排在第二曲线之后**：§17 的 740 解决"能不能讲、够不够全"；这六块解决"是不是一个整体、错的时候查不查得出来"。前者是**广度**，后者是**深度与可信度**——广度可以靠堆，深度只能靠设计，而且一旦样式与叙事定稿，这六块才有稳定的对象可挂。

---

### 17.19 落地顺序建议（三条曲线合并排序）

| 阶段 | 内容 | 理由 |
|---|---|---|
| ① 先做 | 叙事时间轴表 + 图种补到 220 | 让 I 组 80 个叙事动画立刻有语法，也让"讲一个故事"跑得起来 |
| ② 接着 | 精度阶梯 8 档 + 性能计数器 16 指标 | 越早有越好：后面每一块的收益都要靠它们才量得出来 |
| ③ 然后 | a11y 40 条 + i18n 24 locale | "专业度"门槛，且与样式正交，不冲突 |
| ④ 再后 | 导出 6 格式 + 主题生成器 + 样式插值 32 条 | 让成果带得走；插值要等参数表定稿 |
| ⑤ 接着 | LOD 5 级 + 手势 120 条 + 插件 3 类 | 依赖 ①② 稳定 |
| ⑥ 然后 | brushing & linking 60 条 + 自省 12 类 | 依赖多视图与解析层都已稳定 |
| ⑦ 收尾 | 故事模板 12 × 6 句 | 吃现成的：verb、alt、locale、精度全部齐了才写模板，否则要返工三遍 |

**排序原则**：任何一块，若它能把后续工作的收益"量出来"或"看出来"，就往前排（所以精度阶梯和计数器排②）；若它依赖别的块定稿，就往后排（所以故事模板收尾）。

**v0.5 追加两批（详见 §17.23）**：

| 阶段 | 内容 | 理由 |
|---|---|---|
| ⑧ 接着 | 图像后处理 P 批 209 + 数学符号与命令表 1,800 | 同时改善"出图质量"与"公式表达"，且都不依赖别的块 |
| ⑨ 然后 | 操作面板 900 | 让库有"可发现性"，`--help` 自描述 |
| ⑩ 收尾 | 百级可用性轴（导出预设 / 主题互导 / 终端矩阵 / 数据 op 缺口） | 门面与交付面，最后做 |

---

### 17.20 第四曲线（一）：图像后处理目录 209 → 443

#### 17.20.1 为什么补这一条

【现状】输出链末端是 `Scene IR → 栅格 / 字符格 → 编码器`。这条链上的"画质后处理"是空的：格子生出来就直接编码，除了 `color/quantize.hpp` 的量化与几档盲文/半块降级，没有任何可调的成像手段。

对标 Image Toolbox 得到的教训不是"功能要多"，而是：**它的规模感来自一个"后处理目录"，而你的这一层恰好是 0**。它 500+ 滤镜里，抖动、量化、色调映射、色彩空间、重采样这几族占了大头——而这些恰好**全能落在字符格上，也全能零依赖自己写**。

#### 17.20.2 关于 G'MIC：只用它的清单，不用它的代码（决策 D20）

| 用法 | 结论 | 理由 |
|---|---|---|
| 链接 `libgmic` | **不做** | 违反零依赖；CImg + libgmic 会把数万行 C++ 拉进单头，`single_include` 从 7.5 万行直接翻倍 |
| 运行时调 `gmic` 二进制 | **不做** | 外部进程；Windows / Android / 比赛机都要额外带二进制，`check_header_only` 与"零运行时依赖"当场破 |
| 把它的 `.gmic` 命令实现翻译成 C++ | **不做** | CeCILL 是 copyleft 家族，抄实现要连带许可义务，与 MIT 单头冲突 |
| **只把它的命令目录当需求枚举** | **做** | 算法名与数学公式不受版权保护；kernel 自己写、API 自己命名 |

落地约束：`CapDesc.origin = "inspiration:gmic/<command>"` 只作内部溯源，公开头文件与 `api.md` 里禁止出现它（`check_capdesc.py` 机检）；对外一律用本库自己的名字（例：`dither::atkinson`，不叫 `gmic_atkinson`）。

- **拿到什么**：G'MIC reference 是一份 1,000+ 命令、按 Artistic / Colors / Contours / Deformations / Degradations / Details / Frames / Patterns / Repair 分类的算法总目录，正好当"世界上到底有多少种抖动 / 色调映射 / 量化"的清单来源，省掉自己猜漏。
- **拿不到什么**：它 4,000+ 函数里绝大多数依赖 float 多光谱、3D 体积、辅助图参与运算，在字符格上没有意义，**一条都不搬**（这也是 §17.20.4 上限只到 443 的原因）。

#### 17.20.3 分族清单（209 项，全部 K1）

| 族 | 项数 | 代表项 | 每项行数 | 小计 |
|---|---|---|---|---|
| 1 色彩空间转换 | 19 | sRGB↔linear、XYZ、LAB、LUV、Oklab、Jzazbz、HSLuv、CAM16-UCS、YCbCr、CMYK… | 30–45 | 0.7k |
| 2 点算子 | 26 | gamma、levels、monotone-cubic curve、auto white balance、vibrance、solarize、posterize、sepia、false color、luminance threshold… | 25–60 | 1.1k |
| 3 直方图类 | 12 | 全局均衡、HSV/LAB/LUV/HSL 分通道均衡、CLAHE（LAB/LUV/HSV/HSL 四档）、自适应均衡 | 60–120 | 1.1k |
| 4 卷积与滤波 | 34 | gaussian / box / stack / tent / poisson blur、unsharp、bilateral、median、kuwahara、sobel、laplacian、prewitt、emboss、crosshatch… | 40–90 | 2.3k |
| 5 形态学 | 10 | erode、dilate、open、close、tophat、blackhat、morph gradient、thinning、skeleton、distance transform | 30–70 | 0.5k |
| 6 抖动 | 16 | Floyd–Steinberg、Atkinson、Jarvis–Judice–Ninke、Stucki、Burkes、Sierra（3 变体）、Bayer 2/3/4/8、random、threshold、blue-noise、Riemersma | 30–60 | 0.7k |
| 7 量化与调色板 | 10 | median cut、octree、k-means、Wu、ImageQuant 式、固定调色板映射、误差扩散×调色板 | 60–150 | 0.9k |
| 8 色调映射 | 10 | Reinhard、Reinhard–Jodie、ACES filmic、Uchimura、Drago、Hable、Hejl–Burgess、log、exponential | 30–50 | 0.4k |
| 9 重采样 | 20 | nearest / bilinear / bicubic（B-spline、Catmull-Rom、Mitchell）/ Lanczos 2-3-4 / spline16 / box / triangle / Gaussian / area + 4 档色彩空间加权 | 25–40 | 0.6k |
| 10 几何扭曲 | 12 | swirl、bulge / pinch、sphere、glass sphere、polar、polar-log、Möbius、fractal glass、marble、water、perlin distortion | 40–80 | 0.7k |
| 11 程序化纹理与噪声 | 40 | Perlin / simplex / value / worley / cellular / fbm / ridged / turbulence、checker / stripe / hex / halftone、blue-noise mask、颗粒 / 扫描线 / 纸张 / 网点 12 种 | 30–60 | 1.8k |
| **合计** | **209** | | | **10–13k** |

**209 这个数怎么来的**：按 G'MIC 的 11 个相关分类逐条筛，只留"字符格上成立 + 零依赖可实现 + 有独立 kernel"的，筛完就剩 209。不是凑到 200。

#### 17.20.4 209 → 443：三条真路，以及为什么不是 500

| 路径 | 加多少 | 判据（不满足就不算） |
|---|---|---|
| 纹理族补全 40 → 160 | +120 | 每个是独立噪声/图案生成核，2/16/256 色三档都能出图 |
| 核生成器 34 → 90 | +56 | 参数化核族（可分离/不可分离、各向异性、方向数）算独立 kernel；同一核改半径**不算** |
| 扭曲族 12 → 70 | +58 | 每个独立坐标映射；逆映射可解，或明确声明不可逆并给误差界 |
| **合计** | **209 → 443** | |

**为什么停在 443 而不是 500**：再往上只能靠"辅助图 / 多光谱 / 3D 体积 / 外部命令"这类前提去凑，搬过来要么破零依赖，要么在字符格上根本没意义。**443 是"字符格 + 零依赖 + 独立 kernel"三个约束下的真实上限**；写 500 是骗自己，写 1,000 就是第二个"200 组件 vs Qt 50"。

#### 17.20.5 一个 op 怎么才算数（六条，缺一条不进账）

1. 登记 `CapDesc`：`level=K1`、`params` schema、`kernel` 指针、`golden` tag、`deps=none`；
2. 2 张 golden：参数边界 + 极端输入（全黑 / 单像素 / 1×1 / 非 2 幂宽度 / 4000×4000）；
3. 三档降级：2 色 / 16 色 / 256 色，且字符 / 半块 / 盲文 三形态各一张；
4. 可逆性声明：色调映射、色彩空间这类必须给逆映射误差界（≤1 LSB），或明说不可逆；
5. 性能预算：1080p 单 op ≤ 15ms，字符格 200×60 ≤ 0.2ms；超了要进 LOD 降级表（§17.9）；
6. **不算数的四种**：只改默认参数的新 op、只换名字的别名、依赖外部命令的、需要辅助图的。

#### 17.20.6 行数

209 项 ≈ **10k–13k**；443 项 ≈ **22k–27k**（含 golden 生成脚本，不含 golden 图像本体）。

---

### 17.21 第四曲线（二）：操作面板目录 900 条（G1）

定位：终端应用的"工具矩阵"。Image Toolbox 有 40+ 个单职责工具加命令面板，用户能在里面找到任何东西；而【现状】`ImmediateApp` 只有几十个硬编码动作，`--help` 无法自我描述。900 条命令填的就是这一层。

| 类 | 条数 | 代表 |
|---|---|---|
| 会话 | 40 | `:open`、`:save`、`:reload`、`:quit`、`:session restore` |
| 视图 | 120 | `:zoom`、`:pan`、`:fit`、`:split`、`:focus`、`:follow` |
| 数据 | 180 | `:load csv`、`:filter`、`:group`、`:agg`、`:sort`、`:derive` |
| 样式 | 110 | `:style set`、`:theme`、`:palette`、`:ornament` |
| 动画 | 130 | `:play`、`:pause`、`:seek`、`:verb`、`:ease`、`:stagger` |
| 布局 | 90 | `:layout grid`、`:inset`、`:dual-axis`、`:break` |
| 导出 | 80 | `:export png`、`:export gif`、`:export avif`、`:export svg` |
| 主题 | 60 | `:theme import`、`:theme export`、`:theme gen` |
| 调试 | 50 | `:debug hit`、`:debug ir`、`:profile`、`:capdesc` |
| 插件 | 40 | `:plugin load`、`:plugin list`、`:plugin call` |
| **合计** | **900** | |

判据：

1. `--help` / `:help` 全部由 `args_schema` 生成，**零手写帮助文本**；
2. 每条 headless 跑一次留快照（文本 golden，不是图，成本低）；
3. `tools/check_cmds.py`：无未登记命令、无死命令（`executor` 未被任何路径调用即 fail）、无重名；
4. 每条标注 `idempotent` 与 `scriptable`（能否进批处理链）。

行数 **9k–14k**（5–15 行/条）。**定级 G1**：它复用已有 API、不产生新算法，所以单独报数，**不并进能力数**（见 §21.8 三本账）。

---

### 17.22 百级可用性轴（四条，明确不凑千）

| 轴 | 项数 | 级别 | 内容 | 行数 |
|---|---|---|---|---|
| 导出预设 | **50** | T1 | `README 首屏 120×40`、`终端截图 2x`、`X 卡片 1200×630`、`海报 1240×1420`、`GitHub Social 1280×640`… **50 个具名平台场景**，每条自带尺寸/色深/编码/质量（v0.5e 改口径、v0.5f 定数：不许用"6 × 8"或"场景 × 主题"描述） | 1.5k–2.5k |
| 主题互导 | **41 格式** | K1 | GIMP / ASE / ACO / ACT / JSON / CSS vars / iTerm2 / Windows Terminal / Alacritty / Kitty / VS Code theme / Xresources… 每格式解析+写出 60–110 行 | 3k–4.5k |
| 终端能力矩阵 | **20 断言**（原 120 组合 → v0.5e 乘法剔除，见 §17.29） | G1 | 12 × 5 × 4 是乘法抽样；真功夫只留"协议 5 × 关键行为 4"20 条降级断言 | 0.5k–0.8k |
| 数据 op 目录 | **400** | K1 | 在已复刻的 NumPy / Pandas 语义上补缺口到 400 | 6k–9k |

**为什么不做到千**：这四条里唯一有千级空间的是数据 op，但它对着 pandas 语义表写，凑到 1,000 就得自己发明 API，那是注水。导出预设与终端矩阵是数据行，扩到千只是复制粘贴，同样不进账。

---

### 17.23 第四曲线总账（六条千级轴）

| # | 轴 | 级别 | 现状（实测） | 目标 | 行数 | golden |
|---|---|---|---|---|---|---|
| 1 | 样式 | T1 | 0（v0.3 规划） | **1,221** | 10k–17k | 4,884（1,221×4，按 §21.4 LOD 抽） |
| 2 | 动画动词 | K1 + 参数 | 508 行 | **1,028** | 14k–22k | 按 LOD 抽（§21.4） |
| 3 | 图像后处理 | K1 | 0 | **209 → 443** | 10–13k / 22–27k | 418 → 886（每项 2 张） |
| 4 | 符号与命令表 | T1 | 0 | **1,800–2,400** | 8k–12k | 文本 golden（50 表达式×3 宽） |
| 5 | 色表 | T1 | **5 张**（`colormap.hpp` 42 行） | **700–900** | 10k–13k | 每族 1 张参考条 |
| 6 | 操作面板 | G1 | 0 | **900** | 9k–14k | 900 条文本快照 |
| — | 刻度 | K1 | 5 个定位函数 + 1 格式器 | 30 类 | 3k–4k | 30+ 极端域 |
| — | 尺度 + 仿射 | K1 | 7 种（635 行） | 41 | 5k–6.3k | 41×3 |
| — | 导出预设 | T1 | 6 格式 × 8 选项 | 120 | 1.5k–2.5k | 120 |
| — | 主题互导 | K1 | 0 | 41 格式 | 3k–4.5k | 41 |
| — | 终端矩阵 | T1 | 0 | 120 | 1k–1.5k | 120 |
| — | 数据 op | K1 | 未清点（需 `capdesc scan` 实测） | 400 | 6k–9k | 400 |
| — | **媒体编解码（§17.24）** | T1 + K1 | **2,900 行 / 10 格式**（解仅 3 个原生） | **29 格式 / 174 格**（139 ✅ + 35 NA） | 10k–14k | 每格式 4–12 份语料 + golden |

**六条千级轴 = 样式、动画、后处理、符号与命令、色表、操作面板**；其中纯 T1 两条（符号、色表），G1 一条单列（操作面板），其余 K1。

**另有一条百级轴**：媒体编解码（§17.24，29 格式 / 174 格 / 10k–14k 行）。它按"格式 × 六位能力位"记账，**不进六条千级轴，也不与它们相加**。

**v0.5d 更正**：本节"六条千级轴"的说法不准确——按「≥1,000 项」严格算，六条里只有 3 条过线（样式 / 动画 / 符号与命令）。v0.5d 新增 §17.25 字形合成、§17.26 命名色、§17.27 数据算子后，**过千的变成 6 条**；百级轴经 v0.5e 乘法剔除后为 **15 条**、v0.5g 补 GUI/Web 后为 **17 条**、v0.5i 撤回 UI 组件后终态 **16 条**，准确口径见 **§17.28** 与 **§17.29**（错误清单 B5）。

**本批（§17.20–§17.22）行数**：10–13 + 9–14 + 1.5–2.5 + 3–4.5 + 1–1.5 + 6–9 = **30.5k–44.5k**。

---

### 17.24 第五增长曲线：媒体编解码轴（M 轴，百级 174 格）

> **编号读法**：本节内部凡写 `§N.M`，一律指 `§17.24.N.M`，不指本文其它章。
> **状态约定**：【现状】= 在 `a1b908d1` 上核实到的代码与行数；【规划】= 尚未实现；【待定】= 需拍板（集中在本节 §15）。
> **与千级的关系**：M 轴是**百级轴，明确不进千级**。理由与 D22 一致——格式数天然两位，凑千只有靠乘数注水。

#### 17.24.0 本轴要解决的问题

一句话：**库能画图，也要能读图和存图；读图和存图的每一格能力必须有账、有语料、有 golden。**

当前事实是：图片侧约 2,900 行，格式十来种，但**解码只有 png/bmp/webp 三个是原生**，jpeg/gif 全靠 stb，而 stb 默认还是关的。所以"支持 JPEG"这句话在默认构建下是假的。

本文把这块从"零散文件"变成"一条有纪律的轴"：

1. 格式清单全量写死（含冷门，只要还有一个用户就做）
2. 能力以「格式 × 六位」矩阵记账，每格必须 ✅ 或显式 N/A+理由
3. 覆盖广度记 T1、算法强度记 K1，不混算
4. 每个 ✅ 挂语料 + golden，缺一不算
5. 明确不进千级，避免与 D22 的四条不凑数写死冲突

---

#### 17.24.1 定位与边界

##### 17.24.1.1 做什么

| 类别 | 内容 |
|---|---|
| 解码 | 静态图、动画、多页、多图层（合成视图） |
| 编码 | 静态图、动画；质量/无损参数化 |
| 容器 | 单图容器（PNG/GIF/WebP/AVIF）、多页容器（TIFF/ICO）、动画容器（GIF/APNG/WebP/AVIF） |
| 元数据 | EXIF / ICC / XMP / tEXt 的读取与保留（写入可选） |
| 与终端衔接 | 解出的 `Bitmap` 直接进 `media::image::convert::luminance_field` 与 `render`/`raster` 链 |

##### 17.24.1.2 不做什么（写死，防跑偏）

1. **不做通用图像编辑**：不改像素做滤镜（滤镜在 `§17.20` 图像后处理轴）
2. **不做色彩管理引擎**：只做 ICC profile 的"读取 + 按 sRGB 近似转换"，不做完整 CMM
3. **不做视频编解码**：AV1/HEVC/H.264 归视频侧，M 轴只管"容器封装"（MP4/AVIF/WebM）
4. **不做 GPU 纹理管线**：DDS/KTX2 只做"解码成一帧 Bitmap"，不做格式转换回写
5. **不追求 100% 规范覆盖**：每个格式在 §7 里写死"支持到什么程度"，超出的部分返回 `Unsupported` 而不是猜着解

##### 17.24.1.3 与既有模块的边界

| 模块 | 职责 | 与 M 轴的关系 |
|---|---|---|
| `src/media/image/decoder.cpp` | 格式嗅探 + 分发 | M 轴的**唯一入口**，新增格式在此 switch 加分支 |
| `src/media/image/encode.cpp` | 编码分发 | 同上 |
| `src/media/media.cpp` | 编解码器注册表 + `has_encoder/has_decoder` | M 轴对外可见性的**唯一真源** |
| `include/termchart/core/bitmap.hpp` | 位图容器（RGBA8 主路径） | M 轴的通用中间表示 |
| `include/termchart/media/image/convert.hpp` | `luminance_field` / `field_to_bitmap` | 上游消费点，M 轴不改它 |
| `src/media/encoder/av1/**`、`src/media/encoder/hevc/**` | 视频编码核心 | 不在 M 轴，M 轴只包容器 |
| `src/raster/**` | 场 → CellBuffer | 下游消费点，M 轴不碰 |
| `src/protocol/{kitty_graphics,sixel}.cpp` | 终端像素协议 | 下游消费点，M 轴出 `Bitmap` 即止 |

**分叉原则**：M 轴的一切产物终止于 `Bitmap`（或多帧 `std::vector<Bitmap>`），不许越界到 `CellBuffer`/`FloatField`。这条与"后端在绘制调用层分叉"是同一条纪律。

---

#### 17.24.2 现状实测（基线 `a1b908d1`）

##### 17.24.2.1 图片侧文件与行数【现状】

| 行数 | 文件 | 作用 |
|---|---|---|
| 719 | `src/media/image/png.cpp` | PNG 解码（原生） |
| 703 | `src/media/image/h264_intra.cpp` | H.264 帧内（属视频侧） |
| 368 | `src/media/image/mp4.cpp` | MP4 封装 |
| 354 | `src/media/image/jpeg_encode.cpp` | JPEG 编码（原生，仅编码） |
| 337 | `src/media/image/gif_encode.cpp` | GIF 编码（原生，仅编码） |
| 318 | `src/media/image/webp_encode.cpp` | WebP 编码（VP8L 字面量） |
| 248 | `src/media/image/webp_decode.cpp` | WebP 解码（原生，仅自家产出） |
| 240 | `src/media/image/bmp.cpp` | BMP 解码（原生） |
| 214 | `src/media/image/h264_encode.cpp` | H.264 编码（属视频侧） |
| 203 | `src/media/image/av1_encode.cpp` | AV1 入口 |
| 145 | `include/termchart/media/image/encode.hpp` | `EncodeOptions` |
| 139 | `src/media/image/png_encode.cpp` | PNG 编码（原生） |
| 122 | `src/media/image/decoder.cpp` | 嗅探 + 分发 |
| 85 | `include/termchart/media/image/field.hpp` | `FloatField` |
| 85 | `include/termchart/media/image/convert.hpp` | `luminance_field` / `field_to_bitmap` |

图片侧合计约 **2,900 行**（不含视频编码核心）。

##### 17.24.2.2 已注册格式【现状】

注册表 `media.cpp` 中 `name()` 返回：`png`、`jpeg`、`gif`、`webp`、`mp4`、`av1`、`avif`。`has_encoder` 对 `avif`/`av1`/`ivf`/`mp4`/`png` 均为真。

##### 17.24.2.3 编/解能力矩阵【现状】

| 格式 | 编码 | 解码 | 说明 |
|---|---|---|---|
| PNG | 原生 139 行 | 原生 719 行 | 双向齐全 |
| JPEG | 原生 354 行 | **无原生** | `decode_image` 走 `decode_stb` |
| GIF | 原生 337 行 | **无原生** | `decode_stb` 只取首帧，注释明写"静态图库语义" |
| WebP | 原生 318 行 | 原生 248 行 | 解码只覆盖自家产出的无损字面量流，含变换的外部 WebP 回落 stb |
| BMP | — | 原生 240 行 | |
| AVIF | 封装在 `media.cpp` | — | 只写不读 |
| MP4 | 原生 368 行 | **无** | 只写不读 |

##### 17.24.2.4 已知缺口【现状】

1. **JPEG 解码缺失**：`case DetectedFormat::Jpeg:` 落到 `decode_stb`，而 `TERMCHART_HAVE_STB_IMAGE` 默认 OFF（`cmake/FindTermchartDeps.cmake:16` 置 OFF，检测到 `third_party/stb` 才 ON）。
2. **GIF 解码缺失**：同上，且即便 STB 开着，`decode_stb` 用的是 `stbi_load_from_memory`，只解首帧；vendored `stb_image.h` 里其实已有 `stbi_load_gif_from_memory`（返回全部帧 + 每帧 delay），当前未被调用。
3. **WebP 解码覆盖面窄**：只能解自家编码器的输出，外部 WebP（VP8 有损、含变换、动图）解不了。
4. **WebP 编码无压缩收益**：318 行里没有 LZ77 回溯匹配与 Huffman 码表优化，256×256 编码出 264,518 B，比原始 RGBA（196,608 B）还大。实测单帧 RGB PSNR 为无穷（真无损），但体积不可用。
5. **AVIF/MP4 只写不读**：能产出，不能回读校验。
6. **无 `has_decoder("jpeg"|"gif"|"tiff"|"ico"…)`** 这类查询能力，UI/文档无法如实告知。

---

#### 17.24.3 轴的定义与计数口径

##### 17.24.3.1 为什么是百级不是千级

按 D22「四条不凑数写死」，图种不做千级、滤镜上限 443，同理：**格式数天然是两位数**，要凑到千只有一种办法——按"格式 × 位深 × 色彩空间 × …"相乘。那是乘数注水，`capdesc` 那一关过不了，也会让 golden 成本翻倍却没有真实收益。

所以 M 轴的对外口径写死：

> **M 轴 = 百级轴，规模 150–200 项，明确不进千级。**

##### 17.24.3.2 三本账在 M 轴的落地

| 账 | M 轴上的含义 | 是否计入对外"能力数" |
|---|---|---|
| **K1 算法** | 熵编码器（LZW/Huffman/Deflate/算术）、色彩转换、量化抖动、交错重排、disposal 合成 | 计入 |
| **T1 表** | 格式表项：魔数、扩展名、能力位、每格式支持范围 | 计入（但按"行"计，不按"格"乘） |
| **G1 胶水** | `decoder.cpp` 的 switch、注册表条目、`has_decoder` 查询、错误码映射 | **不计入**，单列 |

计数规则（写死）：

1. 一个格式算 **1 个 T1 项**，不管它内部有几个能力位为 ✅
2. 一个格式的解码器若复用已有熵解码器，**不新增 K1**；新写熵解码器才算
3. `_r` 式变体（如 WebP 动图 vs 静图）不重复计 T1
4. 语法糖入口（`load()` 自动嗅探）不算 op

##### 17.24.3.3 计数单位：格式 × 能力位

对外表述必须带两个数：**格式数** + **能力格数**，两数都要能对上附录 D 的实物表。

算式（写死，不许换算法）：

```text
项数 = 格式数 × 6
主线：29 格式 × 6 = 174 格  →  ✅ 139 格  +  N/A(理由) 35 格
可选四格式拍板后并入：33 格式 × 6 = 198 格
上限（含保留槽）：34 × 6 = 204 格
```

174 落在"百级 150–200 项"区间内，这就是"百级"的算法来源——**按格式乘能力位，不按位深再乘一层**。

对外只能说"**29 个格式 / 174 格**"，不许只说"支持 29 种图片"，也不许把 N/A 的 35 格说成"支持"。

> 本文的 139 / 35 是设计目标预估；脚本跑完后的实测数字为准，回改本文。

##### 17.24.3.4 上限与不进千级的理由（写死）

1. **主线 29 个格式**（附录 D 全表），**可选 4 个**（本节候选清单逐个拍板），合计上限 **33**，外加 1 个保留槽 = 34（错误清单 C6：原 §7.21 / §4.6 节号无对应节，改实指）
2. 能力格数：主线 **174**，可选并入后 **198**，上限 **204**
3. 新增格式只允许"有真实用户证据"的；"看起来经典"不算证据
4. 任何"按位深再乘一次""按色彩空间再乘一次"的计数一律 fail
5. 对外数字由 `tools/check_formats.py` + `tools/capdesc.py` 生成，人工填的数字 fail

##### 17.24.3.5 与 §17.20 图像后处理轴的分界

| 归属 | 内容 |
|---|---|
| **M 轴（本文）** | 从字节到 `Bitmap`：格式解析、熵解码、色彩反变换、帧合成、元数据读取 |
| **§17.20 后处理轴** | 从 `Bitmap` 到 `Bitmap`：缩放、旋转、模糊、锐化、抖动、量化、色彩映射、蒙版、合成 |

一句话：**进 `Bitmap` 之前归 M，之后归后处理。** 两轴都吃 `Bitmap`，但谁都不许改对方的入口。

---

#### 17.24.4 格式清单（全量）

##### 17.24.4.1 分档原则

不按"年代久远"剔除，按**调用链真实性**排实施顺序。四项判据：

1. 有没有真实文件会出现在终端用户面前（截图、录屏、素材、扫描件）
2. 有没有别的工具会把它当交换格式（`convert`、`ffmpeg`、netpbm 能直出）
3. 解码后的内容对终端场景有意义（像素/索引色/灰度）
4. 实现成本是否在"两三百行"量级

判据 1–3 决定"做不做"，判据 4 只决定"先做后做"。

##### 17.24.4.2 常用（8）

| 格式 | 扩展名 | 编码 | 解码 | 备注 |
|---|---|---|---|---|
| PNG | `.png` | ✅ 有 | ✅ 有 | 已齐全 |
| APNG | `.png`(acTL) | 规划 | 规划 | 动图 PNG |
| JPEG | `.jpg/.jpeg` | ✅ 有 | **待做** | baseline 优先，渐进次之 |
| GIF | `.gif` | ✅ 有 | **待做** | 含 disposal |
| WebP | `.webp` | ✅ 有（待优化） | ✅ 部分 | 外部 VP8 待补 |
| AVIF | `.avif` | ✅ 有（封装） | 规划 | 读需 AV1 解码 |
| BMP | `.bmp` | 规划 | ✅ 有 | 编码便宜，补上 |
| TGA | `.tga` | 规划 | 待做 | 3D 贴图、老工具 |

##### 17.24.4.3 中频（8）

| 格式 | 扩展名 | 说明 |
|---|---|---|
| PSD / PSB | `.psd/.psb` | 只读合成视图（merged image data） |
| TIFF | `.tif/.tiff` | 单页 + 多页；压缩 1/5/8/32773 |
| ICO / CUR | `.ico/.cur` | 内嵌 PNG 或 DIB + AND mask |
| PNM（P1–P6） | `.pbm/.pgm/.ppm` | 极便宜，测试语料首选 |
| PAM（P7） | `.pam` | PNM 的通用化，带 TUPLTYPE |
| HDR | `.hdr` | Radiance rgbe，RLE 扫描线 |
| QOI | `.qoi` | 极简，适合当 golden 对照 |
| Farbfeld | `.ff` | 16 位 RGBA 裸流，测试用 |

##### 17.24.4.4 低频但有用户（9）

| 格式 | 扩展名 | 用户群 |
|---|---|---|
| XBM | `.xbm` | X11 光标/图标，C 源码形式 |
| XPM | `.xpm` | X11 图标，C 源码形式 |
| PCX | `.pcx` | 老 DOS/Windows 图像，RLE 平面 |
| Sun Raster | `.ras/.sun` | 老 Unix 工作站 |
| IFF / ILBM | `.iff/.lbm` | Amiga 时代的图，ByteRun1 + 位平面 |
| PIC（Softimage） | `.pic` | 老 3D 软件纹理 |
| DDS | `.dds` | DXT1/3/5、BC7 |
| KTX / KTX2 | `.ktx/.ktx2` | GL 纹理容器 |
| PNM ASCII 变体（P1/P2/P3） | 同上 | 教学、shell 直出 |

##### 17.24.4.5 可选（4，需逐个拍板）

JPEG 2000（`.jp2`）、EXR（`.exr`）、JPEG XR（`.jxr`）、HEIF（`.heif`，与 AVIF 同族）。

拍板口径：只有当"有一个真实用户能用上"才做，且仍记 T1 不记 K1。

##### 17.24.4.6 全量表（对外口径的唯一来源）

| # | 格式 | 魔数（前 4–8 字节） | 编码 | 解码 | 位深 | 动画 | 元数据 |
|---|---|---|---|---|---|---|---|
| 1 | PNG | `89 50 4E 47 0D 0A 1A 0A` | ✅ | ✅ | 1/2/4/8/16 | APNG | tEXt/zTXt/iCCP/eXIf |
| 2 | APNG | 同 PNG + `acTL` | 规划 | 规划 | 8/16 | ✅ | 同上 |
| 3 | JPEG | `FF D8 FF` | ✅ | 待做 | 8/12 | — | JFIF/EXIF/ICC |
| 4 | GIF | `47 49 46 38` | ✅ | 待做 | 1–8 索引 | ✅ | 注释块/循环 |
| 5 | WebP | `52 49 46 46 … 57 45 42 50` | ✅ | 部分 | 8 | ✅ | EXIF/ICCP/XMP |
| 6 | AVIF | `… 66 74 79 70 61 76 69 66` | ✅ | 规划 | 8/10 | ✅ | ICC/EXIF |
| 7 | BMP | `42 4D` | 规划 | ✅ | 1/4/8/16/24/32 | — | V4/V5 头 |
| 8 | TGA | 无魔数（尾部 `TRUEVISION-XFILE`） | 规划 | 待做 | 8/15/16/24/32 | — | 扩展区 |
| 9 | PSD | `38 42 50 53` | — | 待做 | 8/16/32 | — | 资源块 |
| 10 | PSB | `38 42 50 53` + ver 2 | — | 待做 | 8/16/32 | — | 资源块 |
| 11 | TIFF | `49 49 2A 00` / `4D 4D 00 2A` | — | 待做 | 1–16 | 多页 | EXIF/XMP/ICC |
| 12 | ICO | `00 00 01 00` | — | 待做 | 1/4/8/24/32 | — | — |
| 13 | CUR | `00 00 02 00` | — | 待做 | 同上 | — | 热点坐标 |
| 14 | PBM | `50 31` / `50 34` | 待做 | 待做 | 1 | — | — |
| 15 | PGM | `50 32` / `50 35` | 待做 | 待做 | 8/16 | — | — |
| 16 | PPM | `50 33` / `50 36` | 待做 | 待做 | 8/16 | — | — |
| 17 | PAM | `50 37` | 待做 | 待做 | 8/16 | — | TUPLTYPE |
| 18 | HDR | `23 3F 52 41 44 49 41 4E 43 45` | — | 待做 | 32f | — | 头行 |
| 19 | QOI | `71 6F 69 66` | 待做 | 待做 | 8 | — | — |
| 20 | Farbfeld | `66 61 72 62 66 65 6C 64` | 待做 | 待做 | 16 | — | — |
| 21 | XBM | 文本 `#define` | — | 待做 | 1 | — | — |
| 22 | XPM | 文本 `/* XPM */` | — | 待做 | 索引 | — | — |
| 23 | PCX | `0A` + ver | — | 待做 | 1/4/8/24 | — | 调色板 |
| 24 | Sun Raster | `59 A6 6A 95` | — | 待做 | 1/8/24/32 | — | — |
| 25 | IFF/ILBM | `46 4F 52 4D … 49 4C 42 4D` | — | 待做 | 1–8 平面 | — | CMAP |
| 26 | PIC | 头部小端 | — | 待做 | 8 | — | — |
| 27 | DDS | `44 44 53 20` | — | 待做 | 压缩块 | — | DX10 头 |
| 28 | KTX | `AB 4B 54 58 20 31 31` | — | 待做 | GL 枚举 | mip 链 | KV 对 |
| 29 | KTX2 | `AB 4B 54 58 20 32 30` | — | 待做 | GL 枚举 | mip 链 | KV 对 |
| 30 | JP2 | `00 00 00 0C 6A 50 20 20` | — | 可选 | 1–16 | — | JP2 盒 |
| 31 | EXR | `76 2F 31 01` | — | 可选 | 16f/32f | 多 part | 属性 |
| 32 | JPEG XR | `49 49 BC 01` | — | 可选 | 8/16/32 | — | — |
| 33 | HEIF | `… 66 74 79 70 68 65 69 63` | — | 可选 | 8/10 | ✅ | ICC/EXIF |
| 34 | （保留槽） | — | — | — | — | — | — |

**表的口径**：1–29 号是**主线 29 个格式**（= 174 个能力格，对外数字用这一档）；30–33 号是**可选四格式**，拍板后才并入（并入则 33 格式 / 198 格）；34 号是保留槽，不填不给对外用。

按"只要还有一个用户就做"的纪律，**1–29 号一个都不许因年代久远剔除**：PIC、Sun Raster、ILBM 都在主线里，不是"以后考虑"。

---

#### 17.24.5 能力位矩阵

##### 17.24.5.1 六位定义（判定口径写死）

| 位 | 名 | ✅ 的判定 | 不许含混的地方 |
|---|---|---|---|
| B1 | 解码 | `decode_image()` 对该格式返回 `Result<Bitmap>` 且语料解出像素与 golden 一致 | 不许"识别格式但返回 Unsupported"算 ✅ |
| B2 | 编码 | `encode()` 产出该格式，且能被第三方工具打开 | 不许只产出自家能读的流 |
| B3 | 位深 | 该格式规范内的全部位深都有分支，或显式声明"只支持子集" | "只支持 8 位"必须写成 N/A(子集)，不许写 ✅ |
| B4 | 色彩空间 | 该格式规范内的色彩模型都有到 RGBA8 的正确映射 | CMYK→RGB 必须有公式与白点，不许拿 RGB 当 CMYK 硬解 |
| B5 | 动画/多帧 | 多帧全部解出，含帧间合成（disposal/叠加）与每帧延时 | 只解首帧必须写 N/A |
| B6 | 元数据 | EXIF/ICC/XMP/文本块能读取并保留在 `ImageMeta` 里 | 只读不算是"能读"，要有结构体出口 |

##### 17.24.5.2 N/A 的写法与允许理由

只有四种理由算合法 N/A：

1. `N/A(格式无此概念)` —— 如 BMP 没有动画
2. `N/A(子集声明)` —— 如"只支持 baseline JPEG，渐进式不做"
3. `N/A(生态已死)` —— 如 PIC 的 24 位变体实际不存在可用样本
4. `N/A(超出预算)` —— 明确记为技术债，进 §13 的债表

写法固定为 `N/A(理由)`，**不许留空、不许写 `-`、不许写"以后补"**。留空即 fail（由 `check_formats.py` 判）。

##### 17.24.5.3 矩阵模板（每个格式一块，主线共 29 块）

```text
# 格式：GIF
B1 解码      ✅  src/media/image/gif_decode.cpp  gif_decode()
B2 编码      ✅  src/media/image/gif_encode.cpp  encode_gif()
B3 位深      ✅  1/2/4/8 索引色（含调色板量化到 256）
B4 色彩空间  ✅  索引色 → sRGB；透明索引单独位
B5 动画      ✅  disposal 0/1/2/3 + delay(1/100s) + NETSCAPE2.0 loop
B6 元数据    N/A(格式无 EXIF，只有注释块 → 归入 meta.comments)
语料         corpus/gif/{static,anim,transparent,interlaced,local-palette,disposal2,disposal3}.gif
golden       golden/gif/*.rgba
```

##### 17.24.5.4 自动判定规则（`tools/check_formats.py`）

四条检查，任一不过即红灯：

1. **补齐检查**：全量表每一行 × 六位，必须匹配 `✅`、`✅(范围)` 或 `N/A(...)`，正则 `^(✅(\(.+\))?|N/A\(.+\))$`
2. **符号检查**：每个 ✅ 必须能在 `src/media/image/` 里找到对应符号（解码找 `*_decode*`，编码找 `*_encode*`）；找不到即 fail
3. **语料检查**：每个 ✅ 的语料目录非空，且 golden 文件数与语料数一致
4. **反查一致性**：`media.cpp` 注册表里有该格式 ⇔ 全量表 B1 或 B2 至少一个 ✅；注册了但表里没有 = fail，表里有但没注册 = 警告

输出格式固定：

```text
formats=29  cells=174  ok=139  na=35  missing=0  fail=0
```

这行数字就是对外口径，直接进 `capdesc stats`，人工写数字 fail。

---

#### 17.24.6 通用解码框架

##### 17.24.6.1 三步骨架（所有格式只填这三段）

```text
① 头解析（parse_head）
   读魔数 → 校验 → 取出宽高/位深/色彩类型/帧数/压缩法 → 产出 HeadInfo
   失败必须返回具体错误码，不许返回空 Bitmap

② 像素排布（layout）
   行序（top-down / bottom-up）、行对齐（BMP 4 字节 / 逐行无填充）、
   平面顺序（ILBM 位平面 / PCX 平面 / TIFF planar）、交错（Adam7 / GIF interlace）

③ 解压（decompress）
   无压缩 / RLE(PackBits, ByteRun1) / LZW(GIF, TIFF) / Deflate(PNG, TIFF)
   / Huffman(JPEG) / rgbe(HDR) / 块压缩(DXT, BC7)
```

**纪律**：解压器与格式解耦。同一解压器被多个格式复用（Deflate 被 PNG/TIFF 复用，LZW 被 GIF/TIFF 复用），写在 `src/media/image/compress/` 下，不塞进格式文件。

##### 17.24.6.2 与 `decoder.cpp` 的接入点

现有结构已正确，只需加分支：

```cpp
Result<Bitmap> decode_image(const std::uint8_t* data, std::size_t size) {
    switch (sniff_image_format(data, size)) {
        case DetectedFormat::Png:  return decode_png(data, size);
        case DetectedFormat::Bmp:  return decode_bmp(data, size);
        // 新增：每格式一支，原生优先，stb 只作最后 fallback
        case DetectedFormat::Gif:  return decode_gif(data, size);       // 新增
        case DetectedFormat::Jpeg: return decode_jpeg(data, size);      // 新增
        ...
        default: return Unexpected<ErrorCode>(ErrorCode::Unsupported);  // 如实说，不猜
    }
}
```

三条纪律：

1. **原生优先，stb 最后** —— 与现有 WebP 分支一致的写法（`decode_webp` 失败且错误为 Unsupported 时才回落 stb）
2. **多帧格式必须另有入口** —— `decode_image` 只返回首帧，动画走 `decode_frames() -> Result<std::vector<Frame>>`，不许在同一函数里靠参数切换语义
3. **不许靠 `#ifdef` 决定"支持不支持"** —— stb 开关只能决定 fallback 是否存在，不能决定 `has_decoder()` 的返回值

##### 17.24.6.3 错误码与"如实 Unsupported"

| 情形 | 返回 |
|---|---|
| 魔数不匹配 | `ErrorCode::ParseError` |
| 魔数匹配但实现不支持该子集（如渐进式 JPEG） | `ErrorCode::Unsupported` |
| 数据截断 | `ErrorCode::ParseError` |
| 宽高/像素数超出上限 | `ErrorCode::InvalidArgument` |
| 内存不足 | `ErrorCode::OutOfMemory` |
| 内部逻辑错误（不该发生） | `ErrorCode::Internal` |

**严禁**为了"看起来支持"而返回一张空图或灰图。空图比 Unsupported 更坏，因为调用方无法区分。

##### 17.24.6.4 内存与上限（防解压炸弹）

| 限制 | 值 | 理由 |
|---|---|---|
| 单边最大 | 32,768 px | 超过即拒绝（AVIF/HEIF 允许更大但终端场景无意义） |
| 总像素 | 268,435,456（8192²×4 量级） | 与 `Bitmap` 的 `std::uint32_t` 索引兼容 |
| 单帧字节 | 1 GiB | 4 通道 × 上限像素 |
| 动画总帧 | 10,000 | 防"一帧一像素 × 百万帧" |
| 解压膨胀比 | 单块声明尺寸 > 实际可用 1000× 时拒绝 | 防 zip bomb 式声明 |

所有上限集中在一个头里（`media/image/limits.hpp`），不在各格式文件里各写一遍——这条与盒模型"只有一处做减法"是同一纪律。

---

#### 17.24.7 各格式规范（逐格式，本节是实施依据）

> 写法约定：每节给「容器/字段 → 必须处理的边界 → 支持范围声明 → 验收点」。支持范围声明即 §5 里那一格的依据，超出范围一律 `Unsupported`，不许猜。

##### 17.24.7.1 PNG / APNG

**容器**：8 字节签名 `89 50 4E 47 0D 0A 1A 0A`；`IHDR`（w/h 各 4B BE、bit depth、color type、compression=0、filter=0、interlace 0/1）、`PLTE`、`tRNS`、`IDAT`（可多块，拼接后 zlib 解）、`IEND`。辅助块：`gAMA`/`sRGB`/`cHRM`/`iCCP`/`tEXt`/`zTXt`/`iTXt`/`eXIf`/`pHYs`/`bKGD`。

**必须处理的边界**：

1. 位深 1/2/4/8/16；16 位为大端，落 RGBA 时右移 8 位（不许直接截断）
2. 色彩类型 0（灰度）/2（RGB）/3（索引）/4（灰度+A）/6（RGBA）；索引色必须 `PLTE`
3. 五种行滤波 `None/Sub/Up/Average/Paeth`，每条扫描线首字节是滤波类型；滤波必须**逐像素重建**，不许跳
4. Adam7 七趟交错：每趟有自己的起止偏移与步长，行滤波按趟独立
5. `tRNS` 三种语义完全不同：索引色是单字节索引、灰度和 RGB 是颜色键（color key）
6. `iCCP`/`sRGB`/`gAMA` 同时存在时优先级：`iCCP` > `sRGB` > `gAMA`
7. `IDAT` 多块拼接后一次 inflate，不许逐块 inflate
8. APNG：`acTL`（帧数、循环）、`fcTL`（宽高偏移、delay_num/den、dispose_op、blend_op）、`fdAT`；首帧是否属于动画由 `IDAT` 是否被 `fcTL` 覆盖决定

**支持范围**：位深 1/2/4/8/16；色彩类型 0/2/3/4/6；Adam7 支持；APNG 支持（帧合成 dispose 0/1/2 + blend 0/1）。

**验收点**：`corpus/png/` 至少 12 个样本（8 位 RGB、8 位 RGBA、索引 4 位、灰度 1 位、16 位、Adam7、tRNS 三态各一、APNG 两帧、APNG dispose 2）。

##### 17.24.7.2 JPEG（baseline / 渐进 / 无损）

**容器**：`SOI(FFD8)` → 段循环（`APP0` JFIF、`APP1` EXIF、`APP2` ICC、`DQT`、`SOF0/1/2`、`DHT`、`DRI`、`SOS`）→ 熵编码数据 → `EOI(FFD9)`。段内长度为大端 2 字节（含长度本身）。

**必须处理的边界**：

1. `SOF0` baseline、`SOF2` 渐进；`SOF1` 扩展顺序；`SOF3` 无损（**不做**，返回 Unsupported）
2. 组件数 1（灰度）/3（YCbCr）/4（CMYK 或 YCCK，Adobe `APP14` 标记决定）
3. 子采样 `H×V`：1×1、2×1、1×2、2×2；MCU 内块顺序与填充必须正确
4. 量化表 8 位/16 位；反 ZigZag 顺序；IDCT 建议用 float 或整数精确版本，误差要能被 golden 卡住
5. Huffman：DC 差分 + AC 的 `ZRL`(0xF0) 与 `EOB`；码表来自 `DHT`，不许内置假定
6. 渐进式：`DC 首扫` → `AC 首扫` → `AC 细化`，逐次逼近 `Al/Ah`；扫描数不定，最多约 10 趟
7. `DRI` + `RSTn` 重启间隔：每 N 个 MCU 重置 DC 预测与位流对齐
8. `APP1` EXIF 的 `Orientation`（1–8）：**要不要自动旋转必须显式配置**，默认不转（与第三方工具行为一致，避免"看起来对但方向不同"）
9. Adobe `APP14` 的 `transform` 字节：0=CMYK、1=YCbCr、2=YCCK；CMYK 数据是**反相**存储

**支持范围**：baseline + 渐进（8 位）；1/3 组件；子采样 4:4:4 / 4:2:2 / 4:2:0；重启间隔。**不做**：算术编码、12 位、无损 JPEG、JPEG-LS、CMYK→RGB 的完整 CMM（只做近似公式并记 note）。

**验收点**：`corpus/jpeg/` 至少 10 个样本（4:4:4、4:2:2、4:2:0、灰度、渐进、带 restart、带 EXIF 方向 6、CMYK、缩略图含 APP1、单色极小图 1×1）。

##### 17.24.7.3 GIF

**容器**：`GIF87a`/`GIF89a`（6B）→ 逻辑屏描述符 `LSD`（w/h 各 2B LE、packed、bg index、aspect）→ 全局色表（`2^(N+1)` × 3B，存在时）→ 块序列 → `0x3B` 尾。

块类型：`0x2C` 图像描述符（left/top/w/h 各 2B LE、packed：局部色表/交错/排序/尺寸）、`0x21` 扩展（`0xF9` 图形控制：disposal/透明/延时；`0xFF` 应用扩展：`NETSCAPE2.0` 循环；`0xFE` 注释；`0x01` 明文）、`0x3B` 尾。

**必须处理的边界**：

1. LZW：最小码长 `2..8`；`clear code`、`EOI`、码长在 4095 处的增长与延迟清表；**码表重置后必须清空字典**
2. 帧合成要有**全尺寸 canvas**（LSD 尺寸），帧按 `left/top` 贴上去；不许把每帧当独立图
3. `disposal`：0=未指定（按 1 处理）、1=保留、2=恢复背景色、3=恢复前一帧；**2 和 3 必须实现**，否则残影/叠影
4. 透明索引：只在"该帧图形控制里有透明标志"时生效；透明像素不覆盖 canvas
5. 局部色表优先于全局色表；颜色数 `2^(N+1)`
6. 延时单位 1/100 秒；`delay < 2` 时多数浏览器按 10 处理，本库按**原值**返回并在 meta 里记 raw delay
7. 交错（interlace）4 趟：行序 0,8,16… / 4,12,… / 2,6,10,… / 1,3,5,…
8. 首帧小于 canvas、帧超出 canvas 边界（裁剪，不报错）

**支持范围**：87a/89a；索引 1–8 位；disposal 0–3；透明；交错；循环次数；注释块。

**验收点**：`corpus/gif/` 至少 10 个（静态、2 帧循环、透明、交错、局部色表、disposal 2、disposal 3、delay=1、256 色、2 色）。

##### 17.24.7.4 WebP

**容器**：`RIFF` + 文件大小（4B LE）+ `WEBP` + chunk 序列。chunk 头 = 4B 类型 + 4B 大小（LE，**不含头**）+ 数据 + 奇数长度补 1 字节。

关键 chunk：`VP8 `（有损关键帧，含自己的 frame tag 与分区）、`VP8L`（无损）、`VP8X`（扩展：动画/alpha/ICC/EXIF/XMP 标志 + canvas 尺寸 24 位）、`ANIM`（背景色 + 循环次数）、`ANMF`（帧 x/y/w/h（除以 2）、duration、dispose、blend）、`ICCP`、`EXIF`、`XMP `。

**必须处理的边界**：

1. **24 位小端**字段（`VP8X` 的 canvas 宽高、`ANMF` 的坐标与尺寸都是 24 位）
2. 奇数长度 chunk 后补 1 字节，不许错位
3. `VP8L`：5 种变换（predictor、color transform、color indexing、subtract green、color transform × 2）、Huffman 组、**LZ77 回溯距离**（当前实现缺失，见 §12）
4. 有损 `VP8`：帧头、分段、量化索引、token 分区、环内滤波——工作量在 2,000 行以上
5. `ANMF` 的 `dispose`（0=不处理、1=背景色）与 `blend`（0=覆盖、1=alpha 混合）
6. alpha：`VP8X` 标志 + alpha chunk（可压缩）

**支持范围**：`VP8L` 无损（含 5 种变换 + LZ77）、`VP8 ` 有损（规划）、动图（`ANIM`/`ANMF`）、ICC/EXIF/XMP 读取。

**验收点**：`corpus/webp/` 至少 8 个（自家无损、`cwebp -lossless`、`cwebp -q 80`、带 alpha、动图 2 帧、带 ICC、奇数长度 chunk、`VP8X` 带 EXIF）。

##### 17.24.7.5 BMP

**容器**：`42 4D` + 文件头（14B：size、reserved×2、像素偏移）+ DIB 头（40/108/124B：头长、w、h（负数=top-down）、planes、bpp、compression、image size、x/y ppm、clrused、clrimportant；V4/V5 追加 mask 与色空间字段）。

**必须处理的边界**：

1. bpp 1/2/4/8（索引）/16/24/32；`Compression` = 0（BI_RGB）/1（RLE8）/2（RLE4）/3（BI_BITFIELDS）
2. **行对齐 4 字节**：每行像素字节数补到 4 的倍数，补的是填充不是像素
3. `h < 0` 表示 top-down，行序反转
4. `BI_BITFIELDS`：16/32 位的 RGB 掩码自定义；V4/V5 有 alpha 掩码
5. RLE8/RLE4 的转义码：`00 00` 行结束、`00 01` 图结束、`00 02` 增量、`00 n`（n≥3）绝对模式
6. OS/2 变体头长 12B，字段顺序与尺寸不同
7. `bpp=32` 的第四字节可能全是 0（很多工具不写 alpha）：要不要当 alpha 需显式配置，默认按不透明处理

**支持范围**：头长 40/108/124；bpp 1/2/4/8/16/24/32；BI_RGB + BI_BITFIELDS + RLE4/RLE8；top-down。

**验收点**：`corpus/bmp/` 至少 8 个（24 位、32 位带 alpha、8 位索引、4 位、1 位、RLE8、top-down、宽 3 像素使行不对齐）。

##### 17.24.7.6 TGA

**容器**：**无魔数**。头 18B：id 长度、色表类型、图像类型（0/1/2/3/9/10/11）、色表起点/长度/位深、x/y 原点、宽高（2B LE）、像素位深、描述符（alpha 位数 + origin 位）。尾部可选 `TRUEVISION-XFILE` 扩展区。

**必须处理的边界**：

1. 图像类型：1（色表）、2（真彩）、3（灰度）、9/10/11 为对应 RLE 版
2. `origin` 两位：bit4 = 右到左、bit5 = 上到下；**四种组合都要正确**
3. 像素位深 8/15/16/24/32；15/16 位是 `1-5-5-1` 或带 alpha 位
4. RLE 包：首字节 bit7 = RLE 标志，低 7 位 = 重复次数-1；跨行连续
5. 色表项位深 15/16/24/32，索引位深 8/16
6. **无魔数格式的嗅探策略**：TGA 必须靠"头字段自洽性"判定（宽高非零、类型合法、位深合法、18 字节后数据量吻合），且必须在 PNM/其它弱魔数格式之后尝试

**支持范围**：类型 1/2/3/9/10/11；位深 8/15/16/24/32；四种 origin 组合。

**验收点**：`corpus/tga/` 至少 8 个（24 位未压缩、32 位、灰度、RLE 真彩、色表 8 位、RLE 色表、origin 左下、origin 右上）。

##### 17.24.7.7 PSD / PSB

**容器**：`8BPS` + 版本（1=PSD、2=PSB）+ 6B 保留 + 通道数（2B）+ 高/宽（4B，PSB 为 4B/8B）+ 位深（2B）+ 色彩模式（2B）+ 颜色模式数据 + 图像资源块 + 图层与蒙版信息 + **图像数据（合成视图）**。

**必须处理的边界**：

1. 只读**合成视图**（最后一段图像数据），不解析图层树——这是"够用"的边界，写死在支持范围里
2. 压缩：0=原始、1=RLE（**PackBits**，按扫描线逐行压缩，行字节数表在前）
3. 位深 8/16/32；32 位是 float
4. 色彩模式：0=Bitmap、1=灰度、2=索引、3=RGB、4=CMYK、7=多通道、8=双色调、9=Lab
5. 通道顺序：**planar**（先全图 R，再全图 G…）；CMYK 反相；索引模式要 `PLTE` 版资源
6. PSB 的尺寸字段是 8 字节，通道数 4 字节

**支持范围**：PSD/PSB；位深 8/16（32 位 float 记 N/A(超出预算)）；RGB/灰度/索引/CMYK 合成视图；RLE + 原始。

**验收点**：`corpus/psd/` 至少 6 个（RGB 8 位 RLE、RGB 8 位原始、灰度、索引、CMYK、16 位）。

##### 17.24.7.8 TIFF

**容器**：字节序 `II`（小端）或 `MM`（大端）+ `2A 00` + 首 IFD 偏移（4B）；IFD = 条目数（2B）+ N×12B 条目 + 下一 IFD 偏移（4B）。条目 = tag（2B）+ type（2B）+ count（4B）+ 值或偏移（4B）。值 > 4 字节时外置。

**必须处理的边界**：

1. 字节序两种；**所有多字节字段跟着字节序走**
2. tag 至少要认：`ImageWidth/Length`、`BitsPerSample`、`Compression`、`PhotometricInterpretation`、`StripOffsets`、`RowsPerStrip`、`StripByteCounts`、`PlanarConfiguration`、`Predictor`、`ColorMap`、`ExtraSamples`、`TileWidth/Length/TileOffsets`、`SamplesPerPixel`、`Orientation`
3. 压缩：1（无）、5（LZW，**含 code width 增长与 EarlyChange**）、8/32946（Deflate）、32773（PackBits）；Predictor 2（水平差分）要还原
4. 条带 vs 瓦片（tiled）；`RowsPerStrip` 决定内存用量
5. `Photometric`：0/1（白黑/黑白）、2（RGB）、3（调色板）、5（CMYK）、6（YCbCr）
6. 多页：顺着 IFD 链走，每页一帧
7. `PlanarConfiguration=2` 是分平面存储

**支持范围**：单页 + 多页；压缩 1/5/8/32773；条带 + 瓦片；RGB/灰度/调色板/CMYK；Predictor 1/2。**不做**：JPEG-in-TIFF、JBIG、传真压缩。

**验收点**：`corpus/tiff/` 至少 8 个（II/MM 各一、LZW、Deflate、PackBits、调色板、瓦片、多页 2 页、Predictor 2）。

##### 17.24.7.9 ICO / CUR

**容器**：`00 00 01 00`（ICO）或 `00 00 02 00`（CUR）+ 条目数（2B）+ 每项 16B 目录（宽/高各 1B，256 记为 0、色彩数、保留、平面数、位深、数据长度 4B、数据偏移 4B）。CUR 另加热点 x/y（各 2B）覆盖平面数与位深字段。

**必须处理的边界**：

1. 每项数据可能是内嵌 PNG（前 8 字节是 PNG 签名）或 DIB（BMP 无文件头，`BITMAPINFOHEADER` 起）
2. DIB 分支：高度是**两倍**（XOR 图 + AND 掩码），AND 掩码 1 = 透明
3. 宽高为 0 表示 256
4. 多尺寸时选哪个：默认选最大，可按请求尺寸选

**支持范围**：ICO + CUR；内嵌 PNG + DIB；1/4/8/24/32 位。

**验收点**：`corpus/ico/` 至少 5 个（32 位 DIB、内嵌 PNG、16×16、256×256、CUR 带热点）。

##### 17.24.7.10 PNM（P1–P6）/ PAM（P7）

**容器**：魔数 + 头部 token（宽、高、maxval）+ 数据。二进制版（P4/P5/P6）在最后一个头部 token 后**恰好一个空白字节**，随后即数据；ASCII 版（P1/P2/P3）数据是十进制文本。

**必须处理的边界**：

1. `#` 注释可出现在**任意头部位置**（含行中），必须扫描时跳过——这是不能用 `sscanf` 的原因
2. `maxval` 决定位深：≤255 为 8 位；>255 为 **16 位大端**；缩放不能用 `>>8`（maxval=500 时整体偏暗）
3. P4 是**每行位对齐到字节**的 1 位位图；1 = 黑（与直觉相反）
4. P1/P2/P3 的 token 之间任意空白，行结束无特殊意义
5. P6 是 RGB 交错（不是平面）

**支持范围**：P1–P6 全；PAM 的 `WIDTH/HEIGHT/DEPTH/MAXVAL/TUPLTYPE/ENDHDR` 头 + 大端 16 位数据。

**验收点**：`corpus/pnm/` 至少 10 个（P1、P2、P3、P4、P5 8 位、P5 16 位、P6 8 位、P6 16 位、含注释、maxval=500）。

##### 17.24.7.11 HDR（Radiance）

**容器**：`#?RADIANCE` 或 `#?RGBE` + 头行（`FORMAT=32-bit_rle_rgbe` 等）+ 空行 + 分辨率行（`-Y <h> +X <w>`，符号表示扫描方向）+ rgbe 数据。

**必须处理的边界**：

1. 新式 RLE：扫描线首 4 字节 `02 02 hi lo`（hi<<8|lo 为宽度，8..32767），随后 4 个通道各自 RLE
2. 老式 RLE：`1 1 1 n` 表示重复 n 次前一个像素
3. rgbe → RGB 的**曝光口径必须声明**：默认 `1.0` 曝光 + sRGB gamma 近似，不许静默切换
4. 分辨率行的方向符号决定行序（`-Y` 从上到下、`+Y` 从下到上）
5. 动态范围：值可远超 1.0，落 8 位必须 tone map（默认 Reinhard 或 clip，写死一种并记在 meta）

**支持范围**：`32-bit_rle_rgbe`；新区块 RLE 与老式 RLE；方向符号四种。

**验收点**：`corpus/hdr/` 至少 4 个（未压缩、新式 RLE、老式 RLE、含非 1.0 曝光头行）。

##### 17.24.7.12 QOI

**容器**：14B 头（`qoif` + 宽/高各 4B BE + channels(3/4) + colorspace(0/1)）+ 操作码流 + 8B 尾（7 个 `0x00` + `0x01`）。

**必须处理的边界**：

1. 六个操作码：`INDEX(0x00)`、`DIFF(0x40)`、`LUMA(0x80)`、`RUN(0xC0)`、`RGB(0xFE)`、`RGBA(0xFF)`
2. 索引表 64 项，哈希 `(r*3 + g*5 + b*7 + a*11) % 64`；索引命中后像素不更新 prev
3. `RUN` 低 6 位是重复次数-1，可跨行连续
4. `LUMA` 是绿通道差分 + 两级 dg

**支持范围**：全。

**验收点**：`corpus/qoi/` 至少 4 个（RGB、RGBA、全同色大块触发 RUN、索引命中密集）。

##### 17.24.7.13 Farbfeld

**容器**：`farbfeld`（8B）+ 宽/高各 4B BE + RGBA 各 16 位 BE。

**必须处理的边界**：16 位大端；通道顺序 RGBA（**不是** ARGB）；落 8 位要右移 8 位。

**支持范围**：全。**验收点**：2 个样本即可（它本来就是测试格式）。

##### 17.24.7.14 XBM / XPM

**容器**：XBM 是 C 源码（`#define <name>_width/_height/_bits_per_pixel` + 十六进制字节数组）；XPM 是 C 字符串数组，首行 `"<w> <h> <ncolors> <cpp>"`，随后每行 `"<chars> c <color>"`。

**必须处理的边界**：

1. XBM 位序是 **LSB 优先**（每字节最低位是最左像素），且 1 = 前景（黑）
2. XPM 的 `cpp`（每像素字符数）可以是 1–2 甚至更多；颜色值可能是 `#RRGGBB`、`None`（透明）或 X11 颜色名
3. 两者都要能容忍 C 语法噪声（注释、行续、逗号）
4. X11 颜色名表**不做全量**（700+ 名），只认 `None` 与 `#hex`，其余落黑并记 note

**支持范围**：XBM 全；XPM 的 `c` 与 `None`；颜色名 N/A(超出预算)。

**验收点**：`corpus/xbm/` 3 个（单色、含注释、宽非 8 倍数）；`corpus/xpm/` 3 个（cpp=1、cpp=2、含 None）。

##### 17.24.7.15 PCX

**容器**：首字节 `0x0A` + version + encoding(1=RLE) + bits_per_pixel + 窗口(xmin/ymin/xmax/ymax) + hdpi/vdpi + 16 色 EGA 调色板(48B) + reserved + planes + bytes_per_line + palette_info + 屏幕尺寸。末尾可选 769B 调色板（`0x0C` + 256×3B）。

**必须处理的边界**：

1. RLE：字节高 2 位为 11 时表示重复低 6 位次数 + 1（**注意 0xC0 本身也可能作为数据被转义**）
2. `planes` 可为 1（8 位索引）、3（RGB 平面）、4（32 位）
3. `bytes_per_line` 可能大于实际宽度（每行有填充）
4. 8 位索引色的调色板在**文件末尾**，不在头部

**支持范围**：1/4/8/24 位；planes 1/3/4；RLE。**验收点**：5 个（1 位、8 位索引、24 位、RLE 长游程、带末尾调色板）。

##### 17.24.7.16 Sun Raster

**容器**：magic `59 A6 6A 95`（大端）+ 宽/高/深度/数据长度/类型/映射类型/映射长度（各 4B BE）+ 可选色表 + 数据。

**必须处理的边界**：

1. `type`：1=标准（未压缩）、2=ByteEncoded（RLE，`0x80` 转义）、3=RGB（每扫描线 R+G+B 三平面）
2. `depth` 1/8/24/32；1 位是每行位对齐
3. `maptype=1` 时色表是 3 字节一组 RGB

**支持范围**：type 1/2/3；depth 1/8/24/32。**验收点**：4 个（1 位、8 位带色表、24 位 RGB 平面、RLE）。

##### 17.24.7.17 IFF / ILBM

**容器**：`FORM` + 长度（大端）+ `ILBM`/`PBM ` + chunk：`BMHD`（宽/高/x/y/nPlanes/masking/compression/pad/aspect）、`CMAP`、`CAMG`、`BODY`。

**必须处理的边界**：

1. `compression=1` 是 **ByteRun1**（PackBits 同族），逐行解压
2. **位平面**：nPlanes 个平面，每行按平面依次存，按位组装成索引
3. `masking`：0=无、1=有掩码平面、2=透明色、3=掩码+lasso
4. chunk 长度是偶数对齐（奇数补 1 字节）

**支持范围**：ILBM/PBM；nPlanes 1–8；compression 0/1；masking 0/1/2。

**验收点**：4 个（8 平面未压缩、8 平面 ByteRun1、含 mask、4 平面）。

##### 17.24.7.18 PIC（Softimage）

**容器**：头部含 magic、宽、高、像素比、fields、pad，随后 RLE 数据（按通道混合运行长度）。

**必须处理的边界**：规范文献稀少，实现必须**以样本为准**；RLE 编码是"每像素按通道交错"的私有变体，不能套 PackBits。支持范围只写 8 位 RGB/灰度；遇到无法识别的头直接 `Unsupported`，不许猜。

**验收点**：2 个真实样本（必须来自实际素材，不许人工构造，因为格式细节本身不确定）。

##### 17.24.7.19 DDS

**容器**：`44 44 53 20` + 124B 头（size、flags、高、宽、pitch、深度、mip 数、保留、像素格式、caps…）+ 可选 DX10 扩展头 + 数据。

**必须处理的边界**：

1. `fourCC`：`DXT1`/`DXT3`/`DXT5`/`ATI1`/`ATI2`/`BC7`/`DX10`（DX10 头里有 `dxgiFormat`）
2. 块压缩是 **4×4 块**：非 4 倍数尺寸要按块补齐再裁剪
3. `DXT1` 有 1 位 alpha 模式（color0 ≤ color1 时）
4. mip 链默认取 level 0

**支持范围**：DXT1/3/5 + BC7；只解 level 0。**验收点**：4 个（DXT1、DXT5、BC7、非 4 倍数尺寸）。

##### 17.24.7.20 KTX / KTX2

**容器**：KTX1 = 12B 标识 + endianness + glType/glTypeSize/glFormat/glInternalFormat/glBaseInternalFormat + 宽/高/深 + 数组/面/mip 数 + kv 字节长度 + kv + mip 数据。KTX2 = 80B 头 + level index + DFD + kv + 数据（可 supercompression）。

**必须处理的边界**：

1. KTX1 的 `glFormat` 与 `glInternalFormat` 组合决定像素排布；只支持无压缩的 `GL_RGB/GL_RGBA`（`GL_UNSIGNED_BYTE`）
2. KTX2 的 `supercompressionScheme`：0=无、1=BasisLZ、2=Zstd、3=Zlib；只做 0 与 3
3. 面/数组/立方体：只取 face 0 / layer 0

**支持范围**：KTX1 无压缩；KTX2 无压缩 + Zlib。**验收点**：3 个（KTX1 RGBA8、KTX2 无压缩、KTX2 Zstd → 记 Unsupported）。

##### 17.24.7.21 可选四格式（逐个拍板，未拍板前不做）

| 格式 | 主要代价 | 拍板口径 |
|---|---|---|
| JPEG 2000 | 小波 + EBCOT，3,000 行起 | 有人真的递 `.jp2` 才做 |
| EXR | 半浮点 + ZIP/PIZ + 多 part，2,500 行起 | 只在"渲染中间格式"有需求时做 |
| JPEG XR | 类 HD Photo，1,500 行 | 生态极窄，倾向不做 |
| HEIF | 复用 HEVC 解码（已有 `hevc_encode` 但无解码） | 与 AVIF 同族，等 AVIF 读取打通再说 |

---

#### 17.24.8 编码侧规范

编码侧已有 PNG/JPEG/GIF/WebP/AV1/HEVC 六条，问题不在"有没有"而在"能不能被别人打开"。

##### 17.24.8.1 三条硬要求

1. **产出必须可被第三方打开**：PNG 用 `pngcheck -v`、JPEG 用 `jpeginfo`/`djpeg`、GIF/WebP 用 Pillow、AVIF 用 `magick`（版本允许时）。每条通道在 `check_formats.py` 里挂一个外部校验命令，缺工具时**跳过但记 note**，不许静默通过。
2. **产出必须可回读**：`encode(x)` 后用自家 `decode` 回读，像素差在 0（无损）或 PSNR 阈值内（有损）。
3. **不许"容器合法、内容摆烂"**：WebP 现在就是这一条的反例——位流合法、像素无损，但 264,518 B 比原始 196,608 B 还大。体积也是能力的一部分。

##### 17.24.8.2 各格式编码的质量门槛

| 格式 | 参数 | 门槛 |
|---|---|---|
| PNG | 压缩级 0–9 | 与 `zlib -9` 的产物体积差 ≤ 5% |
| JPEG | 质量 1–100 | q 单调：q1 < q50 < q95 体积必须单调递增；PSNR 单调 |
| GIF | 调色板量化 + Floyd-Steinberg 可选 | 128 色量化后 ΔE 中位数 ≤ 8 |
| WebP | 无损真无损 / 有损质量 | 无损体积 ≤ 原始 RGBA；有损需 LZ77 + Huffman |
| AVIF | 质量/qp | 与 dav1d 解码逐像素对拍为 0 |

##### 17.24.8.3 已知不合格项

`src/media/image/webp_encode.cpp`（318 行）缺 LZ77 回溯匹配与 Huffman 码表优化 → 见 §12 修法。

---

#### 17.24.9 动画与时序（解码侧的统一表示）

##### 17.24.9.1 数据结构

```cpp
struct Frame {
    Bitmap image;            // 已合成到 canvas 尺寸的整帧
    std::uint32_t delay_ms;  // 毫秒；原始 delay 另存 raw_delay + raw_delay_unit
    std::uint16_t dispose;   // 本帧处理方式（原值）
    std::uint16_t blend;     // 与前一帧的混合方式（原值）
};
struct Animation { std::vector<Frame> frames; std::uint32_t loop_count; };
```

**纪律**：解码器输出的是**已合成**的整帧，不是"帧片段 + 贴图指令"。贴图逻辑只有一处（§9.2），不许每个格式各写一份。

##### 17.24.9.2 合成器（唯一实现）

```text
canvas = 全尺寸，初值 = 背景色（GIF 用 LSD 的 bg index；WebP 用 ANIM 的 bgcolor；APNG 用全透明）
for each frame:
    1. 按上一帧的 dispose 处理 canvas（保留 / 填背景 / 还原快照）
    2. 把本帧像素按 blend 贴上（覆盖 / alpha 混合）
    3. 深拷贝 canvas → Frame.image
    4. 记录快照供 dispose=3 使用
```

##### 17.24.9.3 终端侧播放

- 每帧一次完整重绘（`CellBuffer` 差分交给 render 层，不在这里做半帧优化）
- 光标归位用 `\x1b[H`（整屏）或 `\x1b[{row};{col}H`（区域），**不许逐行移动**
- 延时读取：`delay_ms == 0` 时按 100 ms 跑（与浏览器一致），并在 meta 记原始值

---

#### 17.24.10 色彩管理与元数据

##### 17.24.10.1 色彩（只做到"近似正确"，写死在支持范围里）

1. 有 `iCCP`/`ICCP`/`ICC` 时读入 profile，**只做 sRGB 假设**：识别到 profile 的 `wtpt`/`rXYZ`/`gXYZ`/`bXYZ` 就直接用完事，其他 profile 记 note "已按 sRGB 近似"
2. 无 profile 时按格式默认（JPEG 默认 sRGB；PNG 无标记默认 sRGB；TIFF 无标记按 `Photometric` 推）
3. CMYK 转 RGB 用成熟近似公式，白点取 D50→D65 的 Bradford 适配；**必须在 meta 里记 `color_note`**
4. 不实现完整 CMM，渲染意图、黑点补偿、设备链接一律不做

##### 17.24.10.2 元数据出口

```cpp
struct ImageMeta {
    std::string format;            // "png" / "gif" / ...
    std::uint32_t width, height;
    std::uint8_t  bit_depth;
    std::string   color_model;     // "rgba8" / "indexed8" / "cmyk8" / "gray16"
    bool          has_alpha;
    std::vector<std::string> comments;   // tEXt / GIF 注释
    std::optional<std::array<std::uint8_t,4>> exif_orientation; // 原值
    std::optional<std::string> icc_name;
    std::string   color_note;      // 近似说明，供上层决定要不要警告
};
```

**纪律**：元数据只读不改；写回（PNG tEXt、JPEG APP1）属于编码侧可选能力，记 B6 的 ✅ 只要求"能读"。

---

#### 17.24.11 验收与门禁

##### 17.24.11.1 语料库布局

```text
corpus/
  png/   12 个   jpeg/ 10 个   gif/ 10 个   webp/ 8 个   bmp/ 8 个   tga/ 8 个
  psd/    6 个   tiff/  8 个   ico/  5 个   pnm/ 10 个   hdr/ 4 个   qoi/ 4 个
  ff/     2 个   xbm/   3 个   xpm/  3 个   pcx/  5 个   ras/ 4 个   iff/ 4 个
  pic/    2 个   dds/   4 个   ktx/  3 个   （可选格式各自 2–3 个）
golden/
  同名 .rgba（RGBA8 裸流：w,h 各 4B LE + 像素）或 .meta.json
```

规则：

1. 每个样本 ≤ 256×256，总体积 ≤ 20 MB，随仓库走（不走 LFS）
2. 语料来源必须记账：自生成（脚本）/ 公开素材（写来源与许可证）/ 用户素材（不入库）
3. **不许入库"没有 golden 的样本"**——样本与 golden 同提交

##### 17.24.11.2 golden 的生成与更新

- 生成：`tools/gen_golden.py <format>` 调本库解码 → 写 `.rgba`；首次生成需**人工目视确认**（缩略图 30 秒内能看出对错）
- 更新：`--update` 必须成对更新语料 hash，并在 commit message 里写"为什么 golden 该变"
- 交叉验证：无损格式额外用第三方工具（ImageMagick/Pillow）解同一文件，逐像素比对，两份必须一致

##### 17.24.11.3 `tools/check_formats.py`

见 §5.4 四条检查；输出那行 `formats=/cells=/ok=/na=/missing=/fail=`。

##### 17.24.11.4 接进既有门禁

1. 进 `check_all`（现有全量检查链），与分层/命名/golden 检查同层
2. 进 CI 的 `ci` job（快，只跑补齐+符号检查）与 `nightly` job（跑全量解码 + 外部工具交叉验证）
3. `capdesc stats` 读 `check_formats.py` 的 JSON 输出，不自己算

##### 17.24.11.5 测试预算

| 层 | 内容 | 断言量级 |
|---|---|---|
| 单测 | 每个解压器（Deflate/LZW/PackBits/ByteRun1）独立往返 | 各 20–40 |
| 格式测 | 每格式 × 语料 × golden 逐像素 | 每样本 1 断言 + 抽样 64 点 |
| 负测 | 截断、错魔数、超限尺寸、坏 RLE | 每格式 5–8 |
| 端到端 | 文件 → Bitmap → CellBuffer 全链 | 每格式 2 |

---

#### 17.24.12 缺陷修复清单（与本文强相关，按硬度排序）

| # | 缺陷 | 位置 | 修法 | 成本 |
|---|---|---|---|---|
| M-1 | WebP 编码无压缩收益 | `webp_encode.cpp` | 加 LZ77 回溯匹配（哈希链 + 窗口 2^20）+ Huffman 码表按频率构造 + 变换（predictor/subtract-green） | 300–450 行 |
| M-2 | JPEG 解码缺失且 stb 默认关 | `decoder.cpp` + `FindTermchartDeps.cmake` | 写原生 `jpeg_decode.cpp`；stb 只作 fallback；`has_decoder` 反映真实能力 | 1,600–2,200 行 |
| M-3 | GIF 只解首帧 | `decoder.cpp:decode_stb` | 写原生 `gif_decode.cpp`（LZW + 合成器），或先换 `stbi_load_gif_from_memory` 作过渡（几十行，但仍是外部依赖） | 400–550 行 |
| M-4 | WebP 解码只认自家流 | `webp_decode.cpp` | 补变换 + LZ77 距离解码；有损 VP8 另立 | 300–450 / 2,000+ |
| M-5 | AVIF/MP4 只写不读 | `media.cpp` | 读 AVIF 需 AV1 解码器，与视频侧共享 | 视视频侧 |
| M-6 | 无 `has_decoder` 如实查询 | `media.cpp` | 按注册表 + 编译期能力生成 | 50 行 |

---

#### 17.24.13 实施顺序与工作量

##### 17.24.13.1 顺序（判据：先有真实调用链）

| 批 | 格式 | 理由 |
|---|---|---|
| P0 | GIF 解码、JPEG 解码 | 终端用户最常遇到的两种；也直接支撑"内置图源"叙事 |
| P1 | WebP 编码优化、BMP 编码、TGA 解码 | 补全双向；TGA 是 3D/老工具必经 |
| P2 | PSD、TIFF、ICO、PNM/PAM | 扫描件与图标；PNM 顺便当测试语料生成器 |
| P3 | HDR、QOI、Farbfeld、PCX | 便宜且能反哺测试 |
| P4 | XBM/XPM、Sun Raster、ILBM、PIC | 冷门但便宜，补齐"只要还有一个用户" |
| P5 | DDS、KTX/KTX2 | 块压缩，与后处理轴有交集 |
| P6 | 可选四格式 | 逐个拍板 |

**每批的具体条目见 §17.24.16**：139 条，编号 M-001…M-139，一条一动作、一条一落点、一条一验收语料。

##### 17.24.13.2 工作量（行数，含注释与错误分支）

| 项 | 行数 |
|---|---|
| 通用解压器（Deflate / LZW / PackBits / ByteRun1 / Huffman） | 500–700 |
| 通用框架（嗅探、limits、meta、合成器、错误码） | 400–600 |
| PNG 补全（Adam7 / 16 位 / tRNS 若缺） | 0–150 |
| JPEG 解码 | 1,600–2,200 |
| GIF 解码 | 400–550 |
| WebP 补全 + 优化 | 600–900 |
| BMP 编码 + TGA | 450–550 |
| PSD + TIFF | 1,350–1,900 |
| ICO + PNM/PAM | 400–520 |
| HDR + QOI + Farbfeld + PCX | 700–900 |
| XBM/XPM + Sun Raster + ILBM + PIC | 850–1,070 |
| DDS + KTX/KTX2 | 750–970 |
| **实现小计** | **8,000–11,000** |
| 语料采集 + golden 生成 + `check_formats.py` | 2,000–3,000 |
| **合计** | **10,000–14,000** |

对外口径用「**约 1.2 万行量级**」，精确数字由 `capdesc` 实测后填，人工不写。

> 差异说明：先前口头估过"12,000–16,000 行"，那版**含可选四格式**；本文的 10,000–14,000 只算主线 29 个。可选四格式（JP2/EXR/JXR/HEIF）另计 6,000 行起，不进这个数。

##### 17.24.13.3 日历估算

按实测吞吐（一层 30–40 分钟、稳态 4–6 层/天）：M 轴约 **18–26 个可判定单元**，即 **4–6 个工作日**（不含可选四格式）。

---

#### 17.24.14 防雷（R-M1 … R-M14，每条都是踩过的坑）

| 编号 | 坑 | 防法 |
|---|---|---|
| R-M1 | TGA/PNM 无强魔数，嗅探误判 | 嗅探顺序固定：强魔数优先，TGA 靠头字段自洽性且放最后 |
| R-M2 | 16 位样本右移 8 位当 8 位用 | 统一 `>>8` 前先按 maxval 归一；golden 必须含 16 位样本 |
| R-M3 | CMYK 按 RGB 硬解 | 必须反相 + 公式转换，meta 记 note |
| R-M4 | BMP 行不对齐 | 每行字节数 `((w*bpp+31)/32)*4`，测试用宽 3 像素样本 |
| R-M5 | bottom-up 忘记翻行 | 头里 h<0 或 TGA origin 位，必须翻 |
| R-M6 | 索引透明三种语义混用 | PNG tRNS / GIF 透明索引 / ICO AND mask 各自独立实现，不共用 |
| R-M7 | disposal 2/3 没实现导致残影 | 合成器统一处理，跨格式复用 |
| R-M8 | 渐进式 JPEG 只解首扫 | 逐次逼近，golden 用渐进样本 |
| R-M9 | RLE 转义字符本身被吞 | PCX `0xC0`、Sun Raster `0x80`、PackBits `0x80` 都要能当数据 |
| R-M10 | TIFF LZW 的 EarlyChange 差 1 | 两个开关都要测，样本各一 |
| R-M11 | WebP 24 位字段 + 奇数 padding 错位 | 单元测试用奇数长度 chunk |
| R-M12 | "只解首帧"当成功上报 | 多帧格式必须走 `decode_frames`，`decode_image` 返回首帧时 meta 标 `truncated_animation=true` |
| R-M13 | 解压炸弹打爆内存 | §6.4 上限统一在 `limits.hpp` |
| R-M14 | stb 开关让"支持"变假 | `has_decoder` 不许受 `#ifdef` 影响 |

---

#### 17.24.15 待定（需拍板，不拍板不动手）

| # | 问题 | 影响 |
|---|---|---|
| Q1 | 可选四格式（JP2/EXR/JXR/HEIF）做不做 | 影响总量 ±6,000 行 |
| Q2 | 现有 `png.cpp` 已覆盖哪几项（Adam7？16 位？tRNS 三态？） | 需实测后才知道 P0 里 PNG 是 0 还是 150 行 |
| Q3 | JPEG 是否按 EXIF Orientation 自动旋转 | 默认不转，需确认是否符合预期 |
| Q4 | WebP 有损 VP8 解码做不做（2,000+ 行） | 不做则外部有损 WebP 一律 Unsupported |
| Q5 | 语料入库策略（自生成 vs 公开素材 + 许可证） | 影响仓库体积与 NOTICE |
| Q6 | M 轴在 `v0.5` 里的挂载位置（§17.24 新节 / §21 预算表增行） | 影响那份文档的目录 |

---

#### 17.24.16 实现清单（139 条，逐格可勾选）

> 本节把附录 B 里 **139 个 `✅` 格**一格一条拆成可实现项。**35 个 `N/A` 格不列**——它们不进实现清单，只在附录 B 留着理由。
>
> **验收口径**：每条都挂"验收语料"，语料 + golden 同提交才算关；没 golden 的条不算关。`tools/check_formats.py` 反查"清单条数 vs 表里 ✅ 数"，必须都是 139，对不上即红灯。
>
> **批号沿用 §17.24.13.1**：P0 16 条 / P1 16 条 / P2 36 条 / P3 36 条 / P4 21 条 / P5 14 条。P0 先做，因为终端用户最常撞上的两个格式（GIF、JPEG）现在都解不了。

##### 17.24.16.1 P0：基线修正 + 最高频两种（16 条：M-001 … M-016）

| 编号 | 格式 | 位 | 实现内容 | 落点 | 验收语料 |
|---|---|---|---|---|---|
| M-001 | PNG | B1 | 核对现 `png.cpp` 覆盖 8 位 RGB/RGBA 双向，缺口先记出来再补 | `src/media/image/png.cpp::decode_png`（沿用现符号） | `corpus/png/rgb8.png`、`rgba8.png` |
| M-002 | PNG | B2 | 核对 `png_encode.cpp` 产出能被 `pngcheck -v` 全通过 | `png_encode.cpp::encode_png` | 外部 `pngcheck` 校验 + 自家回读 PSNR=inf |
| M-003 | PNG | B3 | 1/2/4/8/16 六档位深全通；16 位按大端读、右移 8 位落 RGBA8 | `png.cpp` 位深分支 | `gray1.png`、`idx4.png`、`rgb16.png`、`rgba16.png` |
| M-004 | PNG | B4 | 索引 `PLTE`→sRGB；`tRNS` 三态（索引 / 灰度键 / RGB 键）分别实现；`iCCP`>`sRGB`>`gAMA` 优先级 | `png.cpp` 色彩分支 | `trns-index.png`、`trns-gray-key.png`、`trns-rgb-key.png`、`icc.png` |
| M-005 | PNG | B6 | 解析 `tEXt/zTXt/iTXt/eXIf/pHYs` 进 `ImageMeta` | `png.cpp` → `ImageMeta` | `text.png`（含 tEXt + pHYs） |
| M-006 | GIF | B1 | 新写解码：块解析（LSD/全局色表/0x2C/0x21扩展/0x3B）+ LZW + 帧合成 | 新建 `src/media/image/gif_decode.cpp::decode_gif` | `static.gif`、`anim2.gif` |
| M-007 | GIF | B2 | 核对 `gif_encode.cpp` 写出的 disposal / delay / 全局色表能被 Pillow 正确回放 | `gif_encode.cpp::encode_gif` | Pillow 打开 + 帧数与 delay 比对 |
| M-008 | GIF | B3 | 1–8 位索引全通；局部色表覆盖全局色表 | `gif_decode.cpp` | `local-palette.gif`、`idx2.gif` |
| M-009 | GIF | B4 | 透明索引只在有透明标志的帧生效；背景索引参与 canvas 初值；调色板→sRGB | `gif_decode.cpp` 合成器 | `transparent.gif`、`bg-index.gif` |
| M-010 | GIF | B5 | disposal 0/1/2/3 全实现 + delay(1/100s) + `NETSCAPE2.0` 循环次数 | `gif_decode.cpp` + §17.24.9.2 合成器 | `disposal2.gif`、`disposal3.gif`、`delay1.gif` |
| M-011 | GIF | B6 | `0xFE` 注释块收入 `meta.comments`；明文扩展跳过不报错 | `gif_decode.cpp` | `comment.gif` |
| M-012 | JPEG | B1 | 新写解码：段解析 + Huffman + 反量化 + 反 ZigZag + IDCT + 子采样上采样（baseline 先通） | 新建 `src/media/image/jpeg_decode.cpp::decode_jpeg` | `base-444.jpg`、`base-420.jpg`、`gray.jpg` |
| M-013 | JPEG | B2 | 核对 `jpeg_encode.cpp`：质量 q1<q50<q95 体积严格递增、PSNR 单调 | `jpeg_encode.cpp` | 外部 `djpeg` 打开 + 三点体积/PSNR 断言 |
| M-014 | JPEG | B3 | 8 位 + 子采样 4:4:4 / 4:2:2 / 4:2:0 + 4 通道（CMYK）；MCU 块序与填充正确 | `jpeg_decode.cpp` | `422.jpg`、`cmyk.jpg`、`1x1.jpg` |
| M-015 | JPEG | B4 | YCbCr→RGB；Adobe `APP14` 的 `transform` 决定 CMYK/YCCK；CMYK 反相 | `jpeg_decode.cpp` 色彩分支 | `cmyk.jpg`、`ycck.jpg` |
| M-016 | JPEG | B6 | `APP1` EXIF 取 `Orientation` 原值存 meta（默认不旋转）；`APP2` ICC；`APP0` JFIF 密度 | `jpeg_decode.cpp` → `ImageMeta` | `exif-orient6.jpg`、`icc.jpg` |

##### 17.24.16.2 P1：双向补齐（16 条：M-017 … M-032）

| 编号 | 格式 | 位 | 实现内容 | 落点 | 验收语料 |
|---|---|---|---|---|---|
| M-017 | WebP | B1 | `webp_decode.cpp` 补 4 种变换（predictor / color / color-indexing / subtract-green）的**逆运算** | `webp_decode.cpp` | `cwebp-lossless.webp`、`cwebp-q80.webp` |
| M-018 | WebP | B2 | `webp_encode.cpp` 加 LZ77 回溯匹配（哈希链 + 2^20 窗口）+ Huffman 码表按频率构造 + predictor，把体积压到 ≤ 原始 RGBA | `webp_encode.cpp` | 256×256 产物 ≤ 196,608 B |
| M-019 | WebP | B3 | 8 位主路径 + alpha 子流（可压缩）解码 | `webp_decode.cpp` | `alpha.webp` |
| M-020 | WebP | B4 | VP8L 色彩变换逆运算后落到 RGBA（注意通道顺序与 24 位字段对齐） | `webp_decode.cpp` | `cwebp-lossless.webp` 与源逐像素 0 差 |
| M-021 | WebP | B5 | `ANIM`（背景色/循环）+ `ANMF`（24 位坐标尺寸 ×0.5、duration、dispose、blend） | `webp_decode.cpp::decode_frames` | `anim2.webp`、`anim-dispose.webp` |
| M-022 | WebP | B6 | `ICCP` / `EXIF` / `XMP ` chunk 读取进 `ImageMeta` | `webp_decode.cpp` | `icc.webp`、`exif.webp` |
| M-023 | BMP | B1 | `bmp.cpp` 覆盖 bpp 1/2/4/8/16/24/32 全档解码 | `src/media/image/bmp.cpp::decode_bmp` | `rgb24.bmp`、`rgba32.bmp`、`idx8.bmp`、`idx4.bmp`、`mono1.bmp` |
| M-024 | BMP | B2 | 新写编码：24/32 位 + 可选 top-down（负 h） | 新建 `bmp_encode.cpp::encode_bmp` | 外部 `magick` 打开 + 自家回读 PSNR=inf |
| M-025 | BMP | B3 | `BI_BITFIELDS` 自定义掩码 + RLE4/RLE8 的转义码（行结束/图结束/增量/绝对模式） | `bmp.cpp` | `bitfields16.bmp`、`rle8.bmp`、`rle4.bmp` |
| M-026 | BMP | B4 | 调色板→sRGB；`bpp=32` 的第四字节默认按不透明处理（可配置） | `bmp.cpp` | `rgba32.bmp`、`bgra32-zeroalpha.bmp` |
| M-027 | BMP | B6 | V4/V5 头的色空间字段与 `clrused` 读取 | `bmp.cpp` → `ImageMeta` | `v5.bmp` |
| M-028 | TGA | B1 | 新写解码：类型 1/2/3/9/10/11；**无魔数靠头字段自洽性嗅探且排在最后** | 新建 `tga_decode.cpp::decode_tga` | `rgb24.tga`、`gray.tga`、`rle-truecolor.tga` |
| M-029 | TGA | B2 | 新写编码：类型 2（未压缩）与 10（RLE） | 新建 `tga_encode.cpp` | 外部 `magick` 打开 + 自家回读 |
| M-030 | TGA | B3 | 位深 8/15/16/24/32；四种 origin（左下/左上/右下/右上）全通 | `tga_decode.cpp` | `origin-{tl,tr,bl,br}.tga` |
| M-031 | TGA | B4 | 色表项位深 15/16/24/32 + 索引位深 8/16 | `tga_decode.cpp` | `pal8.tga`、`rle-pal.tga` |
| M-032 | TGA | B6 | 尾部 `TRUEVISION-XFILE` 扩展区（作者/时间戳/软件名）读取 | `tga_decode.cpp` → `ImageMeta` | `ext-area.tga` |

##### 17.24.16.3 P2：文档/扫描件/图标（36 条：M-033 … M-068）

| 编号 | 格式 | 位 | 实现内容 | 落点 | 验收语料 |
|---|---|---|---|---|---|
| M-033 | PSD | B1 | 新写解码：只读**合成视图**（最后一段图像数据）+ PackBits 逐行解压 | 新建 `psd_decode.cpp::decode_psd` | `rgb8-rle.psd`、`rgb8-raw.psd` |
| M-034 | PSD | B3 | 位深 8/16；planar 通道顺序（先全图 R 再 G） | `psd_decode.cpp` | `rgb16.psd` |
| M-035 | PSD | B4 | RGB / 灰度 / 索引（PLTE 版资源）/ CMYK（反相） | `psd_decode.cpp` | `gray.psd`、`indexed.psd`、`cmyk.psd` |
| M-036 | PSD | B6 | 图像资源块里的分辨率、版权、color mode 数据读取 | `psd_decode.cpp` → `ImageMeta` | `res-info.psd` |
| M-037 | PSB | B1 | PSB 大文件分支：8 字节尺寸字段 + 4 字节通道数 | `psd_decode.cpp`（按版本分支） | `big.psb` |
| M-038 | PSB | B3 | 同上 8/16 位深 | `psd_decode.cpp` | `16bit.psb` |
| M-039 | PSB | B4 | 同 PSD 四种色彩模式 | `psd_decode.cpp` | `cmyk.psb` |
| M-040 | PSB | B6 | 同 PSD 资源块 | `psd_decode.cpp` | `res-info.psb` |
| M-041 | TIFF | B1 | 新写解码：IFD 遍历（II/MM 双字节序）+ 条目 type/count 解析 | 新建 `tiff_decode.cpp::decode_tiff` | `le-strip.tif`、`be-strip.tif` |
| M-042 | TIFF | B2 | 新写编码：单页未压缩（tag 最小集 + 条带） | 新建 `tiff_encode.cpp` | 外部 `magick` 打开 + 自家回读 |
| M-043 | TIFF | B3 | `BitsPerSample` 1/2/4/8/16 + `Predictor` 2（水平差分还原） | `tiff_decode.cpp` | `bilevel.tif`、`pred2.tif`、`gray16.tif` |
| M-044 | TIFF | B4 | `Photometric` 0/1/2/3/5/6 六种映射（含 CMYK、YCbCr） | `tiff_decode.cpp` | `photometric-minwhite.tif`、`palette.tif`、`cmyk.tif` |
| M-045 | TIFF | B5 | 多页：顺 IFD 链每页一帧，走 `decode_frames` | `tiff_decode.cpp::decode_frames` | `multipage2.tif` |
| M-046 | TIFF | B6 | EXIF / XMP / ICC + `Orientation` 读取；压缩法 1/5/8/32773 各留一条 note | `tiff_decode.cpp` → `ImageMeta` | `exif.tif`、`lzw.tif`、`deflate.tif`、`packbits.tif` |
| M-047 | ICO | B1 | 新写解码：目录 16B × N + 每项内嵌 PNG 或 DIB 双分支 | 新建 `ico_decode.cpp::decode_ico` | `dib32.ico`、`embed-png.ico` |
| M-048 | ICO | B2 | 新写编码：多尺寸写出（目录 + PNG 内嵌优先） | 新建 `ico_encode.cpp` | 外部 `magick` 打开 + Windows 资源视图可读 |
| M-049 | ICO | B3 | 1/4/8/24/32 位 + DIB 分支的 AND 掩码（高度是两倍） | `ico_decode.cpp` | `idx8.ico`、`mono1.ico` |
| M-050 | ICO | B4 | 调色板→sRGB；AND 掩码 1 = 透明（与 GIF 透明语义分开实现） | `ico_decode.cpp` | `and-mask.ico` |
| M-051 | ICO | B5 | 多尺寸选最优：默认最大，支持按请求尺寸挑 | `ico_decode.cpp` | `multi-size.ico`（16/32/48/256 四档） |
| M-052 | PBM | B1 | P1（ASCII）+ P4（二进制，每行位对齐到字节）解码；1 = 黑 | 新建 `pnm_decode.cpp::decode_pnm` | `p1.pbm`、`p4.pbm` |
| M-053 | PBM | B2 | P1/P4 写出 | `pnm_encode.cpp` | 外部 `pnmtopng` 打开 + 自家回读 |
| M-054 | PBM | B3 | 1 位 + 行位对齐（宽非 8 倍数不越界） | `pnm_decode.cpp` | `width3.pbm` |
| M-055 | PBM | B4 | 二值 → 黑白灰阶映射 | `pnm_decode.cpp` | `p4.pbm` |
| M-056 | PGM | B1 | P2（ASCII）+ P5（二进制）解码 | `pnm_decode.cpp` | `p2.pgm`、`p5-8.pgm` |
| M-057 | PGM | B2 | P2/P5 写出 | `pnm_encode.cpp` | `pgmtopng` 打开 + 自家回读 |
| M-058 | PGM | B3 | maxval ≤255 为 8 位、>255 为 16 位大端；按 maxval 归一（不许直接 >>8） | `pnm_decode.cpp` | `p5-16.pgm`、`maxval500.pgm` |
| M-059 | PGM | B4 | 灰度 → RGBA 三通道同值 | `pnm_decode.cpp` | `p5-8.pgm` |
| M-060 | PPM | B1 | P3（ASCII）+ P6（二进制，RGB 交错非平面）解码 | `pnm_decode.cpp` | `p3.ppm`、`p6-8.ppm` |
| M-061 | PPM | B2 | P3/P6 写出 | `pnm_encode.cpp` | 外部 `pnmtopng` 打开 + 自家回读 |
| M-062 | PPM | B3 | 8/16 位（16 位大端） | `pnm_decode.cpp` | `p6-16.ppm` |
| M-063 | PPM | B4 | RGB → RGBA（alpha 全 255） | `pnm_decode.cpp` | `p6-8.ppm` |
| M-064 | PAM | B1 | P7 头（`WIDTH/HEIGHT/DEPTH/MAXVAL/TUPLTYPE/ENDHDR`）+ 大端 16 位数据 | `pnm_decode.cpp` | `rgba8.pam`、`gray16.pam` |
| M-065 | PAM | B2 | P7 写出（DEPTH 3 或 4） | `pnm_encode.cpp` | 外部 `pamtopng` 打开 + 自家回读 |
| M-066 | PAM | B3 | 8/16 位 + DEPTH 1..4 任意通道数 | `pnm_decode.cpp` | `depth2.pam`、`gray16.pam` |
| M-067 | PAM | B4 | `TUPLTYPE` 决定通道语义（BLACKANDWHITE / GRAYSCALE_ALPHA / RGB_ALPHA） | `pnm_decode.cpp` | `rgba8.pam`、`ga8.pam` |
| M-068 | PAM | B6 | `TUPLTYPE` 与 `MAXVAL` 存进 `ImageMeta`（PNM 唯一有元数据的成员） | `pnm_decode.cpp` → `ImageMeta` | `rgba8.pam` |

##### 17.24.16.4 P3：动图与便宜格式（36 条：M-069 … M-104）

| 编号 | 格式 | 位 | 实现内容 | 落点 | 验收语料 |
|---|---|---|---|---|---|
| M-069 | APNG | B1 | `acTL` / `fcTL` / `fdAT` 解析；首帧是否属动画由 `IDAT` 是否被 `fcTL` 覆盖决定 | `png.cpp::decode_frames` | `apng-2frame.png` |
| M-070 | APNG | B2 | 编码：按帧切 `fdAT` + `acTL/fcTL` 写出，delay_num/den 可控 | `png_encode.cpp` | Pillow 能读出 2 帧 + 循环次数 |
| M-071 | APNG | B3 | 8/16 位（帧内位深必须与 `IHDR` 一致或显式降级） | `png.cpp` | `apng-16bit.png` |
| M-072 | APNG | B4 | 帧的色彩类型可与默认图不同：索引帧用局部 `PLTE` | `png.cpp` | `apng-indexed.png` |
| M-073 | APNG | B5 | `dispose_op` 0/1/2 + `blend_op` 0/1 + `delay_num/den` + 循环次数 | `png.cpp` + §17.24.9.2 合成器 | `apng-dispose2.png`、`apng-blend.png` |
| M-074 | APNG | B6 | `tEXt`/`eXIf` 在 APNG 里的位置规则（帧级 vs 文件级） | `png.cpp` → `ImageMeta` | `apng-text.png` |
| M-075 | AVIF | B1 | box 树解析（`ftyp`/`meta`/`mdat`）+ 调 AV1 解码拿帧 | 新建 `avif_decode.cpp`，AV1 走视频侧 | `still.avif`、`alpha.avif` |
| M-076 | AVIF | B2 | 核对现有封装：`hdlr`/`pitm`/`iloc`/`iinf`/`iprp{ipco{ispe,pixi,av1C,colr},ipma}`/`mdat` | `media.cpp` 封装路径 | `magick` 能解 + 自家回读 PSNR |
| M-077 | AVIF | B3 | 8/10 位（10 位落 RGBA8 要按位深缩放，不许直接截断） | `avif_decode.cpp` | `10bit.avif` |
| M-078 | AVIF | B4 | `colr` 的 nclx（原色/传输/矩阵）+ ICC item | `avif_decode.cpp` | `nclx-bt709.avif`、`icc.avif` |
| M-079 | AVIF | B5 | 序列：`moov`/track/sample 表多帧 + 帧时长 | `avif_decode.cpp::decode_frames` | `anim.avif`（2 帧） |
| M-080 | AVIF | B6 | `Exif` / `ICC` item 读取 | `avif_decode.cpp` → `ImageMeta` | `exif.avif` |
| M-081 | CUR | B1 | 目录解析 + 热点字段（覆盖 `planes`/`bpp` 两个位置） | `ico_decode.cpp`（按类型分支） | `cursor.cur` |
| M-082 | CUR | B2 | CUR 写出（含热点 x/y） | `ico_encode.cpp` | Windows 光标可加载 |
| M-083 | CUR | B3 | 1/4/8/24/32 位（同 ICO 但 DIB 分支） | `ico_decode.cpp` | `cursor32.cur` |
| M-084 | CUR | B4 | 调色板 + AND 掩码透明 | `ico_decode.cpp` | `cursor-mask.cur` |
| M-085 | CUR | B5 | 多尺寸选择 | `ico_decode.cpp` | `cursor-multi.cur` |
| M-086 | CUR | B6 | 热点坐标进 `ImageMeta`（ICO/CUR 唯一差异点） | `ico_decode.cpp` | `cursor.cur` |
| M-087 | HDR | B1 | 头行 + 分辨率符号（`-Y/+Y`、`-X/+X`）+ rgbe 数据 | 新建 `hdr_decode.cpp` | `uncompressed.hdr`、`rle.hdr` |
| M-088 | HDR | B2 | 写出 `32-bit_rle_rgbe`（新式 RLE） | `hdr_encode.cpp` | `magick` 打开 + 自家回读 |
| M-089 | HDR | B3 | 32 位浮点（rgbe 共享指数展开为 float） | `hdr_decode.cpp` | `uncompressed.hdr` |
| M-090 | HDR | B4 | rgbe→RGB + tone map 口径写死一种（默认 Reinhard），`EXPOSURE` 头行参与 | `hdr_decode.cpp` | `exp2.hdr`（EXPOSURE 2.0） |
| M-091 | HDR | B6 | `EXPOSURE`/`GAMMA`/`PRIMARIES`/`FORMAT` 头行进 meta | `hdr_decode.cpp` | `meta.hdr` |
| M-092 | QOI | B1 | 6 个操作码（`INDEX/DIFF/LUMA/RUN/RGB/RGBA`）+ 尾 8 字节校验 | 新建 `qoi_decode.cpp` | `rgb.qoi`、`rgba.qoi` |
| M-093 | QOI | B2 | 编码：索引表 + RUN 合并（连续同色至少合并） | `qoi_encode.cpp` | `magick` 打开 + 回读 0 差 |
| M-094 | QOI | B3 | 8 位 + `channels` 3/4 | `qoi_decode.cpp` | `rgb.qoi` |
| M-095 | QOI | B4 | 索引表哈希 `(r*3+g*5+b*7+a*11)%64`；`colorspace` 字节进 meta | `qoi_decode.cpp` | `run-heavy.qoi` |
| M-096 | Farbfeld | B1 | 解码：8B 标识 + 宽高 + RGBA 16 位 | 新建 `farbfeld.cpp` | `basic.ff` |
| M-097 | Farbfeld | B2 | 写出 | `farbfeld.cpp` | `magick` 打开 + 回读 0 差 |
| M-098 | Farbfeld | B3 | 16 位大端 | `farbfeld.cpp` | `basic.ff` |
| M-099 | Farbfeld | B4 | 通道顺序 RGBA（不是 ARGB），右移 8 位落 8 位 | `farbfeld.cpp` | `basic.ff` |
| M-100 | PCX | B1 | 解码：RLE（`0xC0` 以上转义）+ planes 1/3/4 + 末尾 769B 调色板 | 新建 `pcx_decode.cpp` | `idx8.pcx`、`rgb24.pcx` |
| M-101 | PCX | B2 | 编码（8 位索引 + 末尾调色板） | `pcx_encode.cpp` | `magick` 打开 + 回读 |
| M-102 | PCX | B3 | 1/4/8/24 位；`bytes_per_line` 填充要跳 | `pcx_decode.cpp` | `mono1.pcx`、`pad.pcx` |
| M-103 | PCX | B4 | EGA 16 色头内调色板 / 256 色末尾调色板 | `pcx_decode.cpp` | `ega16.pcx` |
| M-104 | PCX | B6 | 调色板来源（头内 vs 末尾）与 `palette_info` 进 meta | `pcx_decode.cpp` | `ega16.pcx` |

##### 17.24.16.5 P4：冷门但有用户（21 条：M-105 … M-125）

| 编号 | 格式 | 位 | 实现内容 | 落点 | 验收语料 |
|---|---|---|---|---|---|
| M-105 | XBM | B1 | 解码：C 源码噪声容忍 + 十六进制数组 | 新建 `xbm.cpp` | `basic.xbm`、`comment.xbm` |
| M-106 | XBM | B2 | 写出（对齐到字节、按位打包） | `xbm.cpp` | 编译器能编过 + 自家回读 |
| M-107 | XBM | B3 | 1 位 + **LSB 优先**位序 | `xbm.cpp` | `width3.xbm` |
| M-108 | XBM | B4 | 1 = 前景黑 | `xbm.cpp` | `basic.xbm` |
| M-109 | XPM | B1 | 解码：首行 `w h ncolors cpp` + 颜色行 `chars c color` | 新建 `xpm.cpp` | `cpp1.xpm`、`cpp2.xpm` |
| M-110 | XPM | B2 | 写出 | `xpm.cpp` | 编译器能编过 + 自家回读 |
| M-111 | XPM | B3 | 索引（`cpp` 决定字符宽度，不是固定 1） | `xpm.cpp` | `cpp2.xpm` |
| M-112 | XPM | B4 | `None` → 透明；`#hex` 解析；X11 颜色名不支持记 note 并落黑 | `xpm.cpp` | `none.xpm`、`hexname.xpm` |
| M-113 | Sun Raster | B1 | 解码：`type` 1/2/3（标准 / ByteEncoded / RGB 平面） | 新建 `sunraster.cpp` | `std8.ras`、`rle8.ras`、`rgb24.ras` |
| M-114 | Sun Raster | B2 | 写出 type 1 | `sunraster.cpp` | `magick` 打开 + 回读 |
| M-115 | Sun Raster | B3 | `depth` 1/8/24/32 | `sunraster.cpp` | `mono1.ras` |
| M-116 | Sun Raster | B4 | `maptype=1` 的 3 字节 RGB 色表 + RGB 三平面重组 | `sunraster.cpp` | `map8.ras` |
| M-117 | Sun Raster | B6 | `type`/`depth`/`maptype` 进 meta | `sunraster.cpp` | `map8.ras` |
| M-118 | ILBM | B1 | 解码：`FORM/ILBM` chunk 遍历 + `BODY` + `BMHD` | 新建 `ilbm.cpp` | `8plane.iff`、`rle8.iff` |
| M-119 | ILBM | B2 | 写出未压缩 ILBM（`compression=0`） | `ilbm.cpp` | `magick` 打开 + 回读 |
| M-120 | ILBM | B3 | 位平面组装：`nPlanes` 1–8，按平面逐行取位 | `ilbm.cpp` | `4plane.iff` |
| M-121 | ILBM | B4 | `CMAP` 调色板 + `masking` 0/1/2（透明色 / 掩码平面） | `ilbm.cpp` | `mask.iff`、`transparent.iff` |
| M-122 | ILBM | B6 | `CMAP`/`CAMG`（Amiga 显示模式）进 meta | `ilbm.cpp` | `camg.iff` |
| M-123 | PIC | B1 | 解码：8 位 RGB / 灰度，**样本为准**，头不认识直接 Unsupported | 新建 `pic.cpp` | 2 个真实素材（不许人工构造） |
| M-124 | PIC | B3 | 8 位单通道与三通道 | `pic.cpp` | `gray.pic`、`rgb.pic` |
| M-125 | PIC | B4 | 通道交错 RLE 的逆运算（不是 PackBits，按通道混合运行长度解） | `pic.cpp` | `rgb.pic` |

##### 17.24.16.6 P5：块压缩与纹理容器（14 条：M-126 … M-139）

| 编号 | 格式 | 位 | 实现内容 | 落点 | 验收语料 |
|---|---|---|---|---|---|
| M-126 | DDS | B1 | 解码 DXT1/DXT3/DXT5（4×4 块）+ BC7 | 新建 `dds_decode.cpp` | `dxt1.dds`、`dxt5.dds`、`bc7.dds` |
| M-127 | DDS | B2 | 编码 DXT1 / DXT5（端点取块内极值，索引按最近点） | `dds_encode.cpp` | `magick` 打开 + PSNR ≥ 35 dB |
| M-128 | DDS | B4 | 通道顺序 + DXT1 的 1 位 alpha 模式（`color0 ≤ color1` 分支） | `dds_decode.cpp` | `dxt1-alpha.dds` |
| M-129 | DDS | B6 | `fourCC` / DX10 的 `dxgiFormat` / mip 数进 meta | `dds_decode.cpp` | `dx10.dds` |
| M-130 | KTX | B1 | 解码无压缩 `GL_RGB/GL_RGBA + GL_UNSIGNED_BYTE` | 新建 `ktx.cpp` | `rgba8.ktx` |
| M-131 | KTX | B2 | 写出 KTX1（单 level，RGBA8） | `ktx.cpp` | `magick` 打开 + 回读 |
| M-132 | KTX | B3 | `glType/glTypeSize` → 8 位通道（16 位/浮点记 Unsupported） | `ktx.cpp` | `rgb8.ktx` |
| M-133 | KTX | B4 | `glFormat` × `glInternalFormat` 组合映射表（只认无压缩组合） | `ktx.cpp` | `rgba8.ktx` |
| M-134 | KTX | B6 | kv 对（`KTXorientation` 等）进 meta | `ktx.cpp` | `kv.ktx` |
| M-135 | KTX2 | B1 | 解码 80B 头 + level index + DFD + level 0 无压缩 | `ktx.cpp`（按版本分支） | `rgba8.ktx2` |
| M-136 | KTX2 | B2 | 写出 KTX2（无压缩，单 level） | `ktx.cpp` | `magick` 打开 + 回读 |
| M-137 | KTX2 | B3 | 8 位（`vkFormat` 映射到 RGBA8） | `ktx.cpp` | `rgb8.ktx2` |
| M-138 | KTX2 | B4 | DFD 的通道类型/位偏移映射 | `ktx.cpp` | `rgba8.ktx2` |
| M-139 | KTX2 | B6 | kv 对 + `supercompressionScheme` 标记（1/2 记 Unsupported 不静默） | `ktx.cpp` | `zstd.ktx2`（必须返回 Unsupported） |

##### 17.24.16.7 清单自检（脚本口径）

```text
清单条数        139   = 附录 B 里 ✅ 的格数
N/A 格数         35   = 附录 B 里 N/A 的格数，不进清单
合计            174
每条必有        落点（文件或"新建"）+ 验收语料（corpus 路径或外部工具）
不许出现        只写"支持 XX"而没有落点/语料的条
```

`tools/check_formats.py` 加第 5 条检查：**清单 vs 表的双向对账**——表里有 ✅ 但清单没条 = fail；清单有条但表里是 N/A = fail；条数不等于 139 = fail。

**执行纪律**：这 139 条是"能实现的全部"，不是"挑着做的候选池"。任何一条改成 `N/A(超出预算)` 都必须同时改附录 B 那格、并在 §17.24.12 缺陷表记一笔理由——**不许清单里悄悄少一条**。

#### 17.24.附录 A：魔数与字节序速查

| 格式 | 魔数长度 | 字节序 | 备注 |
|---|---|---|---|
| PNG | 8 | 大端 | 全大端 |
| JPEG | 3 | 大端 | 段长度大端 |
| GIF | 6 | 小端 | 帧坐标小端 |
| WebP | 12 | 小端 | 24 位字段 |
| BMP | 2 | 小端 | |
| TIFF | 4 | 双 | `II`/`MM` |
| ICO | 4 | 小端 | |
| PNM | 2 | 视 maxval | 16 位大端 |
| HDR | 10 | 文本头 | |
| QOI | 4 | 大端 | |
| Farbfeld | 8 | 大端 | |
| PCX | 1 | 小端 | |
| Sun Raster | 4 | 大端 | |
| IFF | 4 | 大端 | |
| DDS | 4 | 小端 | |
| KTX | 12 | 小端 | `endianness` 字段 |
| PSD | 4 | 大端 | |
| TGA | 0 | 小端 | 靠自洽性嗅探 |

#### 17.24.附录 B：174 格全表（留空即 fail 的实物）

> 这是"全部写进去、一格不空"的落地形态。格子只允许两种值：`✅` / `✅(范围)` / `N/A(理由)`。`check_formats.py` 直接读这张表。

| # | 格式 | B1 解码 | B2 编码 | B3 位深 | B4 色彩 | B5 帧/动画 | B6 元数据 | 现状 |
|---|---|---|---|---|---|---|---|---|
| 1 | PNG | ✅ | ✅ | ✅(1–16) | ✅ | N/A(静态，APNG 单列) | ✅ | 解+编 |
| 2 | APNG | ✅ | ✅ | ✅(8–16) | ✅ | ✅ | ✅ | 无 |
| 3 | JPEG | ✅ | ✅ | ✅(8) | ✅ | N/A(单帧) | ✅ | 仅编 |
| 4 | GIF | ✅ | ✅ | ✅(1–8索引) | ✅ | ✅ | ✅ | 仅编 |
| 5 | WebP | ✅ | ✅ | ✅(8) | ✅ | ✅ | ✅ | 部分+编 |
| 6 | AVIF | ✅ | ✅ | ✅(8/10) | ✅ | ✅ | ✅ | 仅编 |
| 7 | BMP | ✅ | ✅ | ✅(1–32) | ✅ | N/A(单帧) | ✅ | 仅解 |
| 8 | TGA | ✅ | ✅ | ✅(8–32) | ✅ | N/A(单帧) | ✅(扩展区) | 无 |
| 9 | PSD | ✅ | N/A(不做写PSD) | ✅(8/16) | ✅ | N/A(只读合成视图) | ✅ | 无 |
| 10 | PSB | ✅ | N/A(不做写PSB) | ✅(8/16) | ✅ | N/A(只读合成视图) | ✅ | 无 |
| 11 | TIFF | ✅ | ✅ | ✅(1–16) | ✅ | ✅(多页) | ✅ | 无 |
| 12 | ICO | ✅ | ✅ | ✅(1–32) | ✅ | ✅(多尺寸) | N/A(格式无元数据) | 无 |
| 13 | CUR | ✅ | ✅ | ✅(1–32) | ✅ | ✅(多尺寸) | ✅(热点) | 无 |
| 14 | PBM | ✅ | ✅ | ✅(1) | ✅ | N/A(单帧) | N/A(格式无元数据) | 无 |
| 15 | PGM | ✅ | ✅ | ✅(8/16) | ✅ | N/A(单帧) | N/A(格式无元数据) | 无 |
| 16 | PPM | ✅ | ✅ | ✅(8/16) | ✅ | N/A(单帧) | N/A(格式无元数据) | 无 |
| 17 | PAM | ✅ | ✅ | ✅(8/16) | ✅ | N/A(单帧) | ✅(TUPLTYPE) | 无 |
| 18 | HDR | ✅ | ✅ | ✅(32f) | ✅ | N/A(单帧) | ✅(头行) | 无 |
| 19 | QOI | ✅ | ✅ | ✅(8) | ✅ | N/A(单帧) | N/A(格式无元数据) | 无 |
| 20 | Farbfeld | ✅ | ✅ | ✅(16) | ✅ | N/A(单帧) | N/A(格式无元数据) | 无 |
| 21 | XBM | ✅ | ✅ | ✅(1) | ✅ | N/A(单帧) | N/A(格式无元数据) | 无 |
| 22 | XPM | ✅ | ✅ | ✅(索引) | ✅ | N/A(单帧) | N/A(格式无元数据) | 无 |
| 23 | PCX | ✅ | ✅ | ✅(1/4/8/24) | ✅ | N/A(单帧) | ✅(调色板) | 无 |
| 24 | Sun Raster | ✅ | ✅ | ✅(1/8/24/32) | ✅ | N/A(单帧) | ✅(色表) | 无 |
| 25 | ILBM | ✅ | ✅ | ✅(1–8平面) | ✅ | N/A(单帧) | ✅(CMAP) | 无 |
| 26 | PIC | ✅ | N/A(不做写PIC) | ✅(8) | ✅ | N/A(单帧) | N/A(格式无元数据) | 无 |
| 27 | DDS | ✅ | ✅ | N/A(块压缩无位深) | ✅ | N/A(单帧) | ✅(DX10头) | 无 |
| 28 | KTX | ✅ | ✅ | ✅(8) | ✅ | N/A(只 level0) | ✅(kv 对) | 无 |
| 29 | KTX2 | ✅ | ✅ | ✅(8) | ✅ | N/A(只 level0) | ✅(kv 对) | 无 |
| — | **合计** | **29 ✅** | **26 ✅ / 3 NA** | **28 ✅ / 1 NA** | **29 ✅** | **7 ✅ / 22 NA** | **20 ✅ / 9 NA** | **174 格 = 139 ✅ + 35 NA** |

**"现状"列的读法**：解+编 = 双向齐全；仅编 = 只能写不能读；仅解 = 只能读不能写；部分 = 解或编只覆盖子集；无 = 完全未实现。

**这张表就是"全量无误"的判据**：29 行 × 6 列，没有一个空格。谁把某格留成 `-` 或空白，`check_formats.py` 直接红灯。

#### 17.24.附录 C：术语

- **planar / 分平面**：先存完整个 R 平面再存 G，与交错（interleaved）相对
- **PackBits / ByteRun1**：`n`（0..127）= 后接 n+1 个字面量；`257-n`（129..255）= 重复 1 字节 n 次
- **disposal**：帧播完后对 canvas 的处理方式
- **tone mapping**：高动态范围压到可显示范围的映射
- **MCU**：JPEG 的最小编码单元（一个或多个 8×8 块）
- **EarlyChange**：TIFF LZW 码长增长提前一位的开关

#### 17.24.附录 D：变更记录

| 版本 | 日期 | 变更 |
|---|---|---|
| v1.0 | 2027-01-01 | 首版：29 主线格式 + 4 可选 = 34 槽、174 格全表、逐格式规范、验收门禁、缺陷清单、顺序与预算 |

---

**本节的自我约束**：所有数字（格式数、格数、行数）最终由 `tools/check_formats.py` 与 `tools/capdesc.py` 输出，本节写的是**目标与口径**。实测数字与本节不一致时，以实测为准并回改本节。





---

### 17.25 第七增长曲线：无字体几何字形合成（1,088 → 1,504 条，T1 + K1）

**为什么立这条**：导出 PNG/SVG 时若靠字体 `cmap` 去取盲文、制表符、块字符，字体缺字就出方块，且不同机器字体不同、golden 不可复现。改成"按码位语义在格子里合成像素"，就变成一条可枚举、可逐条 golden 的表。

**分组（核心 1,088 条）**

| 组 | 码位区 | 条数 | 合成规则族 |
|---|---|---|---|
| G1 Box Drawing | U+2500–U+257F | 128 | 线段两端 + 交叉点拓扑（单/双线 × 8 方向 × 交叉 9 种） |
| G2 Block Elements | U+2580–U+259F | 32 | 填充比例（1/8 步进）+ 图案相位（棋盘/网点） |
| G3 Braille Patterns | U+2800–U+28FF | 256 | 2×4 点阵位掩码，点半径 = 格高/16 |
| G4 Geometric Shapes | U+25A0–U+25FF | 128 | 多边形顶点表（含实心/空心/半填充） |
| G5 Arrows | U+2190–U+21FF | 112 | 线段 + 箭头三角（方位 × 头型） |
| G6 Math Operators | U+2200–U+22FF | 256 | 运算符拓扑表（±/×/÷/∫/∑/∏/√/≤/∈…） |
| G7 Misc Math A/B | U+27C0–U+27EF（48）+ U+2980–U+29FF（128） | 176 | 括号族（可伸缩）+ 大型运算符 |
| **核心合计** | | **1,088** | |

**可选扩（上限 1,504）**：Misc Symbols U+2600–U+26FF 全量 256 + Misc Technical U+2300–U+23FF 抽样 96 + Dingbats 抽样 64。

**一条长什么样**

| 码位 | 名字 | 规则 | golden |
|---|---|---|---|
| U+2500 | BOX DRAWINGS LIGHT HORIZONTAL | 8×8 格，竖中缝行整行点亮，线宽 1 | `glyph/2500.pgm`（8×8） |
| U+2593 | DARK SHADE | 8×8，3:1 棋盘，亮:暗 = 1:3 | `glyph/2593.pgm` |
| U+28FF | BRAILLE PATTERN DOTS-12345678 | 2×4 点阵 8 点全亮，点半径 0.5 | `glyph/28ff.pgm` |
| U+2192 | RIGHTWARDS ARROW | 横线 + 右端三角，头长 = 格宽 1/4 | `glyph/2192.pgm` |

**判定口径**

1. 每码位一张单像素 golden（8×8 或 16×16），**二值化后 IoU ≥ 0.90**（参考用 DejaVu Sans Mono 的渲染，仅作对照，不链接其字体文件）
2. 不许出现"整块填满"或"整块空白"——这两种是当前缺字兜底的两种坏结局，出现即 fail
3. 同一码位在 8×8 / 16×16 两档尺寸下都要过（尺寸是同一规则的两个采样，不是两条）

**实现方式（程序化，不手画 1,088 张）**：七个规则族各写一个生成器，参数表驱动——box drawing 用"端点 + 交叉点"表、block 用"比例 + 相位"、braille 用"位掩码"、geometric 用"顶点表"、arrows 用"方位 + 头型"、math 用"拓扑表"。生成器本身属 K1，表属 T1。

**与别的轴的分界**

| 容易混的 | 区别 |
|---|---|
| §20.7 符号与命令表（1,800–2,400） | 那是 **TeX 符号名 → 码位** 的排版映射 + 盒模型，解决"怎么排"；本轴是**码位 → 格子像素**，解决"没有字体怎么画" |
| §17.20 图像后处理 | 那是 Bitmap→Bitmap 的滤镜；本轴是码位→格子像素的合成，不进 `Bitmap` 管线 |
| 字体层 glyph outline | 那是从 TTF/CFF 解析真字形；本轴是**不依赖任何字体文件**的兜底 |

**成本**：1,088 × 20–35 行 = **22k–38k 行**；golden 1,088 × 2 档 = 2,176 张（8×8 的 PGM 只有几十字节，全库不到 200 KB）。

---

### 17.26 第八增长曲线：命名色常量表（1,250 条，T1）

**为什么立这条**：它便宜到不像千级——一条 2–6 行，但每个名字都能量化后出 golden，且用户真的会打 `crimson`、`slate-500` 这种名字。

| 族 | 条数 | 来源表 | 备注 |
|---|---|---|---|
| X11 命名色 | 约 750（唯一名约 700） | `rgb.txt` | 有同名不同值，见下 |
| CSS 命名色 | 148 | CSS Color 4 | 含 `rebeccapurple` |
| ANSI / 256 量化 | 256 | 16 基础 + 216 cube + 24 灰阶 | 落 RGB 的精确公式 |
| 主题色角色 | 约 150 | Material 3 / Tailwind / Solarized / Nord / Dracula / Catppuccin | 每套 20–40 个语义角色 |
| **合计** | **约 1,250**（按 X11 唯一名 700 计：700+148+256+150 = 1,254 取整；若按全量 750 计则 1,304——错误清单 A5） | | |

**一条长什么样**

| 名 | 值 | 判定 |
|---|---|---|
| `x11:crimson` | (220, 20, 60) | TrueColor 精确相等；256 色下 ΔE2000 ≤ 2 |
| `css:rebeccapurple` | (102, 51, 153) | 同上 |
| `ansi:196` | cube 索引 → (255, 0, 0) | 精确相等 |
| `tailwind:slate-500` | (100, 116, 139) | 同上 |

**必须记的冲突表**（不许默默取一个）

1. X11 的 `green` 同时有 `(0,255,0)` 与 `(0,128,0)` 两个条目，`gray`/`grey` 成对重复
2. CSS 的 `green` 是 `(0,128,0)`，与 X11 第一种冲突
3. 解决口径：**族名前缀强制**（`x11:` / `css:` / `ansi:` / `tailwind:`），裸名默认走 CSS，冲突项在表里标 `conflict:` 并列出全部候选值

**成本**：**2.4k–7k 行**（表占大头，可由脚本从 `rgb.txt` 生成代码，但**生成物必须入库并 git 可审**，不许运行时读外部文件）；golden 1,250 个色块，跑一遍几秒。

**为什么不是"色表乘数注水"**：colormap 那条（700–900）是**渐变表**（一张表 = 一条色带），本轴是**命名常量**（一个名字 = 一个点）。两者条目形态不同、golden 不同、消费点不同，不重复计。

---

### 17.27 第九增长曲线：数据与统计算子目录（2,070 → 2,570 条，K1）

**这是三条里最贵、也最有价值的一条**：它把"终端里能看什么"从"画出来"扩到"算得出来"。用户拿到一份 CSV，能在同一个终端里既算均值也看分布，不用换工具。

| 族 | 条数 | 复刻对象（语义，不抄实现） |
|---|---|---|
| numpy 数值 / 聚合 / 形状 | 500 | `np.*` 公开函数表 |
| pandas 索引 / 对齐 / 分组 / 窗口 / 缺失 | 600 | `DataFrame/Series` 公开方法表 |
| scipy.stats 分布与检验 | 120 | `scipy.stats` 常见分布 + 检验 |
| 时间序列 | 150 | 重采样 / 滚动 / 差分 / STL / ACF / PACF |
| 线性代数 / 分解 | 80 | 乘 / 解方程 / LU / QR / SVD / 特征 |
| 信号处理 | 150 | FFT / 滤波 / 卷积 / 窗函数 |
| 单位与量纲 | 200 | SI 全表 + 常用非法定单位 |
| 字符串 / 文本算子 | 150 | 正则 / 切片 / 填充 / 大小写 / 编码 |
| 排序 / 分桶 / 聚合变体 | 120 | 多键 / 稳定 / 分位 / 直方 |
| **合计** | **2,070** | 可扩到 2,570（+500 尚无具名族清单，未列前不计入 §17.28 总账上限——错误清单 E2 拍板） |

**四条纪律（写死）**

1. **只复刻公开 API 的语义，不抄实现**；`origin` 字段记上游函数名，仅内部溯源，禁出现在公开头与 `api.md`
2. 每条必须带 **6 个边界用例**：空输入 / 单元素 / 全 NaN / 极值 / 整数溢出 / dtype 提升
3. golden 是**数值输出文本**（`%.17g`），不是图——数值对拍比图便宜也更严
4. **不许发明算子补数量**：数量不够就砍族，不许凑

**真正的难点（比"画图"难）**

| 坑 | 说明 |
|---|---|
| NaN / Inf 传播 | `sum([1, NaN])`、`mean([])`、`argmax` 遇 NaN 的行为各库不同，必须逐条定 |
| 空输入语义 | `sum([])` = 0 还是 NaN、`mean([])` 报错还是 NaN |
| dtype 提升 | `int32 + int64`、`int + float` 的落点 |
| 整数溢出 | int64 边界、无符号回绕 |
| 浮点累积顺序 | pairwise 求和 vs 顺序求和，末位差异会被 `%.17g` 抓住 |
| 稳定排序 | 多键排序的等价元素顺序 |
| 索引对齐 | pandas 的 index 对齐是它最容易被误解的语义，必须写清 |

**成本**：**24k–40k 行** + 测试 2,070 × 6 = 12,420 个断言。这是唯一一条建议**单独立项、不和前两条捆**的轴。

---

### 17.28 十七条轴的总账（并纠正一个旧口径）

**旧口径的问题先说明**：原 §17.23 叫"六条千级轴"，但按"≥ 1,000 项"严格算，那六条里只有 **3 条真过线**（样式 1,221 / 动画 1,028 / 符号与命令 1,800–2,400），另外三条是 443 / 700–900 / 900。这不是注水——它们本来就是按"能做到多少就写多少"定的——但**叫"六条千级轴"不准确**。本节改口径。

| # | 轴 | 级别 | 现状 | 目标 | 过千 | 行数 |
|---|---|---|---|---|---|---|
| 1 | 样式 | T1 | 0 | 1,221 | ✅ | 10k–17k |
| 2 | 动画动词 | K1 + 参数 | 508 行 | 1,028 | ✅ | 14k–22k |
| 3 | 符号与命令表 | T1 | 0 | 1,800–2,400 | ✅ | 8k–12k |
| 4 | **字形合成（§17.25）** | T1 + K1 | 0 | **1,088**（可扩 1,504：+416 已具名（Misc Symbols 256 / Misc Technical 96 / Dingbats 64），单列不计入千级——错误清单 E1） | ✅ | 22k–38k |
| 5 | **命名色（§17.26）** | T1 | 0 | **约 1,250** | ✅ | 2.4k–7k |
| 6 | **数据与统计算子（§17.27）** | K1 | 400（原计划） | **2,070**（可扩 2,570：+500 未具名，按 §17.30 列族后才进账——错误清单 E2） | ✅ | 24k–40k |
| — | 图像后处理 | K1 | 0 | 443 | ✗ | 10k–27k |
| — | 色表（colormap） | T1 | 5 | 700–900 | ✗ | 10k–13k |
| — | 操作面板 | G1 | 0 | 900 | ✗（G1 单列） | 9k–14k |
| — | 媒体编解码（§17.24） | T1 + K1 | 2,900 行 / 10 格式 | 174 格 | ✗（百级） | 10k–14k |
| — | 刻度 / 尺度 | K1 | 5 / 7 | 30 / 41 | ✗ | 8k–10.3k |
| — | 导出预设 / 主题互导 / 终端矩阵 | T1 / K1 | 0 / 0 / 0 | **50** / 41 / **20**（v0.5e/f 降级） | ✗ | 4.0k–7.2k |
| — | **GUI 后端 + 事件（§17.31）** | K1 | **38 个空壳头文件 / 1,748 行 / 0 实现** | **160** | ✗（百级） | 6k–9.5k |
| — | **Web 输出 + 协议（§17.31）** | T1 + K1 | **42 个空壳头文件 / 1,932 行 / 0 实现** | **220** | ✗（百级） | 6k–10k |

**准确说法**：**6 条过千 + 16 条百级**（v0.5e 乘法剔除 + v0.5g 补 GUI/Web 两轴、v0.5i 撤回 UI 组件后，见 §17.29、§17.31、§17.33——错误清单 B5），另加 1 条 G1 抽样矩阵（20 断言）单列。对外只说"6 条千级、16 条百级"，不许再说"九条千级"。

**新增行数**：22–38 + 2.4–7 + 24–40 = **48.4k–85k 行**（这是 v0.5d 的增量）。

**v0.5e 补丁**：本表百级部分的项数已按"乘法剔除"重审，终端能力矩阵 120 → 20、字体表 250 与插值 150 删除、新收 UI 组件 180 / 转义序列 300 / 图案填充 80，见 **§17.29**。

| 项 | 加之前 | 加之后 |
|---|---|---|
| 累计增量（A/B/C 三批） | 94k–139k | **142k–224k** |
| 终态行数 | 260k–305k | **308k–390k** |
| golden 份数（新增） | — | 1,088×2 + 1,250 + 2,070×6 = **15,846**（错误清单 A4 复算） |

**立轴顺序（用户已定：第 3 条最牛，但先做便宜的）**

| 序 | 轴 | 理由 |
|---|---|---|
| 1 | 字形合成 | 顺手补掉"导出 PNG 依赖字体 cmap"的缺陷，判定最便宜（IoU 二值） |
| 2 | 命名色 | 纯表项，脚本生成，一天能推几百条 |
| 3 | 数据算子 | 单独立项，人月级，不和前两条捆 |

**防雷（新增三条）**

| 编号 | 坑 | 防法 |
|---|---|---|
| R30 | 字形合成退化成"整块填满/整块空白" | IoU 判定 + 显式禁止这两种输出 |
| R31 | 命名色同名不同值被静默覆盖 | 族名前缀 + `conflict:` 登记全部候选 |
| R32 | 数据算子"看起来对"（NaN/空输入/dtype 提升各错一点） | 每条 6 个边界用例，golden 用 `%.17g` 数值文本 |

---

### 17.29 百级轴审计：乘法剔除后剩下什么

**为什么要审**：§17.22 与后面几条新候选里，混着两类东西——一类是"逐个独立实现"的真项，一类是"维度相乘再抽样"的假项。假项的行数是真的（代码得写），但**它不产生新的可判定能力**，只是同一段代码换参数。把它算进能力数，就是 §21.8 里那套纪律要防的注水。

**什么叫乘法（三条判据，任一"否"即乘法）**

| # | 判据 | 反对的例子 |
|---|---|---|
| 1 | 这一项有自己的符号（函数 / 命令 / 码位 / 表名），不是"同一函数的参数枚举" | `resize(bilinear)` 与 `resize(bicubic)` 共用同一入口 → 只有"resize"一项，bilinear/bicubic 是参数 |
| 2 | 这一项有自己的 golden，且 golden 不是"另一项的 golden 换个参数" | 色深 16 色下的同一张图，是同一 golden 的另一种量化 |
| 3 | 把同族另一项删掉，这一项仍在 | 删掉"终端 12 种"里的某一台，其余 11 台的能力断言不变 → 「终端型号」不是能力项 |

**审计结果**

| 轴 | 原口径 | 乘法在哪 | 剔后真项 | 判定 |
|---|---|---|---|---|
| 图种 | 320 | combo 27 混算（已写死不计） | **293** | 保留（原语） |
| 图像后处理 | 443 | 无（按算法项） | **443** | 保留 |
| colormap | 700–900 | `_r` 与量化档不计（已剔） | **700–900** | 保留 |
| 操作面板 | 900 | 无 | **900**（G1 单列） | 保留 |
| 媒体编解码 | 174 格 | 格式 × 能力位——**但每格有自己的符号 + golden**，过三问 | **174** | 保留 |
| 导出预设 | **50** | 曾用"6 格式 × 8 选项"描述 | **50** | 保留，**v0.5f 补正：120 是"场景 × 主题 × 尺寸"的乘法，真具名平台场景 50 个** |
| 主题互导 | 41 格式 | 无 | **41** | 保留 |
| 刻度 | 30 | 无 | **30** | 保留 |
| 尺度 | 41 | 无 | **41** | 保留 |
| a11y | 40 | 无 | **40** | 保留 |
| i18n | **200** | 无（locale 是表项） | **200** | 保留，**v0.5f 上调：CLDR 45 约 700 locale，取"有界面文案"的全部 200** |
| 手势 | **60** | 无 | **60** | v0.5f 补正：五平台去重就 60，120 是"手势 × 方向 × 指数"的乘法 |
| **终端能力矩阵** | **120** | **终端 12 × 协议 5 × 色深 4 抽样** | **20** | **降级**：只留"协议 × 关键行为"20 条断言，其余按 G1 抽样 |
| **字体表** | **250** | **90 张表 × 解析/子集/保留 三态** | **90**（真项列，不收） | **不收**：90 不到百级下限，且 3 态是同一表处理器的参数（错误清单 E3：判定口径是"不收"，不是"删除"） |
| **插值 / 重采样** | **150** | **25 个核 × 6 种边界策略** | **25**（真项列，不收） | **不收**：25 已在 §17.17 的 32 条插值里（32 = 25 核 + 7 边界策略——错误清单 E4），重复计 |

**新增候选过审结果**

| 候选 | 原估 | 乘法在哪 | 剔后 | 判定 |
|---|---|---|---|---|
| UI 组件 | 180 | **每组件独立实现？否——211 个 Component 全转发到 8 个 Behavior** | **8** | **v0.5i 撤回，降 G1 参数枚举** |
| 转义序列 / 输入解析 | 300 | 无（xterm ctlseqs 逐条列举） | **300** | **收** |
| 图案填充 | 200 | **具名图案 × 密度 3 档** | **80** | **收，但只按具名图案计，密度是参数不算项** |
| 字体表 | 250 | 见上 | 90 | 不收 |
| 插值 | 150 | 见上 | 25 | 不收 |

**剩下的真功夫（16 条百级轴）**

| # | 轴 | 真项 | 每条一个落点 |
|---|---|---|---|
| 1 | 图种（原语） | 293 | 一个 `draw_*` 原语 |
| 2 | 图像后处理 | 443 | 一个滤镜 kernel |
| 3 | colormap | 700–900 | 一张控制点表 |
| 4 | 操作面板 | 900（G1） | 一条 `:cmd` |
| 5 | 媒体编解码 | 174 | 一格能力位（139 条清单已逐条落点） |
| 6 | 导出预设 | 50 | 一个具名平台场景 |
| 7 | 主题互导 | 41 | 一个格式解析器 / 写出器 |
| 8 | 刻度 | 30 | 一个 Locator 或 Formatter |
| 9 | 尺度 | 41 | 一个尺度类 |
| 10 | a11y | 40 | 一项辅助特性 |
| 11 | i18n | 200 | 一份 locale 表 |
| 12 | 手势 | 60 | 一个手势识别器 |
| 13 | **UI 组件 —— v0.5i 撤回** | **8**（真实 Behavior 模式；211 个 Component 是共用 8 个入口的转发壳，三问全不过） | 一个 Behavior 子类 |
| 14 | **转义序列 / 输入（新）** | **300** | 一条序列的解析分支 |
| 15 | **图案填充（新）** | **80** | 一张 tile + 平铺规则 |
| 16 | **GUI 后端 + 事件（v0.5g）** | **160** | 一条窗口后端 / 一类事件映射 |
| 17 | **Web 输出 + 协议（v0.5g）** | **220** | 一个 canvas2d 方法 / 一条协议条目 |
| — | 终端能力矩阵（降级） | 20（G1） | 一条降级断言 |

**新口径（对外只说这套）**

```text
千级 6 条：样式 1,221 / 动画 1,028 / 符号与命令 1,800–2,400 / 字形 1,088 / 命名色 1,250 / 数据算子 2,070
            合计 8,457–9,057
            （上限 9,057 = 符号命令满打 2,400（§20.7 具名）；字形可扩 416（§17.25 具名）
             与数据算子可扩 500（§17.27 未具名）均单列、不计入总账上限——错误清单 A1/E1/E2 拍板）
百级 16 条：合计 **3,740**（colormap 按 §20.8 已核 700 计，含 GUI 160 + Web 220；UI 组件已撤回为 8，不计入百级；cmasher/gnuplot/VTK/palettable 四族许可核实后升 900 并同步总账——错误清单 A2/B10 联合拍板）
总计       约 12,197–12,797 项
```

此前口头说过的两个数要作废：**"百级 3,660 / 总 12,800"里的旧 120 终端矩阵与 250 字体表都已剔除**；任何对外数字仍以 `capdesc stats` 实测为准，本节只给目标口径。

**新增行数与 golden**

| 项 | 项数 | 行数 | golden |
|---|---|---|---|
| UI 组件 | **8**（v0.5i） | 0（真逻辑 515 行已在 `widget/behaviors.hpp`） | 8 × 6 态 |
| 转义序列 | 300 | 2.4k–4.5k（8–15 行/条） | 300 条文本快照 |
| 图案填充 | 80 | 1.2k–2k（15–25 行/图案） | 80 张 tile 图 |
| 导出预设改口径 | 0 | 0 | 0 |
| 终端矩阵降级 | −100 项 | −0.5k | −100 |
| **GUI 后端 + 事件（v0.5g）** | **160** | **6k–9.5k**（38 个空壳填肉，每壳 150–250 行） | 160 条事件回放 fixture |
| **Web 输出 + 协议（v0.5g）** | **220** | **6k–10k**（含 PixelCanvas 0.8k–1.5k） | 220 份 canvas/SVG/协议快照 |
| **净增** | **−100 + 560 + 380 = +840 项** | **32k–58.5k** | **+1,500 左右** |

**以后进总账的门槛（写死，三问）**

任何轴想进 §17.23 / §17.28 / §17.29 的表，先答三问，缺一答就不许进：

1. **符号问**：这 1,000（或 100）项，每项都有自己的函数 / 命令 / 码位 / 表名吗？共用入口的只是参数。
2. **golden 问**：每项的 golden 是它自己的吗？"另一项换个参数"的 golden 不算。
3. **删除问**：把同族另一项删掉，这一项还在吗？还在才是独立项。

**三问都过 = 真功夫；任一不过 = 乘法，一律不进账。**这条比 §21.8 的三本账更前置——先剔假项，再分 K1/T1/G1。

---

### 17.30 每条轴的目标表（具名、可核对、可 `wc -l`）

**这一节解决一件事**：前面每节只写了"项数"，没写"这些项对着哪张表"。结果是——写"Unicode 表"三个字，实现时就可以只做 200 个码位交差；写"色表 800 张"，实现时挑人尽皆知的 83 张就交差。**这是"看起来能跑"的另一种形式，比注水更难查。**

所以每条轴必须配一张**目标表**，四条硬要求：

1. **具名到文件或规范号**，不写"某库的表"（例：不写"Unicode 表"，写 `U+2800–U+28FF Braille Patterns` 256 个码位）
2. **能一条命令数出来**（`wc -l`、`len(__all__)`、规范附录条目数）
3. **版本写进表头**（版本升级要重跑对比，不许静默换靶）
4. **实现条目数 < 目标表条目数 × 声明比例 = 偷懒**，记债并红灯

---

#### 17.30.1 六条千级轴的目标表

| 轴 | 目标表（具名） | 出处 / 版本 | 表条目数 | 我们取 | 偷懒判定 |
|---|---|---|---|---|---|
| 样式 1,221 | VS Code Marketplace 主题总目录 ∪ 16colo.rs ANSI 风格库 ∪ 20 套设计系统 token 表 | Marketplace 2026 快照 / 16colo.rs / Material 3·Fluent 2·Carbon·Polaris·AntD·Primer·Spectrum·Lightning·Base Web·Chakra·Mantine·Element Plus… | 约 6,000 + 约 300 + 20 套 | 1,221（20 家族各 40–120） | 任一族代表 < 40 即偷懒 |
| 动画动词 1,028 | Manim Community `manim.animation` 全部 Animation 子类 + `rate_functions` 全部 + Anime.js `easing` 全部 + GSAP 全部 ease | Manim CE 0.18 / Anime.js 3.2 / GSAP 3.12 | 约 70 + 30 + 30 + 30 | 1,028（12 组） | 任一组 < 60 即偷懒 |
| 符号与命令 1,800–2,400 | **Unicode 数学与符号区块全量**：U+2200–22FF(256) + U+27C0–27EF(48) + U+2980–29FF(128) + U+1D400–1D7FF(1,024) + U+2A00–2AFF(256) | Unicode 15.1 码位表 | 1,712 码位 | 1,800–2,400（含 TeX 别名） | 码位覆盖 < 1,712 即偷懒 |
| 字形合成 1,088 | **七个区块，逐个写死**：U+2500–257F(128)、U+2580–259F(32)、U+2800–28FF(256)、U+25A0–25FF(96)+U+1F780–1F79F(32)=Geometric 128（P3.3 落地核实：基本区仅 96 个已分配码位，Extended 32 补足 128，总数仍精确 1,088）、U+2190–21FF(112)、U+2200–22FF(256)、U+27C0–27EF(48)+U+2980–29FF(128) | Unicode 15.1 Block 定义 | **1,088**（精确） | 1,088（可扩 1,504） | 任一块缺一个码位即 fail，不按比例 |
| 命名色 1,250 | X11 `rgb.txt` 全量 + CSS Color 4 全部命名色 + xterm 256 | `/usr/share/X11/rgb.txt`（753 行）/ CSS Color 4 §6.1（148）/ xterm 256 色表 | 753 + 148 + 256 | 约 1,250 | 唯一名 < 700 即偷懒 |
| 数据算子 2,070 | NumPy `__all__` + pandas `DataFrame/Series` 公开方法 + scipy.stats 分布与检验 | NumPy 2.x / pandas 2.x / SciPy 1.14 | 约 600 + 450 + 150 | 2,070–2,570 | 覆盖率 < 声明族数 × 50 即偷懒 |

**这里专门说清"字形合成"那条**——因为它就是"Unicode 表"这个含糊靶子的典型：Unicode 有 300 多个区块，光说"Unicode 表"等于没说。所以那节写的是**七个具名区块 + 精确码位数 1,088**，一个码位缺了就是 fail，**不按比例打折**。

#### 17.30.2 十五条百级轴的目标表

| 轴 | 目标表（具名） | 出处 / 版本 | 表条目数 | 我们取 |
|---|---|---|---|---|
| colormap | matplotlib 命名表 + ColorBrewer 全档 + ColorCET 完整 + cmocean + cmasher + cmcrameri + Fiji LUT + gnuplot + VTK | matplotlib 3.9 / ColorBrewer 2.0 / colorcet 3.0 / cmocean 4.0 / cmasher 2.0 / cmcrameri 1.9 / Fiji luts / gnuplot 6 / VTK 9 | 83 + **245**（35 名 × 3–11 档）+ 100 + 36 + 40 + 70 + 130 + 30 + 60 = **794** | 800 |
| 图像后处理 | OpenCV `imgproc` 公开函数 + scikit-image `filters/morphology/transform` + ImageMagick 效果算子 | OpenCV 4.x / skimage 0.24 / IM 7.1 | 约 200 + 150 + 90 = 440 | 443（**真最大是 G'MIC 1,100+，明确不追**） |
| 图种（原语） | ECharts series ∪ ggplot2 geom ∪ Excel 图表类型 ∪ matplotlib axes 方法 ∪ Vega-Lite mark | ECharts 5 / ggplot2 3.5 / Excel 2021 / matplotlib 3.9 / Vega-Lite 5 | 去重约 265 | 293（265 外部 + 28 自研原语） |
| 尺度 | R `scales::transform_*` + `label_*` ∪ matplotlib `ScaleBase` ∪ d3-scale | scales 1.3 / matplotlib 3.9 / d3-scale 4 | 约 70 + 10 + 15 = 95，去重 41 | 41 |
| 刻度 | `matplotlib.ticker` 全部类（15 Locator + 15 Formatter） | matplotlib 3.9 ticker 模块 | **30**（精确） | 30（**这条本身就只有 30，不吹**） |
| 操作面板 | Vim `ex-cmd-index` ∪ tmux 命令 ∪ ImageMagick `-` 选项 ∪ GIMP 菜单动作 | Vim 9 `:help ex-cmd-index` / tmux 3.4 / IM 7.1 / GIMP 2.10 | 180 + 150 + 300 + 250 = 880 | 900 |
| UI 组件 | Textual widget ∪ FTXUI 组件 ∪ urwid ∪ tview ∪ Turbo Vision | Textual 0.8x / FTXUI 5 / urwid 2.6 / tview / Turbo Vision 2 | 去重约 145 | 180（145 外部 + 35 自研：diff 视图、ANSI 预览器、braille 图表嵌入…） |
| 转义序列 | xterm `ctlseqs.ms` 全条目 | xterm 390 的 `ctlseqs.ms` | 约 330 | 300 |
| 手势 | iOS `UIGestureRecognizer` ∪ Android `GestureDetector` ∪ GTK `GtkGesture*` ∪ Windows `WM_GESTURE` ∪ libinput | 各平台官方文档 | 去重 **60** | **60**（v0.5f 补正：120 是"手势 × 方向 × 指数"的乘法，砍） |
| a11y | WCAG 2.2 全部 Success Criteria（86 条）中适用于字符终端的部分 | W3C WCAG 2.2 推荐标准 | 86 | 40（按 SC 编号逐条） |
| 媒体编解码 | `magick -list format` 全量（真最大）→ 按"还有一个用户"筛 | ImageMagick 7.1 `/etc/ImageMagick-7` | 约 200 | 29 格式 / 174 格（139 条已逐条落点） |
| 导出预设 | 各平台官方尺寸规范（OG/Twitter/GitHub/YouTube/LinkedIn/IG/微信/知乎/B 站/A4 300dpi…） | 各平台 2026 规范页 | 约 50 个具名平台场景 | **50**（v0.5f 补正：120 是"场景 × 主题 × 尺寸"的乘法，砍） |
| 图案填充 | AutoCAD `acad.pat` + `acadiso.pat` 标准 hatch 名 | AutoCAD 2024 安装目录 | 约 70 + 70，去重 **80** | 80（密度/相位是参数，不算项） |
| 主题互导 | 终端与编辑器主题文件格式枚举（`.itermcolors`/`.json`/`.toml`/`.conf`/`.Xresources`/`.tmTheme`/`.gpl`/`.ase`/`.aco`/`.act`/`.colorscheme`/registry…） | 各应用 2026 格式文档 | 约 41 | 41 |
| i18n | CLDR 45 `common/main/*.xml` 全量 locale | CLDR 45 | 约 700 | **200**（v0.5f 补正：96 → 200，取"有界面文案"的全部，不再只挑常用） |

#### 17.30.3 三条补正（这次配靶才发现的）

| 轴 | 旧口径 | 为什么错 | 新口径 |
|---|---|---|---|
| 手势 | 120 | 五个平台去重后平台手势就 **60** 个，120 是"手势 × 方向 × 指数"的乘法 | **60** |
| 导出预设 | 120 | 具名平台场景约 **50** 个，120 是"场景 × 主题 × 尺寸"的乘法 | **50** |
| i18n | 96 | CLDR 45 有约 **700** 个 locale，96 是"只挑常用"的偷懒 | **200**（有界面文案的全部） |

**新合计（v0.5i/错误清单更正后）**：百级 16 条 = **3,740**（UI 撤回 +8 不计入；colormap 按已核 700）；千级 6 条 8,457–9,057；总计 **约 12,197–12,797 项**（历史中间值 3,558–3,658 − 60 − 70 + 104 = 3,532–3,632 已被 §17.33 撤回与 B10 拍板取代；每一项都有据可查）。

**v0.5g 追补**：本条之后又补了 **GUI 160** 与 **Web 220** 两条轴（见 §17.31），百级变 **17 条 3,912–4,012**，总计 **约 12,370–13,070 项**，本体约 **393k–406k 行**。

**回改范围说明**：§17.5 里写的"i18n 96"保持原文未动（那是 v0.3 的历史章节），以本节 200 为准；§17.22 的导出预设已就地改为 50。凡本节与历史章节冲突，**一律以本节为准**，历史章节只作版本沿革。

#### 17.30.4 反偷懒三条机检（并进 `check_formats.py` 的同类脚本）

```text
1. 靶表可数：每张目标表必须有一条命令能输出条目数（写进 tools/targets.py 的 TARGETS 字典）
2. 覆盖率闸：实现条目数 / 目标表条目数 ≥ 声明比例（比例写进 capdesc 的 note 字段）
   —— 低于比例 = 红灯，并在 docs/design/ 的轴文档里记债
3. 版本锚：目标表版本写进表头；版本变了不重跑对比 = 黄灯
```

**一条纪律**：以后不许在文档里出现"某库的表""行业标准"这种说法——**必须写清文件名、区块码位、或规范编号**。写不清的，说明这条轴还没想清楚，先别进总账。

---

### 17.31 控件级同源：一份语义、两档能力、同一个表达对象

**这一节是 §17.19「分叉点必须在绘制调用层」的第二次应用。** 第一次是把 Scene 分到五个后端；这一次再下沉一级，把 **Widget 语义** 分到两个 Surface。两次是同一条原则。

**三条原则（用户 2027-01-02 定）**：

1. **行为必须一样**：同一控件在 GUI 与 TUI 下的语义**逐字节一致**——值、状态、事件序列、提交时机、校验结果。不一致就是两套控件，即分离。
2. **GUI 能力是 TUI 的超集**：多出来的只能是**渲染能力**，不许是**语义能力**。
3. **表达同一个东西**：一个控件模型，两个 Surface，落到屏幕上是同一对象的不同精度呈现。

---

#### 17.31.1 真账先摆出来（2027-01-02 实测，纠正三处误判）

**误判一：以为 GUI/Web 后端"没有"。实际上接口壳全都在。**

| 组 | 头文件 | 行数 | `src/` 实现 |
|---|---:|---:|---|
| `backend/adapter/ansi/` | 21 | 966 | **无** |
| `backend/adapter/headless/` | 12 | 552 | **无** |
| `backend/adapter/png/` | 17 | 782 | **无** |
| `backend/adapter/tk/`（GUI） | **38** | **1,748** | **无** |
| `backend/adapter/web/`（网页） | **42** | **1,932** | **无** |
| **合计** | **130** | **5,980** | **`src/backend/adapter/` 目录不存在** |

tk 侧已有：`window` / `tk_loop` / `tk_dispatch` / `tk_event_map` / `tk_focus` / `tk_key` / `tk_pointer` / `tk_wheel` / `tk_dnd` / `tk_ime` / `tk_menu` / `tk_scrollbar` / `tk_dialog` / `tk_titlebar` / `tk_tray` / `tk_notify` / `tk_theme` / `tk_style` / `tk_font` / `tk_measure` / `tk_layout` / `tk_dpi` / `tk_clipboard` / `tk_shortcut` / `tk_idle` / `tk_timer` / `tk_session` …
web 侧已有：`canvas_paint` / `svg_paint` / `dom_patch` / `a11y_inject` / `aria_map` / `selection` / `touch` / `wheel` / `scroll` / `virtual_scroll` / `resize_observe` / `intersection` / `visibility` / `history_sync` / `router_sync` / `deeplink` / `portal` / `hydration` / `suspense` / `error_overlay` / `print` / `css_vars` / `theme_vars` / `font_metrics` / `grapheme_map` / `text_wrap` / `hit_test` / `ime` / `keyboard` / `pointer` / `focus` / `clipboard` / `animation_frame` / `drag` / `drop` …

**误判二：以为这些壳"有能力"。实际上 130 个全是同一个模板产物，零业务方法。**

```cpp
// tk_dnd.hpp 的全部内容（去掉注释与 include）
class TkDndComponent final {
public:
    explicit constexpr TkDndComponent(NodeHandle handle) noexcept : handle_(handle) {}
    static constexpr const char* registered_name() noexcept { return "tk_dnd"; }
    static constexpr const char* concept_tag()   noexcept { return "C-08 C-09"; }
    static constexpr char tier() noexcept { return 'A'; }
    static constexpr const char* role() noexcept { return "Generic"; }
    void reset_transient() noexcept {}
private:
    NodeHandle handle_;
};
```

`tk_dnd` 没有 `begin_drag` / `accept_drop` / `on_drag_enter`；`svg_paint` 没有 `path` / `fill` / `paint`。**实测：130 个文件中公开方法数最大值为 2，`reset_transient` 出现在 130 个里，`tier()` 全部返回 `'A'`，`role()` 全部 `"Generic"`。**

⇒ 这一层是**能力清单已生成、能力本身为零**。它有 `registered_name`，所以会被任何"数组件"的脚本数进去。

**误判三：以为 `canvas::Canvas` 是抽象接口。实际上它是具体类，直接持有 `CellBuffer`。**

```cpp
// canvas/canvas.hpp
class Canvas {                    // 没有 virtual，不是基类
public:
    bool put(Point p, char32_t cp, const Style& = {}) noexcept;
    void fill_rect(Rect, char32_t, const Style&) noexcept;
    void draw_line(Point, Point, char32_t, const Style&) noexcept;
    void draw_polyline(const std::vector<Point>&, ...) noexcept;
    void draw_text(Point, std::string_view, const Style&) noexcept;
    CellBuffer to_buffer() const;
private:
    CellBuffer buffer_;           // ← 格画布，绑死在 CellBuffer 上
};
```

且 `widget/` 里**有 13 个文件直接 `#include "termchart/canvas/canvas.hpp"`**。

⇒ **这才是"分离"的真正入口**：widget 依赖的不是抽象，是**格画布这个具体实现**。它现在能在终端跑，一到 GUI 就没有对应的类可用——所以 GUI 侧才会绕开 widget，自己搞一条 `gui/scene_renderer`（Scene→Bitmap），只画图表、画不了控件。

#### 17.31.2 分界线：先抽口，再谈复用

```text
widget::Model                        ← 一份：值模型 / 状态机 / 键盘导航 / 提交语义 / 校验 / a11y
   │  只认 Surface，且不许出现 Pixel / "格" 的度量
   ↓
canvas::Surface（新增抽象接口）        ← 本次唯一要"新造"的东西
   ├─ CellSurface  : Surface  → CellBuffer → 终端      （由现 canvas::Canvas 改名/适配）
   ├─ PixelSurface : Surface  → Bitmap     → GUI 窗口  （由 tk 38 个壳填肉后接上）
   ├─ VectorSurface: Surface  → SVG        （已有 backend/vector）
   └─ CanvasSurface: Surface  → web <canvas>（由 web/canvas_paint 填肉后接上）
```

**关键**：`widget` 依赖的从 `canvas::Canvas`（具体）换成 `canvas::Surface`（抽象）。这一步不做，后面填多少壳都还是两套控件。

度量从外部注入（`CellMetrics{cell_w, cell_h}` / `PixelMetrics{dpi}`），布局算法只收矩形尺寸——**格子本质是等分矩形网格，`cell_w × cell_h` 就是个缩放因子**，布局代码一个字符不用改。

#### 17.31.3 能力位矩阵：12 项 × 2 档，每格必填

多出来的只能是**渲染能力**，且 TUI 侧必须写明**降级成什么**，不许写"不支持"了事。

| # | GUI 增强能力（渲染侧） | TUI 侧的写法 | 判定 |
|---|---|---|---|
| 1 | 亚格拖动（拖到 3.72） | ⤵ 整格步进（←/→ 每次 1 单位），**对外报的仍是整格** | 降级 |
| 2 | 真悬停预览（不点即预览） | ✅ 原生（SGR 1006 上报格坐标 + 焦点合成） | 原生 |
| 3 | shift+click 范围选 / ctrl+click 加选 | ⤵ 键盘锚点（Space 打锚 + 方向扩选） | 降级 |
| 4 | 按内容自适应列宽（可非整数） | ⤵ 整数列向上取整 | 降级 |
| 5 | 任意角度旋转 | ⤵ 90° 步进 + 盲文点阵近似 45° | 降级 |
| 6 | 渐变填充 / alpha 混合 | ⤵ 256/truecolor 最近色平涂（量化口径见 §17.24.10） | 降级 |
| 7 | 可变字宽富文本 | ⤵ 等宽 + SGR 属性 | 降级 |
| 8 | 拖拽重排（drag & drop） | ⤵ 两步式（标记 → 移动 → 放下） | 降级 |
| 9 | 亚格平滑滚动 | ⤵ 整格滚动；内部累积亚格，**对外仍报整格位移** | 降级 |
| 10 | IME 候选框 | ⛔ N/A —— 候选窗是系统级窗口，**格画布物理上给不了**；GUI 侧由 `tk_ime` / `web/ime` 填肉后提供 | 降级（单侧） |
| 11 | 富格式剪贴板 | ⤵ 纯文本 | 降级 |
| 12 | 系统级 popup（可超出窗口） | ⤵ 裁剪在画布内的浮层 + 贴边翻向 | 降级 |

12 条里 1 原生 / 11 降级（#10 只在 GUI 侧能原生，TUI 侧 N/A）。**多出来的全部是渲染精度**，没有一条是"TUI 做不到的语义"。

**#9 是这套设计的试金石**：语义单位若是"格"，GUI 滚 8px 就与语义不符；正确做法是 **GUI 内部累积亚格、对外报的仍是整格数**——两边语义日志还是 identical，只有绘制不同。

#### 17.31.4 验收：语义日志对拍

```text
同一份 fixture（脚本化输入事件序列）
   × 2 个 Surface（CellSurface / PixelSurface）
   → 两份语义事件日志（值变化、状态迁移、提交、校验错误码）
   → 必须逐字节相同
```

事件只是 `Model` 的输出，与绘制无关——**像素上不一样、日志必须一样**。这条能落地，"一份语义"才不是口号。

#### 17.31.5 四条 grep 门禁（可直接进 tools/）

```text
1. widget/ 里 #include "termchart/(term|backend|gui)/"             必须 = 0   ← 现已通过
2. widget/ 里出现 Pixel/pixel、gui::、tk:: 标识符（注释除外）       必须 = 0   ← 最狠
3. gui/ 里 #include "termchart/widget/"                             必须 = 0
4. 抽口完成后：widget/ 里 #include "termchart/canvas/canvas.hpp"    必须 = 0
   （只能 include canvas/surface.hpp）——现在是 13 个文件，是本节最该还的债
```

第 2 条最狠：**`widget::Model` 里一旦出现 `if (is_pixel())` 去分叉语义，就已经在造第二套控件了**，不必等它 include 谁。

#### 17.31.6 空壳审计：130 个壳是"反偷懒"最硬的样本

这一层的问题不是"没写"，是**写了 130 个头文件、名字全对、一个业务方法都没有**。它比"没做"更危险，原因有三：

| 危险 | 具体表现 |
|---|---|
| **scripts 会数错** | `capdesc stats` 按 `registered_name` 数组件，会数出 **130 个"已实现组件"**，而实际能力是 0 |
| **文档会照着它写** | 本节上一版就是这么错的：我按目录名写"GUI 有窗口后端/事件循环/控件"，其实那些文件里没有 `window.show()` |
| **排期会照它排** | 壳看似 80% 完成（文件都在），真实是 0%，落差在最后一刻才暴露 |

**新增门禁（进 `tools/`，与 §17.30.4 三条并列，编号第 4 条）**：

```text
4. 声明—实现对账：每个 *.hpp 里的公开方法，必须在 src/ 有对应定义
   实现口径：grep 方法名 in src/ 命中数 > 0
   违规判定：头文件方法数 ≥ 2 且 src/ 命中 = 0  → 红灯"空壳"
   现状基线：backend/adapter/ 130 个文件，全部红灯（src/backend/adapter/ 不存在）
```

**并且改一条旧纪律**：§21.8 的"对外数字必须由 `capdesc stats` 生成、人工数字 fail"要加补丁——**`capdesc stats` 只数"有实现的方法"，不数 `registered_name`**。否则脚本本身就成了注水源。

#### 17.31.7 本节的账

| 项 | 值 |
|---|---|
| 已有壳 | **130 个 / 5,980 行 / 0 实现**（tk 38、web 42、ansi 21、png 17、headless 12） |
| GUI 轴 | **160 项**（照 38 个 tk 壳填肉，每壳约 4 项） |
| Web 轴 | **220 项**（照 42 个 web 壳填肉，每壳约 5 项） |
| 新造的东西 | **只有 `canvas::Surface` 一个抽象 + 两个适配（CellSurface 现成、PixelSurface 新增约 1,200 行）** |
| 控件增量 | **0 项 0 行**（控件已有，只换 Surface） |
| 填肉成本 | 80 壳 × 150–250 行 = **12k–20k 行**（比"从零设计"低，因为接口与命名已定） |
| 百级合计 | 17 条 → **3,943–4,043**（UI 组件按 211 计） |
| 全库总计 | **约 12,401–13,101 项** |
| 本体行数 | **约 393k–406k**（含 GUI/Web 两轴后——错误清单 B9） |

**一条纪律**：填肉时**不许改壳的 `registered_name`**（改名等于绕开对账），也不许把壳删掉换成"一个万能类"——80 个壳就是 80 个验收单元，合并了就退化成 G1 胶水。

---

### 17.32 缺陷与空壳总账（2027-01-02 全库实扫）

**为什么单开一节**：前面各节的漏洞是"顺手记在某一节里"的（§17.24.12 记媒体六条、§21 记防雷）。但这次实扫发现的问题**跨 9 个顶层目录、236 个文件**，散记在任何一节都会被漏掉。所以这里做一张总账：**凡是"名字在、东西不在"的，全部登记**。

扫描方法（可复现）：

```text
标记法：hpp 里含 registered_name() 的 = 一个"注册组件"
业务方法：排除 handle / registered_name / concept_tag / tier / role / reset_transient 后的方法
纯壳判定：业务方法数 == 0，或 业务方法名在 src/ 全域标识符集合中命中数 == 0
```

---

#### 17.32.1 总账：447 个注册组件，236 个是纯壳

| 目录 | 文件 | 行 | 业务方法 | 纯壳 | 判定 |
|---|---:|---:|---:|---:|---|
| `backend/adapter/web` | 42 | 1,974 | 0 | **42** | 全壳 |
| `widget/form` | 42 | 2,420 | 252 | 0 | **真实现** |
| `backend/adapter/tk` | 38 | 1,786 | 0 | **38** | 全壳 |
| `network` | 34 | 1,598 | 0 | **34** | 全壳 |
| `backend/web`（非 adapter） | 33 | 1,551 | 0 | **33** | 全壳 |
| `widget/data` | 33 | 1,881 | 198 | 0 | **真实现** |
| `widget/text` | 27 | 1,545 | 162 | 0 | **真实现** |
| `widget/nav` | 22 | 1,254 | 132 | 0 | **真实现** |
| `backend/adapter/ansi` | 21 | 987 | 0 | **21** | 全壳 |
| `widget/devtools` | 21 | 1,197 | 126 | 0 | **真实现** |
| `widget/overlay` | 21 | 1,197 | 126 | 0 | **真实现** |
| `widget/chart` | 18 | 1,026 | 108 | 0 | **真实现** |
| `backend/adapter/png` | 17 | 799 | 0 | **17** | 全壳 |
| `app/window` | 13 | 611 | 0 | **13** | 全壳 |
| `widget/layout` | 13 | 741 | 78 | 0 | **真实现** |
| `backend/adapter/headless` | 12 | 564 | 0 | **12** | 全壳 |
| `backend/host` | 10 | 470 | 0 | **10** | 全壳 |
| `widget/atom` | 9 | 513 | 54 | 0 | **真实现** |
| `layout/core` | 8 | 376 | 0 | **8** | 全壳 |
| `interaction` | 5 | 235 | 0 | **5** | 全壳 |
| `app/command` | 2 | 94 | 0 | **2** | 全壳 |
| `widget/a11y` | 2 | 114 | 12 | 0 | **真实现** |
| `widget/core` | 2 | 142 | 13 | 0 | **真实现** |
| `math/motion_curve` | 1 | 47 | 0 | **1** | 全壳 |
| `widget/node_arena` | 1 | 288 | 38 | 0 | **真实现** |
| **合计** | **447** | **23,410** | **1,299** | **236** | — |

**v0.5i 更正（见 §17.33）**：上表"真实现"一栏的 211 个 `widget/*` 组件，实为**转发壳**——业务方法体全是 `behavior_.xxx()` 一行，真逻辑只有 `widget/behaviors.hpp` 的 515 行 / 8 个 Behavior。所以"211 个真实现"应读作"**211 个壳包着 8 个行为模式**"。

**这张表最重要的两件事**：

1. **`widget/` 那 211 个是真写的**（1,299 个业务方法，`src/` 有定义），所以"UI 组件"这条轴有底子。
2. **236 个纯壳横跨 9 个顶层目录**，其中 **`layout/core` 8 个（flex / constraint / measure / intrinsic_size / baseline_align / breakpoint / container_query / layout_cache）和 `interaction` 5 个（keymap / key_chord / keymap_presets / chord_timeout / repeat_last）是 TUI 的核心能力**——这不是"GUI 缺东西"，是**库的基础层也是壳**。

#### 17.32.2 236 个纯壳逐文件清单

模板铁证：**236 个文件全部 46–47 行，注释第一行写着"手工填实"，正文却只有 6 个 getter**。同一份模板只换了名字、`concept_tag`、`tier`。

```cpp
// 每一个壳的全部内容（以 layout/core/flex.hpp 为例，逐字如此）
// @concept C-09
// flex.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：flex 端口/基建组件，持句柄与语义契约，零 widget 依赖。
class FlexComponent final {
public:
    explicit constexpr FlexComponent(::termchart::NodeHandle handle) noexcept : handle_(handle) {}
    [[nodiscard]] constexpr ::termchart::NodeHandle handle() const noexcept { return handle_; }
    [[nodiscard]] static constexpr const char* registered_name() noexcept { return "flex"; }
    [[nodiscard]] static constexpr const char* concept_tag() noexcept { return "C-09"; }
    [[nodiscard]] static constexpr char tier() noexcept { return 'A'; }
    [[nodiscard]] static constexpr const char* role() noexcept { return "Generic"; }
    void reset_transient() noexcept {}
private:
    ::termchart::NodeHandle handle_;
};
```

**`flex` 没有 `direction` / `wrap` / `justify` / `align` / `gap` / `grow`；`keymap` 没有 `bind` / `lookup`；`retry` 没有 `attempt` / `backoff`；`degrade` 没有 `negotiate` / `fallback`。**

**GUI（Tk 后端）（38 个壳，1786 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `native_surface.hpp` | `NativeSurfaceComponent` | `native_surface` | 47 |
| `surface.hpp` | `SurfaceComponent` | `surface` | 47 |
| `tk_canvas.hpp` | `TkCanvasComponent` | `tk_canvas` | 47 |
| `tk_clipboard.hpp` | `TkClipboardComponent` | `tk_clipboard` | 47 |
| `tk_cursor.hpp` | `TkCursorComponent` | `tk_cursor` | 47 |
| `tk_dialog.hpp` | `TkDialogComponent` | `tk_dialog` | 47 |
| `tk_dispatch.hpp` | `TkDispatchComponent` | `tk_dispatch` | 47 |
| `tk_dnd.hpp` | `TkDndComponent` | `tk_dnd` | 47 |
| `tk_dpi.hpp` | `TkDpiComponent` | `tk_dpi` | 47 |
| `tk_draw.hpp` | `TkDrawComponent` | `tk_draw` | 47 |
| `tk_event_map.hpp` | `TkEventMapComponent` | `tk_event_map` | 47 |
| `tk_focus.hpp` | `TkFocusComponent` | `tk_focus` | 47 |
| `tk_font.hpp` | `TkFontComponent` | `tk_font` | 47 |
| `tk_graphics.hpp` | `TkGraphicsComponent` | `tk_graphics` | 47 |
| `tk_icon.hpp` | `TkIconComponent` | `tk_icon` | 47 |
| `tk_idle.hpp` | `TkIdleComponent` | `tk_idle` | 47 |
| `tk_image.hpp` | `TkImageComponent` | `tk_image` | 47 |
| `tk_ime.hpp` | `TkImeComponent` | `tk_ime` | 47 |
| `tk_key.hpp` | `TkKeyComponent` | `tk_key` | 47 |
| `tk_layout.hpp` | `TkLayoutComponent` | `tk_layout` | 47 |
| `tk_loop.hpp` | `TkLoopComponent` | `tk_loop` | 47 |
| `tk_measure.hpp` | `TkMeasureComponent` | `tk_measure` | 47 |
| `tk_menu.hpp` | `TkMenuComponent` | `tk_menu` | 47 |
| `tk_notify.hpp` | `TkNotifyComponent` | `tk_notify` | 47 |
| `tk_pixmap.hpp` | `TkPixmapComponent` | `tk_pixmap` | 47 |
| `tk_pointer.hpp` | `TkPointerComponent` | `tk_pointer` | 47 |
| `tk_scrollbar.hpp` | `TkScrollbarComponent` | `tk_scrollbar` | 47 |
| `tk_session.hpp` | `TkSessionComponent` | `tk_session` | 47 |
| `tk_shortcut.hpp` | `TkShortcutComponent` | `tk_shortcut` | 47 |
| `tk_style.hpp` | `TkStyleComponent` | `tk_style` | 47 |
| `tk_text.hpp` | `TkTextComponent` | `tk_text` | 47 |
| `tk_theme.hpp` | `TkThemeComponent` | `tk_theme` | 47 |
| `tk_timer.hpp` | `TkTimerComponent` | `tk_timer` | 47 |
| `tk_titlebar.hpp` | `TkTitlebarComponent` | `tk_titlebar` | 47 |
| `tk_tray.hpp` | `TkTrayComponent` | `tk_tray` | 47 |
| `tk_wheel.hpp` | `TkWheelComponent` | `tk_wheel` | 47 |
| `tk_widget.hpp` | `TkWidgetComponent` | `tk_widget` | 47 |
| `window.hpp` | `WindowComponent` | `window` | 47 |

**网页（canvas/DOM 适配）（42 个壳，1974 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `a11y_inject.hpp` | `A11yInjectComponent` | `a11y_inject` | 47 |
| `animation_frame.hpp` | `AnimationFrameComponent` | `animation_frame` | 47 |
| `aria_map.hpp` | `AriaMapComponent` | `aria_map` | 47 |
| `canvas_paint.hpp` | `CanvasPaintComponent` | `canvas_paint` | 47 |
| `clipboard.hpp` | `ClipboardComponent` | `clipboard` | 47 |
| `console_bridge.hpp` | `ConsoleBridgeComponent` | `console_bridge` | 47 |
| `css_vars.hpp` | `CssVarsComponent` | `css_vars` | 47 |
| `cursor_style.hpp` | `CursorStyleComponent` | `cursor_style` | 47 |
| `deeplink.hpp` | `DeeplinkComponent` | `deeplink` | 47 |
| `dom_patch.hpp` | `DomPatchComponent` | `dom_patch` | 47 |
| `drag.hpp` | `DragComponent` | `drag` | 47 |
| `drop.hpp` | `DropComponent` | `drop` | 47 |
| `error_overlay.hpp` | `ErrorOverlayComponent` | `error_overlay` | 47 |
| `export_hooks.hpp` | `ExportHooksComponent` | `export_hooks` | 47 |
| `focus.hpp` | `FocusComponent` | `focus` | 47 |
| `font_metrics.hpp` | `FontMetricsComponent` | `font_metrics` | 47 |
| `grapheme_map.hpp` | `GraphemeMapComponent` | `grapheme_map` | 47 |
| `history_sync.hpp` | `HistorySyncComponent` | `history_sync` | 47 |
| `hit_test.hpp` | `HitTestComponent` | `hit_test` | 47 |
| `hydration.hpp` | `HydrationComponent` | `hydration` | 47 |
| `idle.hpp` | `IdleComponent` | `idle` | 47 |
| `ime.hpp` | `ImeComponent` | `ime` | 47 |
| `intersection.hpp` | `IntersectionComponent` | `intersection` | 47 |
| `keyboard.hpp` | `KeyboardComponent` | `keyboard` | 47 |
| `measure.hpp` | `MeasureComponent` | `measure` | 47 |
| `perf_marks.hpp` | `PerfMarksComponent` | `perf_marks` | 47 |
| `pointer.hpp` | `PointerComponent` | `pointer` | 47 |
| `portal.hpp` | `PortalComponent` | `portal` | 47 |
| `print.hpp` | `PrintComponent` | `print` | 47 |
| `resize_observe.hpp` | `ResizeObserveComponent` | `resize_observe` | 47 |
| `router_sync.hpp` | `RouterSyncComponent` | `router_sync` | 47 |
| `scroll.hpp` | `ScrollComponent` | `scroll` | 47 |
| `selection.hpp` | `SelectionComponent` | `selection` | 47 |
| `surface.hpp` | `SurfaceComponent` | `surface` | 47 |
| `suspense.hpp` | `SuspenseComponent` | `suspense` | 47 |
| `svg_paint.hpp` | `SvgPaintComponent` | `svg_paint` | 47 |
| `text_wrap.hpp` | `TextWrapComponent` | `text_wrap` | 47 |
| `theme_vars.hpp` | `ThemeVarsComponent` | `theme_vars` | 47 |
| `touch.hpp` | `TouchComponent` | `touch` | 47 |
| `virtual_scroll.hpp` | `VirtualScrollComponent` | `virtual_scroll` | 47 |
| `visibility.hpp` | `VisibilityComponent` | `visibility` | 47 |
| `wheel.hpp` | `WheelComponent` | `wheel` | 47 |

**终端 ANSI（21 个壳，987 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `alter_screen.hpp` | `AlterScreenComponent` | `alter_screen` | 47 |
| `box_drawing.hpp` | `BoxDrawingComponent` | `box_drawing` | 47 |
| `braille_canvas.hpp` | `BrailleCanvasComponent` | `braille_canvas` | 47 |
| `char_frame.hpp` | `CharFrameComponent` | `char_frame` | 47 |
| `color_quantize.hpp` | `ColorQuantizeComponent` | `color_quantize` | 47 |
| `cursor.hpp` | `CursorComponent` | `cursor` | 47 |
| `damage_flush.hpp` | `DamageFlushComponent` | `damage_flush` | 47 |
| `double_buffer.hpp` | `DoubleBufferComponent` | `double_buffer` | 47 |
| `draw_fill.hpp` | `DrawFillComponent` | `draw_fill` | 47 |
| `draw_line.hpp` | `DrawLineComponent` | `draw_line` | 47 |
| `draw_text.hpp` | `DrawTextComponent` | `draw_text` | 47 |
| `focus_report.hpp` | `FocusReportComponent` | `focus_report` | 47 |
| `image_fallback.hpp` | `ImageFallbackComponent` | `image_fallback` | 47 |
| `keymap_ansi.hpp` | `KeymapAnsiComponent` | `keymap_ansi` | 47 |
| `mouse_report.hpp` | `MouseReportComponent` | `mouse_report` | 47 |
| `paste_bracket.hpp` | `PasteBracketComponent` | `paste_bracket` | 47 |
| `refresh_policy.hpp` | `RefreshPolicyComponent` | `refresh_policy` | 47 |
| `resize_handler.hpp` | `ResizeHandlerComponent` | `resize_handler` | 47 |
| `size_probe.hpp` | `SizeProbeComponent` | `size_probe` | 47 |
| `surface.hpp` | `SurfaceComponent` | `surface` | 47 |
| `title.hpp` | `TitleComponent` | `title` | 47 |

**位图 PNG（17 个壳，799 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `antialias.hpp` | `AntialiasComponent` | `antialias` | 47 |
| `blend.hpp` | `BlendComponent` | `blend` | 47 |
| `clip_mask.hpp` | `ClipMaskComponent` | `clip_mask` | 47 |
| `dither.hpp` | `DitherComponent` | `dither` | 47 |
| `dpi.hpp` | `DpiComponent` | `dpi` | 47 |
| `font_resolve.hpp` | `FontResolveComponent` | `font_resolve` | 47 |
| `gamma.hpp` | `GammaComponent` | `gamma` | 47 |
| `glyph_raster.hpp` | `GlyphRasterComponent` | `glyph_raster` | 47 |
| `hinting.hpp` | `HintingComponent` | `hinting` | 47 |
| `line_raster.hpp` | `LineRasterComponent` | `line_raster` | 47 |
| `painter.hpp` | `PainterComponent` | `painter` | 47 |
| `path_fill.hpp` | `PathFillComponent` | `path_fill` | 47 |
| `png_colormap.hpp` | `PngColormapComponent` | `png_colormap` | 47 |
| `png_scale.hpp` | `PngScaleComponent` | `png_scale` | 47 |
| `snapshot_hook.hpp` | `SnapshotHookComponent` | `snapshot_hook` | 47 |
| `surface.hpp` | `SurfaceComponent` | `surface` | 47 |
| `text_layout.hpp` | `TextLayoutComponent` | `text_layout` | 47 |

**无头测试（12 个壳，564 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `assert_hooks.hpp` | `AssertHooksComponent` | `assert_hooks` | 47 |
| `caps_override.hpp` | `CapsOverrideComponent` | `caps_override` | 47 |
| `diff_hook.hpp` | `DiffHookComponent` | `diff_hook` | 47 |
| `fake_clock_bridge.hpp` | `FakeClockBridgeComponent` | `fake_clock_bridge` | 47 |
| `fake_input.hpp` | `FakeInputComponent` | `fake_input` | 47 |
| `frame_capture.hpp` | `FrameCaptureComponent` | `frame_capture` | 47 |
| `golden_writer.hpp` | `GoldenWriterComponent` | `golden_writer` | 47 |
| `locale_fix.hpp` | `LocaleFixComponent` | `locale_fix` | 47 |
| `matrix_runner.hpp` | `MatrixRunnerComponent` | `matrix_runner` | 47 |
| `report.hpp` | `ReportComponent` | `report` | 47 |
| `seed_fix.hpp` | `SeedFixComponent` | `seed_fix` | 47 |
| `surface.hpp` | `SurfaceComponent` | `surface` | 47 |

**网页运行时（非 adapter）（33 个壳，1551 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `animation_scheduler.hpp` | `AnimationSchedulerComponent` | `animation_scheduler` | 47 |
| `asset_cache.hpp` | `AssetCacheComponent` | `asset_cache` | 47 |
| `clipboard_export.hpp` | `ClipboardExportComponent` | `clipboard_export` | 47 |
| `clipboard_import.hpp` | `ClipboardImportComponent` | `clipboard_import` | 47 |
| `crypto.hpp` | `CryptoComponent` | `crypto` | 47 |
| `csp.hpp` | `CspComponent` | `csp` | 47 |
| `csrf.hpp` | `CsrfComponent` | `csrf` | 47 |
| `dom_bridge.hpp` | `DomBridgeComponent` | `dom_bridge` | 47 |
| `download_mgr.hpp` | `DownloadMgrComponent` | `download_mgr` | 47 |
| `embed_code.hpp` | `EmbedCodeComponent` | `embed_code` | 47 |
| `export.hpp` | `ExportComponent` | `export` | 47 |
| `html_snapshot.hpp` | `HtmlSnapshotComponent` | `html_snapshot` | 47 |
| `incremental.hpp` | `IncrementalComponent` | `incremental` | 47 |
| `json_state.hpp` | `JsonStateComponent` | `json_state` | 47 |
| `layout_measure.hpp` | `LayoutMeasureComponent` | `layout_measure` | 47 |
| `memory_bridge.hpp` | `MemoryBridgeComponent` | `memory_bridge` | 47 |
| `module_loader.hpp` | `ModuleLoaderComponent` | `module_loader` | 47 |
| `offscreen_canvas.hpp` | `OffscreenCanvasComponent` | `offscreen_canvas` | 47 |
| `origin_check.hpp` | `OriginCheckComponent` | `origin_check` | 47 |
| `pdf_stub.hpp` | `PdfStubComponent` | `pdf_stub` | 47 |
| `permission_prompt.hpp` | `PermissionPromptComponent` | `permission_prompt` | 47 |
| `png_export.hpp` | `PngExportComponent` | `png_export` | 47 |
| `runtime.hpp` | `RuntimeComponent` | `runtime` | 47 |
| `sandbox_origin.hpp` | `SandboxOriginComponent` | `sandbox_origin` | 47 |
| `scroll_observer.hpp` | `ScrollObserverComponent` | `scroll_observer` | 47 |
| `secure_storage.hpp` | `SecureStorageComponent` | `secure_storage` | 47 |
| `security.hpp` | `SecurityComponent` | `security` | 47 |
| `share_link.hpp` | `ShareLinkComponent` | `share_link` | 47 |
| `shim.hpp` | `ShimComponent` | `shim` | 47 |
| `storage_quota.hpp` | `StorageQuotaComponent` | `storage_quota` | 47 |
| `svg_export.hpp` | `SvgExportComponent` | `svg_export` | 47 |
| `trust_policy.hpp` | `TrustPolicyComponent` | `trust_policy` | 47 |
| `worker_bridge.hpp` | `WorkerBridgeComponent` | `worker_bridge` | 47 |

**网络协议（34 个壳，1598 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `abort.hpp` | `AbortComponent` | `abort` | 47 |
| `ack.hpp` | `AckComponent` | `ack` | 47 |
| `backpressure.hpp` | `BackpressureComponent` | `backpressure` | 47 |
| `batch.hpp` | `BatchComponent` | `batch` | 47 |
| `channel.hpp` | `ChannelComponent` | `channel` | 47 |
| `codec.hpp` | `CodecComponent` | `codec` | 47 |
| `correlation.hpp` | `CorrelationComponent` | `correlation` | 47 |
| `deserialize.hpp` | `DeserializeComponent` | `deserialize` | 47 |
| `dispatch.hpp` | `DispatchComponent` | `dispatch` | 47 |
| `envelope.hpp` | `EnvelopeComponent` | `envelope` | 47 |
| `error_frame.hpp` | `ErrorFrameComponent` | `error_frame` | 47 |
| `flush.hpp` | `FlushComponent` | `flush` | 47 |
| `framing.hpp` | `FramingComponent` | `framing` | 47 |
| `handshake.hpp` | `HandshakeComponent` | `handshake` | 47 |
| `heartbeat.hpp` | `HeartbeatComponent` | `heartbeat` | 47 |
| `inbox.hpp` | `InboxComponent` | `inbox` | 47 |
| `message.hpp` | `MessageComponent` | `message` | 47 |
| `multiplex.hpp` | `MultiplexComponent` | `multiplex` | 47 |
| `nack.hpp` | `NackComponent` | `nack` | 47 |
| `outbox.hpp` | `OutboxComponent` | `outbox` | 47 |
| `protocol.hpp` | `ProtocolComponent` | `protocol` | 47 |
| `publish.hpp` | `PublishComponent` | `publish` | 47 |
| `queue.hpp` | `QueueComponent` | `queue` | 47 |
| `reconnect.hpp` | `ReconnectComponent` | `reconnect` | 47 |
| `retry.hpp` | `RetryComponent` | `retry` | 47 |
| `route.hpp` | `RouteComponent` | `route` | 47 |
| `schema.hpp` | `SchemaComponent` | `schema` | 47 |
| `serialize.hpp` | `SerializeComponent` | `serialize` | 47 |
| `session_token.hpp` | `SessionTokenComponent` | `session_token` | 47 |
| `stream.hpp` | `StreamComponent` | `stream` | 47 |
| `subscribe.hpp` | `SubscribeComponent` | `subscribe` | 47 |
| `transport.hpp` | `TransportComponent` | `transport` | 47 |
| `versioned.hpp` | `VersionedComponent` | `versioned` | 47 |
| `wire_format.hpp` | `WireFormatComponent` | `wire_format` | 47 |

**窗口/分栏（13 个壳，611 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `floating_window.hpp` | `FloatingWindowComponent` | `floating_window` | 47 |
| `fullscreen.hpp` | `FullscreenComponent` | `fullscreen` | 47 |
| `layout_preset.hpp` | `LayoutPresetComponent` | `layout_preset` | 47 |
| `overlay_stack.hpp` | `OverlayStackComponent` | `overlay_stack` | 47 |
| `pane.hpp` | `PaneComponent` | `pane` | 47 |
| `pane_drag.hpp` | `PaneDragComponent` | `pane_drag` | 47 |
| `pane_resize.hpp` | `PaneResizeComponent` | `pane_resize` | 47 |
| `splitter_tree.hpp` | `SplitterTreeComponent` | `splitter_tree` | 47 |
| `tab_group.hpp` | `TabGroupComponent` | `tab_group` | 47 |
| `title_bar.hpp` | `TitleBarComponent` | `title_bar` | 47 |
| `window.hpp` | `WindowComponent` | `window` | 47 |
| `window_manager.hpp` | `WindowManagerComponent` | `window_manager` | 47 |
| `zoom_level.hpp` | `ZoomLevelComponent` | `zoom_level` | 47 |

**宿主能力协商（10 个壳，470 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `a11y_sink.hpp` | `A11ySinkComponent` | `a11y_sink` | 47 |
| `capability.hpp` | `CapabilityComponent` | `capability` | 47 |
| `clipboard_port.hpp` | `ClipboardPortComponent` | `clipboard_port` | 47 |
| `clock.hpp` | `ClockComponent` | `clock` | 47 |
| `degrade.hpp` | `DegradeComponent` | `degrade` | 47 |
| `file_dialog.hpp` | `FileDialogComponent` | `file_dialog` | 47 |
| `input_source.hpp` | `InputSourceComponent` | `input_source` | 47 |
| `negotiate.hpp` | `NegotiateComponent` | `negotiate` | 47 |
| `surface.hpp` | `SurfaceComponent` | `surface` | 47 |
| `target_matrix.hpp` | `TargetMatrixComponent` | `target_matrix` | 47 |

**布局内核（8 个壳，376 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `baseline_align.hpp` | `BaselineAlignComponent` | `baseline_align` | 47 |
| `breakpoint.hpp` | `BreakpointComponent` | `breakpoint` | 47 |
| `constraint.hpp` | `ConstraintComponent` | `constraint` | 47 |
| `container_query.hpp` | `ContainerQueryComponent` | `container_query` | 47 |
| `flex.hpp` | `FlexComponent` | `flex` | 47 |
| `intrinsic_size.hpp` | `IntrinsicSizeComponent` | `intrinsic_size` | 47 |
| `layout_cache.hpp` | `LayoutCacheComponent` | `layout_cache` | 47 |
| `measure.hpp` | `MeasureComponent` | `measure` | 47 |

**键位与手势（5 个壳，235 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `chord_timeout.hpp` | `ChordTimeoutComponent` | `chord_timeout` | 47 |
| `key_chord.hpp` | `KeyChordComponent` | `key_chord` | 47 |
| `keymap.hpp` | `KeymapComponent` | `keymap` | 47 |
| `keymap_presets.hpp` | `KeymapPresetsComponent` | `keymap_presets` | 47 |
| `repeat_last.hpp` | `RepeatLastComponent` | `repeat_last` | 47 |

**命令面板（2 个壳，94 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `palette.hpp` | `PaletteComponent` | `palette` | 47 |
| `which_key.hpp` | `WhichKeyComponent` | `which_key` | 47 |

**数学（1 个壳，47 行）**

| 文件 | 壳类 | 注册名 | 行 |
|---|---|---|---:|
| `motion_curve.hpp` | `MotionCurveComponent` | `motion_curve` | 47 |

**各组要填的语义（这是填肉的施工要点，不是能力声明）**

| 组 | 壳数 | 这组真正要实现的语义 |
|---|---:|---|
| `backend/adapter/tk` | 38 | 见 §17.32.4 的 API 表：窗口生命周期、事件分发、DPI、焦点、DnD、IME、菜单、滚动条、托盘 |
| `backend/adapter/web` | 42 | canvas2d 绘制、SVG 绘制、DOM 增量补丁、a11y 注入、触摸/滚轮/虚拟滚动、可见性/交叉观察、路由与历史同步 |
| `backend/adapter/ansi` | 21 | 已实现的能力（光栅、量化、差分刷新）在 `raster/` 与 `backend/backend.cpp`，这 21 个壳是它们的**对外组件面**，要接上已有实现 |
| `backend/adapter/png` | 17 | 抗锯齿、混合、裁剪、抖动、DPI、字形光栅、gamma —— 实现散在 `raster/` 与 `media/`，这 17 个要接线 |
| `backend/adapter/headless` | 12 | 断言钩子、能力覆写、差分钩子、假时钟、假输入、帧捕获、golden 写出、矩阵运行器 —— **测试基建，最该先填** |
| `backend/web` | 33 | 运行时、模块加载、worker 桥、存储配额、CSP/CSRF/信任策略、分享链接、嵌入代码、PNG/SVG/PDF 导出、HTML 快照 |
| `network` | 34 | 重连、退避、心跳、多路复用、背压、批处理、关联、版本化、序列化 —— 真实通信在 `http.hpp`/`socket.hpp`/`tls/`（那三个是真实现），这 34 个是协议栈骨架 |
| `app/window` | 13 | 窗格、分栏树、拖拽、缩放、标签组、浮窗、全屏、叠层栈、标题栏、窗口管理器 —— TUI 多窗格的基础 |
| `backend/host` | 10 | 能力协商、降级、目标矩阵、剪贴板端口、文件对话框、输入源、a11y sink、时钟 —— **这是 §17.31 那张"12 项能力位矩阵"的落地处** |
| `layout/core` | 8 | flex 主轴分配/换行/间距/对齐、约束求解、固有尺寸、基线对齐、断点、容器查询、布局缓存 —— **TUI 布局的地基** |
| `interaction` | 5 | 键位绑定/查询、双键联合、前缀超时、重复上一条、预设键位表（vim/emacs/tmux） |
| `app/command` | 2 | 命令面板（模糊匹配 + 最近使用）、which-key（前缀提示） |
| `math/motion_curve` | 1 | 运动曲线族（与 §17.2 动画动词共用求值器） |

#### 17.32.3 连带结论变更（前几节的数字要改）

| 项 | 前文写的 | 实扫结果 | 处理 |
|---|---|---|---|
| UI 组件 | 180 | **211 个组件 / 1,299 个业务方法** | 改 **211**（并说明 180 是抽样、211 是全量） |
| GUI 轴 | 160 | 38 个壳 | 保持 160（38 壳 × 约 4 项） |
| Web 轴 | 220 | adapter/web 42 壳 + backend/web 33 壳 = **75 壳** | 保持 220，但注明"含 backend/web 33 个运行时壳" |
| 布局能力 | 未立轴 | **layout/core 8 壳 + widget/layout 13 个真组件** | 不立新轴：8 壳并入"§17.31 依赖链"，按壳填 |
| 网络协议 | 视为"已有 1,900 行" | **34 壳 + http/socket/tls 真实现** | 在 §17.24.11 注明"协议栈为壳，通信层为真" |

#### 17.32.4 35 个关键壳要实现的 API（施工图，非能力声明）

| 壳 | 必须长出的 API（缺一即未填） |
|---|---|
| `layout/core/flex` | `direction(row/column)` / `wrap(nowrap/wrap/wrap-reverse)` / `justify(start/end/center/between/around/evenly)` / `align_items` / `align_self` / `gap` / `basis` / `grow` / `shrink` / `order` / `min_max` |
| `layout/core/constraint` | `tight/loose/bounded/unbounded` 四态、`clamp`、`solve` |
| `layout/core/measure` | `measure(widget, constraint) → size`、缓存键、失败回退 |
| `layout/core/intrinsic_size` | `min_content` / `max_content` / `fit_content` |
| `layout/core/baseline_align` | 基线提取、行内混排对齐 |
| `layout/core/breakpoint` | 断点定义、命中、监听变更 |
| `layout/core/container_query` | 容器尺寸查询 → 条件子布局 |
| `layout/core/layout_cache` | 失效规则（尺寸/内容/样式三键） |
| `interaction/keymap` | `bind(chord, action)` / `unbind` / `lookup(context)` / 冲突检测 / 前缀树 |
| `interaction/key_chord` | 修饰键组合解析、跨平台修饰差异（Cmd/Ctrl/Super） |
| `interaction/keymap_presets` | vim / emacs / tmux / vscode 四套预设表 |
| `interaction/chord_timeout` | 前缀超时（默认 1000ms）、超时后回退为独立键 |
| `interaction/repeat_last` | `.` 语义、可重放动作的判定 |
| `network/retry` | `attempt` / `backoff(exponential+jitter)` / `max_attempts` / 可重试判定 |
| `network/reconnect` | 状态机（idle→connecting→open→closing）、抖动、会话恢复 |
| `network/heartbeat` | 周期 ping、超时判定、双向探活 |
| `network/multiplex` | 流 id 分配、并发上限、公平调度 |
| `network/backpressure` | 水位线、暂停/恢复、丢弃策略 |
| `backend/host/capability` | 能力位集合（真彩/鼠标/剪贴板/图片协议/Unicode 宽度…） |
| `backend/host/degrade` | 能力缺失时的降级路径（与 §17.31 的 12 项矩阵一一对应） |
| `backend/host/negotiate` | 启动握手、版本协商、失败 fail-loud |
| `backend/host/target_matrix` | 目标（终端型号 × 协议 × 色深）矩阵与兼容断言 |
| `app/window/pane` | 分割、比例、最小尺寸、焦点传递 |
| `app/window/splitter_tree` | 二叉/多叉分割树、拖拽调整、布局重算 |
| `app/window/pane_drag` | 拖拽换位、预览占位、取消回滚 |
| `app/window/tab_group` | 标签增删、溢出折叠、拖出成窗 |
| `app/window/floating_window` | 浮窗层级、贴边吸附、Z 序 |
| `app/window/window_manager` | 全局 Z 序、焦点栈、模态拦截 |
| `app/window/overlay_stack` | 叠层压栈/弹栈、遮罩、Esc 逐层关闭 |
| `app/window/zoom_level` | 缩放档位、缩放后的格/像素换算 |
| `app/command/palette` | 模糊匹配（fzf 级评分）、最近使用加权、预览面板 |
| `app/command/which_key` | 前缀展开、超时提示、自定义表格 |
| `math/motion_curve` | ease 曲线族求值、导数（供速度图用） |

**这 35 个是"填一条就多一层能力"的关键点**，其余 201 个壳按族归并（每组语义见 §17.32.2 的表）。

#### 17.32.5 其余已在册的漏洞（汇总，不新增）

| 编号 | 漏洞 | 出处 | 状态 |
|---|---|---|---|
| M-1…M-6 | 媒体轴六条（GIF 只编码不解码、decode_stb 只取首帧、WebP 编码体积反大、PNM 仅 P5/P6 等） | §17.24.12 | 待修 |
| D-1 | `canvas::Canvas` 非抽象，widget 13 文件绑死格画布 | §17.31.1 | 待修（抽 Surface） |
| D-2 | `capdesc stats` 数 `registered_name` 不数实现 → 会把 236 个壳数成 236 个能力 | §17.31.6 | 待修（改判定口径） |
| D-3 | `src/backend/adapter/` 目录不存在，130 个壳零实现 | §17.31.1 | 待修 |
| D-4 | `layout/core` / `interaction` 核心能力被壳化（13 个） | 本节 | 待修 |
| D-5 | `network` 协议栈 34 壳（通信层 `http/socket/tls` 为真实现） | 本节 | 待修 |
| D-6 | §17.5 的 i18n 仍写 96，未回改为 200 | §17.30.3 | 已标注"以 §17.30 为准" |
| D-7 | `stb_image.h` 7,988 行、`TERMCHART_HAVE_STB_IMAGE` 默认 OFF | §17.24.2 | 待定（B 方案下逐步自研替代） |
| D-8 | `canvas` 填充只有 `'█'`，半块/盲文仍等"阶段 7"接入 | `canvas/canvas.hpp` 头注释 | 待修 |
| D-9 | 15 个文件"声明 ≥4 且 ≥80% 方法在 `src/` 无定义"（`math/spatial3d` 3 个、`detail/unicode_tables`、`widget/node_arena`、`backend/host/embedded`、`math/shape/contour2d`、`layout/metrics`、`widget/style/scope`、`data/indexing/slice_spec`、`app/runtime` 2 个、`math/spatial4d/rotation4`、`math/random`、`app/diag/layout_stats`） | 本节实扫 | 待核（部分可能是 inline 实现或纯接口声明，需逐个确认） |

#### 17.32.6 新增三条纪律

```text
R-D1  组件登记制：任何 hpp 只要写了 registered_name()，它就是一个"对外可被数到的组件"，
      必须同时满足：① 至少 2 个业务方法；② src/ 有定义；③ golden 或 fixture 存在。
       三条缺一条 → 该组件不得进 capdesc 计数，且在 docs/design/ 记债。

R-D2  壳不许批量生成：模板产出的 46 行壳，一旦发现同类 ≥3 个且业务方法为 0，
      视为"声明式批量注水"，必须整组回填或整组删除，不许留着占目录。

R-D3  数字三源对账：对外任何"多少个组件/多少项能力"的数，
      必须同时给出 capdesc 方法数、src 定义数、golden 份数三个数，
      三者不一致就不许对外说。
```

**R-D3 是最狠的一条**：它把"对外数字必须由脚本生成"升级成"**必须由三个独立来源对上**"。因为这次实测证明——**单个脚本可以被壳骗过去**。

---

### 17.33 决定：移除 `termchart::kit` 命名空间（2027-01-02 用户定）

**用户原话**：「删了所有 kit 的那些，就是 kit 命名空间的那些代码全删了，我不需要。kit 命名空间就是废物，纯凑数。」

**本节把这个决定连同它的连坐结论一起写死**，因为它不是删 236 个文件那么简单——它会让"UI 组件 211"这条轴整条垮掉。

---

#### 17.33.1 实测：kit 是一套盖住真实现的"注册面"

| 指标 | 实测 |
|---|---|
| 含 `namespace termchart::kit` 的文件 | **680 个** |
| kit 子命名空间 | **38 个**（widget/form、widget/data、widget/text、app/doc、plugin、network、adapter/tk、adapter/web、layout/core、interaction…） |
| `core/node_handle.hpp` 被 include | **461 个文件** |
| 挂在 kit 下的 `*Component` 类 | **447 个 / 23,410 行** |

#### 17.33.2 铁证链：447 个组件全是壳，只是分两级

| 级别 | 数量 | 特征 | 证据 |
|---|---:|---|---|
| **空壳** | 236 | 业务方法 = 0，只有 6 个 getter | 46–47 行同一模板，注释写"手工填实"却空白 |
| **转发壳** | 211 | 业务方法全是 `behavior_.xxx()` 一行转发 | 见下方 `button.hpp` 全文 |
| **真正逻辑** | **8 个类 / 515 行** | `widget/behaviors.hpp` 的 8 个 `Behavior` 子类 | `Continuous / Discrete / Table / Tree / TextEdit / Chart / Push / Container` |

```cpp
// widget/form/button.hpp 的全部业务方法（211 个壳长这样）
void build(const BuildContext& ctx, Node& out) { behavior_.build(ctx, out); }
Size measure(const Constraints& c) const      { return behavior_.measure(c); }
KeyAction on_key(const KeyEvent& e) noexcept  { return behavior_.on_key(e); }
void set_text(std::string_view t)             { behavior_.set_text(t); }
void set_value(double v) noexcept             { behavior_.set_value(v); }
void set_selected(std::size_t i) noexcept     { behavior_.set_selected(i); }
```

**211 个组件的"1,299 个业务方法"全是这种转发，一行实现都没有。**

⇒ 换算关系：**211 × 58 行 = 12,238 行壳，包着 515 行真逻辑**。用户说"纯凑数"，数字上完全成立。

#### 17.33.3 连坐结论：UI 组件 211 项 → **8 项**

按 §17.29 的三问，逐个验：

| 判据 | 对 211 个组件的判定 |
|---|---|
| **符号问**：每项有自己的函数/命令/码位/表名吗？ | ❌ 211 个类共用 8 个 `behavior_.xxx()` 入口 |
| **golden 问**：每项 golden 是它自己的吗？ | ❌ 同一 Behavior 换 `WidgetContract`（role/label_source/has_measure/has_hit） |
| **删除问**：删掉 Button 这个组件，Checkbox 还在吗？ | ❌ **在**——因为两者的实现都在 `DiscreteBehavior` 里 |

**三问全不过 ⇒ 211 是参数枚举，真项是 8 个行为模式。**

所以 §17.29 里"新收 UI 组件 180 / 211"这条要**撤回**：

| 项 | 原口径 | 更正 |
|---|---|---|
| UI 组件 | 211（v0.5h） | **8**（Continuous / Discrete / Table / Tree / TextEdit / Chart / Push / Container） |
| 归属 | 百级轴 | **降为 G1 参数枚举**（组件名是可配的 `WidgetContract`，不进能力数） |
| 百级条数 | 17 条 | **16 条** |
| 百级合计 | 3,943–4,043 | **3,740**（−211 + 8；colormap 按已核 700 计——B10） |
| 全库总计 | 约 12,401–13,101 | **约 12,197–12,797** |

**这条更正的意义**：`UI 组件`曾是百级轴里项数第二大的（211），现在证明它一直是"一个 switch 里的 case"。如果没做这次实扫，它会带着 211 项进入对外数字。

#### 17.33.4 删除范围与顺序（顺序错会全库编译断）

**第一步：先迁出真类型（不能删）**

| 要迁出 | 内容 | 迁到 |
|---|---|---|
| `widget/behaviors.hpp`（515 行） | 8 个 Behavior 子类 | `termchart::widget` |
| `widget/core/component.hpp` | `Behavior` 基类、`Node`、`BuildContext`、`WidgetContract`、`Role`、`LabelSource` | `termchart::widget` |
| `widget/behavior.hpp` / `composition.hpp` | 行为接口、组合规则 | `termchart::widget` |
| `widget/node_arena.hpp`（288 行） | 节点池 | `termchart::widget` |
| `layout/metrics.hpp` | `Size` / `Constraints` | `termchart::layout` |
| `interaction` 里的 `KeyEvent` 等类型 | 事件结构 | `termchart::interaction` |
| `app/doc`、`app/config`、`app/diag`、`plugin` 下的**真实现** | 非 Component 的那些 | 各自的非 kit 命名空间 |

**第二步：删 447 个 `*Component` 文件**

- 236 个空壳：直接 `rm`
- 211 个转发壳：直接 `rm`（逻辑已在 behaviors 层，能力零损失）
- 连带 `core/node_handle.hpp`：若迁出后引用数归零则删，否则保留

**第三步：清构建与注册面**

- CMake 里所有 kit 相关 target / glob 规则
- 任何 `capdesc` / `stats` 脚本里对 `registered_name` 的采集（**这条必须改，否则删完会数出 0 个组件**）

#### 17.33.5 验收（四条，可机检）

```text
1. grep -rc "termchart::kit" include/ src/ tests/ tools/  → 必须 0
2. grep -rc "core/node_handle.hpp"                       → 归零或仅剩真用途
3. CMake 配置里不存在 kit 相关 target / glob
4. 编译 + 全量 golden 通过（证明删的是壳不是能力）
```

**第 4 条是唯一真正证明"删掉不损失能力"的方式**：before/after 两轮全量 golden 必须一致。如果 golden 掉了，说明删到真逻辑了。

#### 17.33.6 连带要改的对外口径

| 口径 | 改法 |
|---|---|
| "多少组件" | **不再以 `registered_name` 计数**。改为"多少个 Behavior 模式 + 多少份 golden" |
| `capdesc stats` | 采集源从 `registered_name()` 改为"有 `src/` 定义的类名 + 方法数" |
| §17.32 的 236 纯壳表 | 本节执行后整表作废，改为"已删除清单"存档 |

**一条纪律（接 §17.32.6 的 R-D1）**：

```text
R-D4  禁止"注册面"层：不许为了"能被枚举"而批量生成 Component/包装类。
      能被数的必须是真类型；包装类的存在本身就是注水证据。
      一个新层如果"删掉它能力不变"，它就不该存在。
```

**R-D4 是这次 dump 出来的最普适一条**：整个 kit 层的检验标准就是"删掉它，能力变不变"——答案是不变，所以它不该存在。

#### 17.33.7 判断：kit 该不该留（用户 2027-01-02："我们不该用代码去证明代码"）

删之前先把"留什么"论证清楚——否则删完会连真东西一起丢。

**kit 想干的四件事，逐条判**

| kit 想干什么 | 价值 | 现状 | 判定 |
|---|---|---|---|
| 注册面：`registered_name()` 让工具能枚举"库里有哪些组件" | ✅ 需求真实 | ❌ 为"能被数到"造了 447 个类 | **需求留，载体换** |
| 契约元数据：`tier()` / `role()` | ❌ 纯冗余 | `WidgetContract` 里已有 `tier / role / label_source / has_measure / has_hit`，且更细 | **删** |
| 概念追踪：`concept_tag()` 挂 `concepts.toml` | ✅ 需求真实 | ❌ 同一信息存两处（注释 `// @concept C-08 C-09` 与 `concept_tag()` 函数） | **删函数，留注释** |
| 节点句柄：`NodeHandle` | ✅ 真设计 | 它在 `termchart` 根命名空间，**本来就不在 kit 里** | **不连坐，留** |

**铁证：同一条事实存了三处**

```text
docs/concepts.toml    [C-08] name / version / semantics / values / breaks / since
button.hpp 第 1 行     // @concept C-01 C-02 C-12
button.hpp 第 20 行    static constexpr const char* concept_tag() { return "C-01 C-02 C-12"; }
```

注释与函数是同一份信息的两份副本，**改一处忘另一处就会漂**。而 `concepts.toml` 的机制（改版本必须跑 `golden_relock`）靠 grep 注释就能校验，`concept_tag()` 对它是零贡献。

**该留的四样，与"删了会丢什么"**

| 保留项 | 规模 | 删了会丢什么 |
|---|---|---|
| `docs/concepts.toml` | 105 行 / **12 条概念**（C-01…C-12，带 version / values / breaks / since） | **编译器看不到的语义版本管理**：`breaks=true` 要求的迁移说明、`golden_relock` 的批量重锁锚点。这是全库少数做得比多数开源项目好的东西 |
| `// @concept C-01` 注释 | 每文件 1 行 | 代码 ↔ 概念的挂载点；删了 `concepts.toml` 就成了孤岛 |
| `NodeHandle` | 62 行 | 32+32 代际判空（注释已证 12 位代在每秒 1000 次复用下 4096 次耗尽）、"跨帧只许持句柄"的三条纪律 |
| `WidgetContract` + 8 个 Behavior + `behaviors.hpp` | 515 行 | `tier / role / has_measure / has_hit` 的唯一载体，以及 Continuous/Discrete/Table/Tree/TextEdit/Chart/Push/Container 八种真实交互模式 |

**只有那 447 个 `*Component` 删了什么都不丢。**

**正确形态：一张表 + 一个脚本 = 0 个额外类**

```text
docs/concepts.toml          12 条概念定义（已有，保留）
代码里的 // @concept 注释   代码 → 概念的挂载点（已有，保留）
tools/ 一个脚本             扫 class + 方法 → 生成 docs/components.generated.md（新增，约 150 行）
WidgetContract              tier/role 的唯一载体（已有，保留）
────────────────────────────────────────────────────────
结果：信息全在，额外类 0 个，额外文件 1 个（生成的，可再生成）
```

**"库里有几个组件、它们对应哪条概念、覆盖到什么程度"——该由一张表回答，不该由 447 个类回答。**

**顺手一个实测代价**：`core/node_handle.hpp` 被 **461 个文件** include，而真正需要它的只有 8 个 Behavior 加组件树本体。**改一行 NodeHandle 触发 461 个文件重编**——这是 447 个壳顺手带出的编译期成本，删壳后自动降回个位数。

#### 17.33.8 新增纪律 R-D5：不许用代码证明代码

```text
R-D5  能力的存在性，必须由"代码之外的产物"证明：
        · 可数的表（concepts.toml、components.generated.md）
        · 可跑的 golden（数值文本、像素、结构）
        · 可 diff 的实测（宽度/耗时/体积）
      凡"造一个类 / 造一层命名空间 / 加一个 registered_name"来证明"我有这个能力"，
      一律视为注水——因为这段代码的存在本身就是它唯一的作用。
```

**R-D4 与 R-D5 是一对**：

| 纪律 | 视角 | 说法 |
|---|---|---|
| R-D4 | 淘汰侧 | 删掉它能力不变的东西，不该存在 |
| R-D5 | 生成侧 | 能力的证明必须来自代码之外，不许来自代码自身 |

**这两条合起来就是这次全库实扫得出的唯一一条普适结论**：447 个壳不是因为"写得差"才有问题，是因为**它们存在的目的就是证明自己存在**。这不是质量问题，是逻辑空转。

### 17.34 施工总序：删 kit → 注释改语义 → 填组件 → 千级开工（2027-01-02 用户定序）

> 用户原话：「先删 kit，然后改注释，将注释的 semantics 保留，把这种注释改为用中文写的真实语义，最后填满所有组件，开启千级计划。」
> 这一节把这句话落成四个阶段、四道出口、四张 patch。**阶段不许跳**，理由在 17.34.6。

#### 17.34.1 四阶段总表

| 阶段 | 做什么 | 入口判据 | 出口判据（机检） | 文件变动 | 行数变动 | patch |
|---|---|---|---|---|---|---|
| **P0** | 删 `termchart::kit` 全命名空间 + 447 个 `*Component` | 当前 master | `grep -rn 'termchart::kit' include src tests examples tools bindings` = **0**；`cmake --build` 零错；before/after 全量 golden 逐字节一致 | −447 组件文件 | **−23,410** | `P0-remove-kit.patch` |
| **P1** | 注释改中文真实语义；`semantics` 保留、`values` 搬 `enum` | P0 已合入 | 三条机检全过（见 17.34.3 末）；每个保留文件头答全三问 | 0 增 0 删（只改注释）+ `concepts.toml` 删 values | toml −约 60；注释净 +约 1,200 | `P1-rewrite-comments.patch` |
| **P2** | 填满所有保留组件（8 Behavior + 约 80 基础设施） | P1 已合入 | 每条注释语义在 `tests/` 有对应用例，**注释与用例一一对应，缺一即未填满** | tests 增 | +约 2,600 | `P2-fill-components.patch` |
| **P3** | 千级六轴开工（8,457–9,057 项） | P2 已合入 | 每轴第一张 golden 可跑、可 diff | 按轴 | 94k–139k | `P3.1…P3.6` 各一 |

#### 17.34.2 P0：删 kit——先切 include，再删文件（顺序错会全库编译断）

四步，一步不能提前：

**第 1 步 迁出真东西**（只 4 样，全是 §17.33.7 判过该留的）：

| 迁什么 | 从 | 到 | 行数 |
|---|---|---|---|
| 8 个 Behavior | `widget/behaviors.hpp`（515 行 / 8 类） | `widget/behavior/{continuous,discrete,table,tree,text_edit,chart,push,container}.hpp` | 515 |
| `NodeHandle` | `core/node_handle.hpp` | `termchart/node_handle.hpp`（**它本就不在 kit 里，只是被 kit include**） | 62 |
| `WidgetContract` / `Role` / `LabelSource` | `widget/core/component.hpp` + `widget/role.hpp` | `widget/contract.hpp` | 84 + 110 |
| `concepts.toml` 与 `@concept` | `docs/concepts.toml`（105 行 / 12 条） | 原地不动 | 105 |

**第 2 步 去一层命名空间**：`termchart::kit::widget::form` → `termchart::widget::form`，其余层级名不动。全库替换，**这是唯一一次动 680 个文件的 import 行**。

**第 3 步 删 447 个 `*Component`**：`widget/` 下 289 个 hpp 里 **208 个** 含 `class XxxComponent`，连同 `backend/adapter/` 130 个、`backend/web/` 33 个、`network/` 34 个、`layout/core/` 8 个、`app/window/` 13 个、`backend/host/` 10 个、`interaction/` 5 个、`app/command/` 2 个、`math/motion_curve/` 1 个，合计 447。

**第 4 步 清采集面**：CMake 的 glob、`capdesc` 采集脚本里对 `registered_name()` 的枚举、`tier()/role()/concept_tag()` 三处冗余读取。

> 合法监督：删完 `widget/` 应剩 **约 81 个** 基础设施头（289 − 208），加上 `core/`、`a11y/` 的非组件文件，保留面约 **88 个**。若剩出来的文件里还有业务方法数为 0 的，说明它也是壳，一并删。

#### 17.34.3 P1：注释改中文真实语义（本阶段是重点）

##### 现状三种假注释（都是实测样本，不是虚构）

**A 类「自我声明式」**——空壳专用，`layout/core/flex.hpp` 原文：

```cpp
// @concept C-09
// flex.hpp —— 低层组件（手工填实，不依赖 widget 层）
// 手工填实：flex 端口/基建组件，持句柄与语义契约，零 widget 依赖。
```

正文只有 `handle / registered_name / concept_tag / tier / role / reset_transient` 六个 getter，**零业务方法**。"手工填实"四个字是假的——它宣称的填实现场并不存在。这和 R-D5 同一个病，只是这次用注释证明代码存在。

**B 类「模板编号式」**——`// @concept C-08 C-09` 单独成行。编号本身不含语义，读者必须反查 toml；而且实测错配：`backend/adapter/tk` 38 个文件标 C-08（环境能力位）**163 次**，widget 真实现标 C-08 **0 次**；`C-04（disabled）` 在 211 个交互组件里只标了 **2 次**。

**C 类「形容词式」**——`widget/form/button.hpp` 原文：

```cpp
// button：角色 Button，行为模式 Push。build/measure/键位均由真实算法驱动。
```

"真实算法驱动"是形容词不是事实：它的 `build/measure/on_key` 全是 `behavior_.xxx()` 一行转发。它真正的语义是"按下是瞬态、离开即取消、Enter/Space 在聚焦时触发、disabled 仍参与命中但吞事件"——**这四条注释里一条都没有**。

##### 改写规则（四条，可机检）

**规则 1｜一个文件头只答三问**：谁在什么时候调它 / 它拒绝什么 / 出错怎么报。三问没答全不算写完。

**规则 2｜禁用形容词表**：`手工填实`、`均由…驱动`、`真实算法`、`完整实现`、`高性能`、`健壮`、`优雅`、`零依赖`。出现即 fail。

**规则 3｜`@concept` 编号不许裸行**，必须后接中文一句，说它**在这个文件里具体约束了什么**：

```
// @concept C-04 —— disabled 时仍参与命中测试与无障碍树，只是事件被吞，不影响布局测量。
```

**规则 4｜写"这个文件的"语义，不写概念的通用定义**。通用定义在 `concepts.toml` 一处，文件里只写它怎么落地。

##### 改后样例（两条，照抄可作模板）

`widget/button.hpp`（P0 后由 `widget/form/button.hpp` 改名）：

```cpp
// button —— 可按下。按下是瞬态：press 到 release 之间手不离元件，指针离开即取消；
//   Enter/Space 在聚焦时走 on_key，聚焦由 focus_order 决定，与 disabled 无关。
//   拒绝：label_source 非 Text 时 set_text 无效；value 只在 label_source 含 Value 时上屏。
//   出错：无。测量恒为 (标签宽 + 2 内边距, 1 行)，不因 disabled 改变。
// @concept C-04 —— disabled 仍参与命中与无障碍树，事件被吞但不退出布局。
// @concept C-12 —— role=Button 决定 a11y 节点类型与默认键位表，改 role 必须同时改键位表。
```

`widget/container.hpp`（71 行，真实现，P0 后保留）：

```cpp
// container —— 只管子项生命周期与焦点域划分，不做布局算术（布局在 layout 层）。
//   何时调：build 阶段挂子项；focus 阶段按 focus_order 切域；paint 阶段只转发。
//   拒绝：跨域 focus 跳转（须先 enter 目标域）；子项 handle 版本过期。
//   出错：版本过期返回 kNullNode，不抛（拷问：旧帧的句柄在新帧必须安全失配）。
// @concept C-03 —— 结构焦点（self/within）与视觉焦点（visible/programmatic）正交，本文件只管前者。
```

##### `semantics` 保留 / `values` 搬 `enum`（用户点名那句）

- `docs/concepts.toml` **保留**每条 `semantics` 那句中文 + `breaks` + `version`；
- **删掉 `values`**（如 C-01 的 `none/one/many`、C-12 的 role 集）——值集搬到对应 `enum class`：`enum class Selected { none, one, many };`、`enum class Role { … };`（`widget/role.hpp` 110 行已有）；
- 理由：toml 开篇自己写「能编译报的变化（类型/值集变）不进这里——交给编译器」，却自己记着 values。改 enum 忘改 toml 就漂，**与 kit 的 `tier()/role()` 重复 `WidgetContract` 是同一种病**，只是这次发生在文档里。

##### P1 三条机检（进 CI，任一不过即 fail）

```bash
# 1) 形容词表清零
grep -rn '手工填实\|均由.*驱动\|真实算法\|完整实现\|高性能\|健壮\|优雅' include/ && exit 1

# 2) @concept 编号不许裸行
grep -rn '@concept C-[0-9]*[[:space:]]*$' include/ && exit 1

# 3) 每个头文件前 6 行内中文行 ≥2（覆盖率必须 100%）
for f in $(git ls-files 'include/termchart/**/*.hpp'); do
  [ "$(head -6 "$f" | grep -c '[一-龥]')" -ge 2 ] || echo "FAIL $f"
done
```

#### 17.34.4 P2：填满所有保留组件——"填满"的判据是用例，不是注释

P0 之后保留面（实测，2027-01-02）：

| 组 | 内容 | 文件数 | 行数 |
|---|---|---|---|
| 行为层 | 8 个 Behavior（Continuous / Discrete / Table / Tree / TextEdit / Chart / Push / Container） | 8（拆自 515 行单文件） | 515 |
| 类型与句柄 | `node_handle` 62 / `state_slot` 129 / `store` 195 / `reactive` 139 / `node_arena` 343 / `node_desc` 269 | 6 | 1,137 |
| 布局与测量 | `containment` 59 / `focus_order` 107 / `element` 108 / `screen` 93 / `immediate_widget` 56 | 5 | 423 |
| 行为基座 | `behavior` 287 / `core/component` 84 / `core/composition` 56 / `intent` 270 / `controls` 114 | 5 | 811 |
| 绘制与样式 | `border` 67 / `focus_visual` 68 / `styles` 82 / `style_sheet` 117 / `role` 110 / `widget` 214 / `container` 71 | 7 | 729 |
| 无障碍 | `a11y/skip_link` 56 / `a11y/announce` 56 + 同目录其余 | 5–10 | 约 280 |
| 合计 | | **约 88** | |

**"填满"的定义（用户口径：全量无误）**：

> 每写一条"拒绝 X"，`tests/` 里必须有一条断言 X 被拒；每写一条"出错报 Y"，必须有一条断言拿到 Y 拿到的是 Y 不是别的。**注释与用例一一对应，缺一即未填满。**

填的顺序按依赖，不许乱：

1. **类型与句柄层**——`NodeHandle` 的 32+32 代际与 `kNullNode` 判等、`state_slot` 的脏位传播、`store` 的读写隔离；
2. **布局与测量层**——`Size/Constraints` 的三态串（measure→hit→paint 谁允许回头）、`focus_order` 的切域时机；
3. **8 个 Behavior**——每个写"何时做什么 / 拒绝什么 / 报什么"，**并配 1 条 golden**（画布快照或一段 key 序列回放）；
4. **绘制与产出层**——`border` 的四边独立、`focus_visual` 的档位映射、`styles` 的继承与覆盖优先级。

#### 17.34.5 P3：千级六轴开工——顺序由依赖决定，不许并行乱序

| 序 | 轴 | 项数 | 为什么排这个位置 | 第一张 golden |
|---|---|---|---|---|
| 1 | 命名色 | 1,250 | 最底层，无依赖 | 1,250 个名字渲成色块条 + 逐名断言 RGB 值 |
| 2 | 字形合成 | 1,088 | 依赖色（描边/填充） | 7 个区块（U+2500–257F 128 / 2580–259F 32 / 2800–28FF 256 / 25A0–25FF 128 / 2190–21FF 112 / 2200–22FF 256 / 27C0–27EF+2980–29FF 176）逐个出位图，**缺一个码位即 fail，不按比例打折** |
| 3 | 样式 | 1,221 | 依赖色与字形 | 每样式在 3 种宽度（40/80/160 列）下的快照 |
| 4 | 数据算子 | 2,070（可扩 2,570 未具名，E2） | 依赖样式（算子得画得出来） | 每算子在固定输入序列上的数值断言 + 一张缩略图 |
| 5 | 符号与命令 | 1,800–2,400 | 表驱动，靠前四项校验 | 每符号渲一格、每命令跑一次 |
| 6 | 动画 | 1,028 | 依赖全部（动的东西得先能静态画对） | 每效果 3 帧（起 / 中 / 止）快照 |

合计 **8,457–9,057 项**（§17.28 口径，未变）。百级 16 条 3,740 与媒体轴 174 格按 §17.24 / §17.29 并行推进，不占千级名额。

#### 17.34.6 为什么不许跳阶段

- **P1 未完成不许开 P3**：千级每一项都要有"语义"才知道怎么测；注释里的中文语义就是每项的验收描述。**注释不是文档，是 P3 的规格来源**。反过来做——先批量生成 8,457 项、再回头补语义——等于在没有验收描述的情况下生项，必回填注水，这正是 §17.32 那 447 个壳的成因。
- **P0 未完成不许开 P1**：壳还在时改注释，等于给要删的文件写墓志铭，白写。
- **P2 未完成不许开 P3**：8 个 Behavior 是千级里"样式/动画"两轴的执行体，它们语义不清，千级就是往沙子上堆。
- **P0–P2 的 patch 必须分开**：P0 是全库 namespace 改写，review 量已饱和；混进 P1 的注释改写会让 diff 读不出重点。

新增两条纪律：

| 纪律 | 说法 |
|---|---|
| **R-D6** | 阶段不许跳。跳一档等于放弃该档的出口判据 |
| **R-D7** | 一个 patch 只承载一个阶段，且自带 before/after golden 差异说明 |

#### 17.34.7 账

| 阶段 | 增 | 减 | 净 |
|---|---|---|---|
| P0 | 0 | 447 组件 **23,410 行**（236 纯壳约 11,170 + 211 转发壳 12,238，重叠部分按实际文件合计） | **−23,410** |
| P1 | 注释约 +1,200（88 文件 × 约 14 行中文） | `concepts.toml` values 约 −60 | **+1,140** |
| P2 | tests 约 +2,600（88 文件 × 每文件约 3 条用例 × 约 10 行） | 0 | **+2,600** |
| P3 | 94k–139k（§17.28 已列） | 0 | 按轴 |

P0 的 −23,410 与 P1/P2 的 +3,740 相抵后，全库落在 **约 308k–390k 行**（v0.5d 三轴后的现行终态口径；§0 版本日志的 260k–305k 为 v0.5 当时值——错误清单 B9），终态预算不变。真正变化的是**真实现占比**：删前 187,097 行里 23,410 行是注册面（12.5%），删后这部分归零。

---

## 18. 工程化补齐：可信度、MVP、退役、决策记录

> 前面十七章解决"做什么"。这一章解决"凭什么让人信、第一版发什么、删什么、为什么不能那样做"。
> 四件事缺一件，前面所有数字都只是纸面。

### 18.1 数量可信度分级（L1 / L2 / L3）

文档里每个数字都得能回答一个问题：**这一条能单独做出来、单独验收吗？** 不能的，就不是同一档数字，混在一起报会让人误判工作量。

| 级别 | 定义 | 能单独出图 | 能单独 golden | 能单独单测 |
|---|---|---|---|---|
| **L1 真名** | 有独立名字、独立实现、独立验收 | 是 | 是 | 是 |
| **L2 展开** | 与同族共享内核，换参数/方向/幅度得到 | 是 | 否（参数正交，只能抽组合） | 否（测内核即可） |
| **L3 占位** | 只有名字，未实现；必须在 catalog 标 `status: planned` | 否 | 否 | 否 |

**按这个尺子重报所有数字（这是本节的账，与 §17 的宣称并列）**：

| 资产 | 宣称 | L1 | L2 | L3 | L1 具体是谁 |
|---|---|---|---|---|---|
| 样式 | 1,221 | **220** | 1,001 | 0 | P0 60 + P1 160（每族 5–20 个代表） |
| 动画 | 1,028 | **312** | 716 | 0 | A–L 十二组的基础条目本身 |
| 缓动 | 63 | **63** | 0 | 0 | 每条一条解析式，都能单测 |
| 原语 | 9 | **9** | 0 | 0 | 每个一个 backend 入口 |
| 装饰件 | 120 | **120** | 0 | 0 | 每个声明 `composed_of`，能单测组合 |
| 图种（**只算原语型**） | 293 | **140**（现有，待核其中 combo 数） | 153（新增） | 0 | 新增的 153 个先按 L3 立项，实现一个升一个 |
| 图种（combo，单列） | 27 | 0 | 27 | 0 | 必须标 `combo: true` + `composed_of`；不进主线数字、不进 MVP、不进 R0/R1 |
| 联动 | 60 | **24** | 36 | 0 | 每类 4 个核心（选择传播/高亮/过滤/缩放各 4） |
| 手势 | 60（v0.5f 剔乘法） | **24** | 36 | 0 | 每类 4 个核心（导航/选择/缩放/筛选/编辑/视图） |
| a11y | 40 | **28** | 12 | 0 | A 类全部（见 18.7） |
| i18n | 200（v0.5f 上调） | **200** | 0 | 0 | CLDR 45 约 700 locale 中"有界面文案"的全部，逐条可断言 |
| 导出 | 50（v0.5f 具名场景） | **12** | 38 | 0 | 6 格式 × 2 必选选项 |
| 叙事 | 8 verb | **8** | 0 | 0 | 每个 verb 一条 golden |
| 故事模板 | 12 | **12** | 0 | 0 | 每模板一张 golden + 72 句 alt |

**结论**：宣称 **3,191**（表内"宣称"列逐行求和，按 §17.30 手势 60 / i18n 200 / 导出 50 重报——错误清单 A7/B11），其中 **L1 1,172、L2 2,019**（两列逐行求和——错误清单 A6；样式行 L2 为 **1,001** 补 220+1,001=1,221 的 1——用户核对指出，三处矛盾同清）、L3 为 0。v0.3 时的旧口径"3,400 / L1 约 920 / L2 约 2,480"按当时的手势 120 / i18n 96 / 导出 48 表保留在 §0 版本日志里。

**这条分级不是为了自贬，是为了排序**：L1 是"已经能给人看的"，L2 是"内核一对多、成本低"，L3 是"还没做"。三者混在一起说"3,400 项"，等于把三种完全不同性质的东西塞进一个数字里。

**升档规则（写进 catalog 校验）**：

1. L3 → L1 必须同时有：实现 + example + golden + catalog 条目，缺一不许改标；
2. L2 条目**不许单独列 golden**（否则 2,480 条会把 CI 打爆，见 18.5）；
3. 每个族至少保 **1 个 L1 代表**，否则整族视为未交付（R26）。

### 18.2 验收标准模板（补不出来的，从数字里去掉）

之前的问题：320 个图种只有名字，没有"画成什么样算对"。现在给统一模板，**每个 L1 条目必须填满这张表**，填不满的就是 L2 或 L3。

| 字段 | 内容 | 例（spiral-timeline） |
|---|---|---|
| `name` | 限定名 | `chart:spiral-timeline` |
| `kernel` | **数学内核**，一句话说清算法；不得出现别的图种名 | 极坐标映射：`θ = 2π·(t mod 年)/年`，`r = f(v)` |
| `combo` | 是否组合型；为真必须带 `composed_of` + `layout` | `false` |
| `maps_from` | 数据形状（几个字段、什么类型） | 1 时间列 + 1 数值列 |
| `encoding` | 什么映射到什么通道 | 时间 → 螺旋角（每圈 = 1 年）；数值 → 半径 |
| `differs_from` | 与哪个已有图种的映射不同 | 与 line 的差别：时间不是线性轴而是周期角 |
| `degenerate` | 数据退化时画什么 | 单点 → 一个点 + 圈；全等值 → 等半径螺旋 |
| `golden` | 基准图名 + 数据 fixture | `golden/spiral_year.golden` |
| `a11y_alt` | 一句话描述 | "三年销售额按螺旋展开，每圈一年，半径表示当季销售额" |
| `cost` | 实现行数区间 | 80–150 行 |

**判据**：`check_all` 扫 catalog，任一 L1 条目缺字段即红；`differs_from` 与已有条目重复（同一个差异描述出现两次）也红——那说明两个图种其实是同一个。

### 18.3 最小可用版本 MVP-0

现在的文档读起来是三年计划。补一个"下个月就能发"的版本，**判据是：一个从未见过这个库的人，能在一屏 README 内跑出图，并且看到 20 种风格**。

| 项 | 内容 | 数量 |
|---|---|---|
| 样式 | **20 家族各取 1 个代表**（sketch / blueprint / neon / risograph / pixel / halftone / charcoal / isometric / terminal / …） | 20 |
| verb | 全部 8 个（闭合，少一个讲不完整） | 8 |
| 图种 | line / bar / scatter | 3 |
| 导出 | SVG | 1 |
| 主题 | dark | 1 |
| 后端 | ANSI 真彩 + 16 色降级 | 2 档 |
| example | `00_hello` / `01_one_liner` / `02_twenty_styles` / `03_story` | 4 个 |

**MVP-0 的硬判据**：

1. `api::plot(x, y).style("sketch").show()` 一行出图，**且这行代码在 README 第一屏**；
2. `02_twenty_styles` 一条命令跑完，输出 20 张图，每张能用名字选中；
3. `03_story` 用 §17.3 的表跑一段 6 步叙事，`--snapshot 3` 能停在第三步；
4. 全量 golden ≤ 20 × 3 图种 × 2 色深 = 120 张，CI 5 分钟内跑完；
5. 单头编译 ≤ 8 秒（回到 v0.2 的水平，不是填实后的 14.9 秒）。

**最后一条最容易被忽略**：MVP 的意义是"能被人试"，不是"能被人读文档"。编译 15 秒的库，试的人会少一半。

### 18.4 退役与替换清单

只增不减的库会变成毛球。每加一大块，必须同时回答"什么被替换掉了"。

| 对象 | 处置 | 时机 | 理由 |
|---|---|---|---|
| `tools/gen_components.py` | **退役**（741 壳填完后不再生成新壳） | 壳填实完成即退 | 壳是一次性的，之后只维护实现 |
| 新的数据生成器（`gen_style_presets.py` / `gen_story_text.py`） | **保留并长期使用** | 与上条同时 | 生成的是**数据**不是类，数据要跟 catalog 走 |
| `chart/animation.hpp` 的两参便捷重载 | 保留 | — | 它们只是转发到 `AnimationTrack`，不构成第二套语义 |
| `scene_animation.hpp` 两参 `apply_animation` | 保留一个版本，加 `[[deprecated]]` | 三参版稳定后 | 给外部调用方一个版本周期的迁移窗口 |
| 各处散落的 easing 手写实现 | **合并到 `math/scalar/easing.hpp`** | M2 前 | §4.2 的并集纪律，一处实现一处测 |
| 旧的 golden 脚本 / 手写基准图 | 统一由 catalog 驱动生成 | M3 前 | 手写基准没人更新，必然腐烂 |
| 文档里的"可选方案"段落（如 `ByRef` 单独寻址） | **移入 §18.6 决策记录**，正文只留结论 | 本文档下一次修订 | 正文只讲"是什么"，不讲"曾经想是什么" |

**判据**：每次发版，`git status` 里的删除行数若为 0，必须在 release note 里解释"为什么这次没有可删的"。

### 18.5 测试策略：全量还是抽样，得由风险定，不能由成本定

R20 那条"分层抽样"是妥协，不是判据。补一张**风险分级表**，让"哪些必须全量"变成可争论的规则而不是拍脑袋。

| 级别 | 范围 | 策略 | 判据 |
|---|---|---|---|
| **R0 门面** | 20 家族代表 × 3 图种 × 2 色深 = 120 | **全量，永不抽样** | 任何变更都必须全绿才可合并 |
| **R1 核心** | P0 60 个样式 × 1 槽（dark） | **全量** | 同上 |
| **R2 长尾** | P1–P3 共 1,160 | 抽样 10% + **变更文件触发的全量** | 抽样用固定 seed，可复现 |
| **R3 组合矩阵** | 6 槽 × 4 色深 | 只在主题/色深代码变更时全量 | 平时只跑 dark × TrueColor |
| **R4 内核** | 9 原语 / 63 缓动 / 8 算子 | **穷测**（边界 + 单调 + 幂等 + 反转） | 覆盖率 100%，因为数量小 |
| **R5 动画配方** | 1,028 | 不逐个测；测 312 个 L1 基础条目 + 8 算子的组合性 | 任一动画 = 算子 × 配方，算子对则配方对 |

**关键那条是 R5**：1,028 个动画不该产生 1,028 个测试，因为它们只是"8 个算子 × 312 个基础配方"的展开；测算子的完备性和配方的合法性（schema），比逐条画图有效得多。这也是 §4.2 那条"算法并集归 math"的另一面——**测试也应该并集**。

### 18.6 决策记录（Decision Log）

这一路推翻的方案比结论值钱。留着，免得三个月后重踩。

| # | 决定 | 被否方案 | 理由 | 影响 |
|---|---|---|---|---|
| D1 | 叙事 = 表 + 状态机 | 30 条自由函数调用 | 不可 `render_`、不可 golden、无安全阀、无状态 | `chart/narration.hpp` |
| D2 | 8 个 verb 枚举 | 30 条指令 | `zoom_to`/`drill`/`filter` 都在改"看得见什么"，做成函数必然打架 | `Narrate` 枚举 |
| D3 | 书写相对、运行绝对 | 二选一 | 相对好写、绝对好查；`resolve` 一趟展开成绝对轴 | `NarrativeTime` 5 种 |
| D4 | 寻址四种并存 | 只留一种 | 名字能存盘、组号精确、引用零成本、句柄能指 UI，各自不可替代 | `NarrationTarget` |
| D5 | 地址必须双写语义名 | `ByRef` 单独使用 | 读表的人看不出地址指谁，语义一旦丢失就找不回来 | `ByRef(Series&, string_view)` |
| D6 | 名字两个都做、同源 | 只加 `GroupOp.name` / 只加 `group_name()` | 一份数据两处可读，但都由 catalog 生成，人手不写 | R22 |
| D7 | 原语 9 个闭合 | 60 个"装饰原语" | 原语必须对应一个 backend 入口、不可再拆、数量闭合 | §5.22.3 |
| D8 | 装饰件必须声明 `composed_of` | 装饰件自由实现 | 声明不出来说明偷偷写了绘制代码 | `style/ornaments.hpp` |
| D9 | 防雷与测试并集 | 逐条测 1,028 个动画 | 展开项测内核即可，逐条测等于把同一件事测 88 遍 | 18.5 R5 |
| D10 | §17 只谈"还能加什么" | 盘点"已实现/缺什么" | 用户问的是"还有什么"，不是"我写了什么" | §17 整章 |
| D11 | 图种只算原语型，combo 单列 | 把 combo 混进 "320 个图种" | combo 成本低一个量级、报错方向会跑偏、对外说不圆 | `catalog` 的 `kernel` / `combo` 字段 |
| D12 | combo 可以做但要标 | 干脆不做 combo | 用户真实需求里存在 twin-axis / 拼版；不做的代价比标注大 | `composed_of` + `layout` |
| D13 | 非线性不进仿射链，边界＝"归一化之后全仿射"，写进 `check_layers.py` | 通用非线性栈（log 也进链） | 缩放/平移会反复重算非线性，跨零附近精度抖动，命中反算变慢 | `layout/affine_chain.hpp`、`tools/check_layers.py` |
| D14 | 尺度扩到 41 种（5 族），通用栈与专家尺度**都做** | 只做栈 / 只做尺度 | 只做栈缺正确性，只做尺度缺组合（inset / 断轴 / 翻转各写一遍） | `scale/*`、`layout/affine_chain.hpp` |
| D15 | 色表许可按"族"计 5 条，ColorCET 必须可读署名 | 按表逐条登记（400 条） | 条目爆炸且不可维护；CC BY 4.0 是可读署名义务，不能只写"见某处" | `data/colormaps/LICENSES.md`、`NOTICE` |
| D16 | 色表数据与代码分离、脚本生成、SPDX 写进产物头注释 | 手写 C++ 常量表 | 400 张不能手写；许可标记必须与数据源同源，否则 `check_generated` 无法校验 | `data/colormaps/*`、`tools/gen_colormaps.py` |
| D17 | golden 走 LOD：配额 + 结构指纹兜底 | 全量出金标（5,300+ 张） | CI 时间与仓库体积双爆，且 1,028 动词大多是参数变体 | `devtools/golden_budget.json` |
| D18 | mathtext 基线 = matplotlib mathtext 子集 + Unicode Math 字母表 | 自造语法 / 直接调 LaTeX | 事实标准可对照验收；比赛现场机没有 LaTeX 环境 | `text/mathtext/*` |
| D19 | **tier 事实与意图分离**：代码写事实（236 个 `kTier` = `C`），`component_plan.json` 保留意图（`intended_tier: A`），契约卡显示 `C (意图 A)` | 只改代码（丢意图）/ 只改卡片（头文件继续写假 tier） | 头文件最容易被 AI 与人读，写着假 tier 会误导静态审查；意图是判断不是疏忽；与"209 承重 + 236 端口"的对外口径一致 | 236 个头、`devtools/component_plan.json`、`tools/gen_contract_cards.py` |
| D20 | **G'MIC 只作清单来源**：不链接 `libgmic`、不调 `gmic` 二进制、不翻译它的 `.gmic` 实现；只把它的命令目录当需求枚举，kernel 自研、API 自命名，`origin` 仅内部溯源 | 链接 libgmic / 运行时调二进制 / 翻译实现 | 前三条都会破"零依赖 + MIT 单头"，第三条还带 CeCILL copyleft 义务；而算法名与公式本身不受版权保护 | `CapDesc.origin`、`tools/check_capdesc.py` |
| D21 | **千级分三本账 K1 / T1 / G1**，对外"能力数"只算 K1 + T1，G1 单列；所有数字由 `capdesc stats` 生成，人工数字 fail | 所有条目混算一个总数 | 组件层已经吃过"混算"的亏（741 / 445 / 209 三个数各说各话）；数字必须机械可复现，不能靠人记 | `devtools/capdesc.json`、`tools/capdesc.py`、`tools/check_capdesc.py` |
| D22 | **四条不凑数写死**：图种不做千级（combo 混算违规）、滤镜上限 443、色表不按乘数注水、语法糖不算 op | 各轴一律"做到 1,000+" | 千级是判据不是口号；凑数会让"200 组件 vs Qt 50"重演，且 golden 成本翻倍却没有真实收益 | §17.20.4、§21.8.6、§17.2 |

**格式约定**：新增一条 D 编号，必须写"影响哪个文件"。写不出文件的决策，说明它还没落地，只是想法。

### 18.7 a11y 可控性分级（修正 §17.4 的一条错配）

§17.4 的 40 条里混了三种东西：库能全控的、库只能半控的、库根本控制不了的。混在一起写验收，整节的严肃性会被最弱的那条拖垮。

| 级别 | 定义 | 例 | 验收方式 |
|---|---|---|---|
| **A 全控** | 库的输出字节决定一切 | 对比度、色觉模拟、文本摘要、结构标签、键盘可达 | **golden 断言**，可测 |
| **B 半控** | 库只能保证"自己不做坏事" | 闪烁（库可控重绘频率，终端可能自闪）、动画时长（可被 `prefers-reduced-motion` 关掉） | 断言"库不主动触发"：如重绘间隔 ≥ 1/3 s |
| **C 不可控** | 由终端/字体/用户设置决定 | 光标形状、字体可读性、行高、屏幕阅读器行为 | **写进文档建议，写进验收就是撒谎** |

**修正**：§17.4 的 40 条里，A 类 28 条、B 类 8 条、C 类 4 条；C 类那 4 条从"验收清单"移到"建议清单"，不再计入 a11y 的完成度。

**判据**：`check_all` 里 a11y 的达标率只统计 A 类；B 类单列"不违规"检查；C 类不参与统计。

### 18.8 原语型优先：combo 的标注纪律

这条纪律适用于**三层**，不只是图种。

| 层 | 原语型（主线） | combo（标注，不进主线） | 判据 |
|---|---|---|---|
| 图种 | 有独立数学内核 | 堆叠/分组正交组合、残差图、twin-axis、降维散点、small multiples | `kernel` 描述里不出现别的图种名 |
| 组件（widget） | 单一职责、能单独 measure/paint | 带标题的图例、工具栏 + 图、卡片式面板 | 独立能跑，不依赖另一个组件的内部结构 |
| 叙事 | 8 个 verb + 表行 | 故事模板（12 个）、组合叙事 | verb 不可再拆；模板只是表的预置 |

**为什么这条重要**：combo 一旦混进主数字，会同时伤三件事——

1. **工作量失真**：combo 的"实现"其实是在拼已有件，成本比原语型低一个量级，混在一起算，排期必错；
2. **质量失真**：combo 出问题往往是原语型的组合语义没定好，但报错会记在 combo 头上，查错方向跑偏；
3. **门面失真**：对外说"320 个图种"里夹 27 个 combo，被追问"这个是怎么算的"，一句话说不圆。

**标注格式（catalog 里）**：

```json
{ "name": "chart:twin-axis", "combo": true,
  "composed_of": ["chart:line", "chart:bar"],
  "layout": "twin_axis",
  "kernel": null }
```

**判据**：

- `combo: true` 时 `kernel` 必须是 `null`（不是空字符串——空字符串说明作者懒得填，`null` 说明他明确知道这是组合）；
- `combo: false` 时 `composed_of` 必须不存在；
- `check_all` 按层统计两个数字，**只报原语型**，combo 单独一行报；
- combo 的 golden 只测"组合是否正确"（两个原语各自对 + 拼版对齐对），不单独测原语。

**现有代码里要核一遍的 combo 嫌疑**（核完填表）：

| 嫌疑对象 | 为什么可能是 combo |
|---|---|
| twin-axis 类图种 | 两条独立轴上的两种图叠加 |
| 残差图 / 影响图 | 主图 + 残差条，两个绘制块 |
| 仪表盘 / 多图拼版 | 多个 Chart 塞进一个 Canvas |
| 带标题图例的容器 widget | 图例 + 标题 + 边框，三个件 |
| 故事模板 | 12 个都是 NarrationStep 表的预置，本身无新语义 |

### 18.9 文档自身的维护约定

4,000 行单文件必然漂移，先把防腐措施写死。

| 约定 | 内容 |
|---|---|
| 单一事实源 | 每个数字只在 §0 版本表出现一次，其余章节引用它，不重复写 |
| 结论与推演分离 | 正文只写"是什么"；"曾经想是什么、为什么否了"统一进 §18.6 |
| 术语表强制 | 首次出现必须与 §22.1 术语表一致；verb/动词、表行/step 混用视为错误 |
| 章节锚点 | 每章首行一句话摘要，便于 grep 定位 |
| 变更留痕 | 每次修订在 §22.3 记一行：改了什么、为什么、影响哪些数字 |
| 数字可复算 | 所有"合计"必须给出加数，读者能自己加一遍 |

**判据**：任意两个章节对同一个数字的描述不一致，视为文档 bug，与代码 bug 同等级。


---

## 20. 图表语言专家级扩容（色表 / 刻度 / 尺度 / 数学排版）

### 20.0 为什么单独开一章

§5–§9 解决"怎么画、怎么动"；本章解决"图里的**语言要素**是否专家级"：数据到颜色的映射、刻度怎么选怎么标、数据坐标怎么变换、公式怎么排。这四条都不是新图种，而是**所有图种共用的底座**，因此从 §17 的增长曲线里独立出来单列。

差距分类（实测见 §3.9）：

| 项 | 现状 | 差距性质 | 补齐代价 |
|---|---|---|---|
| 色表 | 5 张 / 42 行 | **数据差距**（表少） | 低（脚本生成） |
| 刻度 | 5 个定位函数 + 1 个格式器 | **覆盖面差距** | 中 |
| 尺度 | 7 种 / 635 行 | **架构差距**（无仿射节） | 中 |
| 数学排版 | 0（仅 TikZ 导出） | **能力缺失** | 高 |

### 20.1 色表（colormap）

目标：**700 张（挂账）→ 900 张（四族许可全核完）**，见 §20.8 的扩容表；命名与 matplotlib 对齐以便迁移与对照。

| 来源 | 数量 | 许可 | 说明 |
|---|---|---|---|
| matplotlib 内建（Perceptually Uniform 5 / Sequential 18 / Sequential(2) 16 / Diverging 12 / Cyclic 3 / Qualitative 12 / Misc 17） | **83**（含 `_r` 反转共 166） | matplotlib BSD 兼容 | 名字必须一致，便于逐级对拍 |
| ColorCET | ~50 | **CC BY 4.0（署名型）** | 感知均匀、科学可视化 |
| cmocean | 36 | MIT | 海洋/地球科学 |
| ColorBrewer | ~35 | Apache-2.0 | 分类/发散经典 |
| Kovesi CET | ~100 | MIT | 科学色表全集 |

**数据与代码分离（关键工程决定）：**

```
data/colormaps/<family>/<name>.json     控制点（9–16 个）+ 可选 256 级 LUT
data/colormaps/LICENSES.md              5 条族级许可原文 + 出处链接
tools/gen_colormaps.py                  生成 C++ 表；文件头写 SPDX + 来源 + 署名
```

→ 许可条目按**族**计（v0.4 为 5 条，v0.5 扩到 **8 条**，见 §20.8），不按表逐条；`check_generated` 校验"产物里的许可标记与 `LICENSES.md` 一致"。

**Norm 六种**：`linear / log / power(γ) / symlog / boundary（分级断点）/ two-slope`；另加双色标（发散，带中点与中点色）、离散分段（Listed 等价）、反转、alpha 混合、终端量化（复用 `color/quantize.hpp`）。

判据：

1. 与 matplotlib 同名表在 256 级上逐级 RGB 误差 ≤ 1；
2. 顺序表 L* 单调（感知均匀族严格单调）；
3. 量化到 256 色 / 16 色后相邻级 ΔE 仍可区分（阈值按色深分档）；
4. 色标（colorbar）在 40 列宽终端内可读，刻度与主图一致。

规模 **8k–10k 行**（约 85% 由脚本生成，人工不写表）。

### 20.2 刻度（ticker）

**Locator 15**：`Null / Index / Fixed / Multiple / Linear / Log / SymmetricalLog / Logit / Auto（MaxN 等价）/ AutoMinor / Date（Year/Month/Day/Hour/Minute/Second/Microsecond）/ RRule / AutoDate / Concise`

**Formatter 15**：`Null / Fixed / Func / FormatStr / StrMethod / Index / Scalar / Log / LogExponent / LogMathtext / Percent / Eng / Date / AutoDate / ConciseDate`

**终端专有（与桌面库的真正差别，必须单列）：**

1. **宽度预算**：标签可用列数由 `label_avoid` 与 `auto_margin` 反推，超宽依次降级（缩短 → 科学计数 → 省略号 → 共享标）；
2. **×10ᵏ 共享标**：公共指数提到轴角，只标尾数（省 3–6 列/标签）；
3. **单位后缀**：`k / M / G / m / µ / n` 档位，按域自动选；
4. **多行标签**：与 mathtext 共用同一套高度协商（见 §20.4 前置）。

判据：30+ 组极端域（跨零、1e-12–1e12、时间、对数、百分比、离散类目）各出 golden；**标签溢出率 0**；共享标后每个标签 ≤ 8 列（80 列终端）。

规模 **3k–4k 行**。

### 20.3 尺度与变换（transform）：两类都做，边界划在"归一化之后全仿射"

```
data ──[非线性节 Scale::forward/inverse]──► normalized [0,1]
normalized ──[仿射节 AffineChain：4×4 矩阵 / Bbox / Blend]──► 格坐标
                        ▲ zoom / pan / 重排 / 命中反算只动这一层
```

**规则（必须机检，写进 `tools/check_layers.py`）：**

- `AffineChain` 只接受 `Affine2D / Bbox / Blend`，**禁止非线性 `Scale` 注册进链**；
- 非线性只出现在"数据域 → 归一化"这一段，且每次域变化只算一次；
- 命中反算（像素 → 数据）走 `inverse(affine) → inverse(scale)`，两步各自可测。

**尺度 41 种，5 族：**

| 族 | 清单 | 数量 |
|---|---|---|
| 线性 | `identity / linear / reversed` | 3 |
| 对数 | `log10 / log2 / ln / log1p / symlog / asinh / logit / probit / dB(20log10) / dB(10log10)` | 10 |
| 幂根 | `pow(γ) / sqrt / cbrt / square / reciprocal / exp / boxcox / yeojohnson` | 8 |
| 角度周期 | `deg / rad / grad / turn / cyclic-fold` | 5 |
| 时空分类 | `time(epoch/ISO/tz/夏令时) / duration / date-ordinal / category / ordinal / band / quantile / rank / percent / piecewise / broken / mercator / equal-earth / azimuthal / polar(r,θ)` | 15 |

**终端刚需（不属任何一族，单独实现）：** 断轴（broken axis）、双 y 轴、多 x 轴、倒置、极坐标投影、域裁剪与 clamp、**逆映射误差界**（给 hover 用）。

判据：

1. 有效域内 `inverse(forward(x))` 相对误差 < 1e-9（浮点边界单列用例）；
2. 跨零 `log` 不产生 inf/nan（域外一律 clamp，不静默丢点）；
3. 断轴两侧刻度独立，轴标签与画面严格一致；
4. 极坐标/方位投影在字符格上的夹角误差 ≤ 1 格。

规模 **5k–6.3k 行**（含仿射节 0.8–1.2k、集成 0.6k）。

### 20.4 数学排版（mathtext）

**基线标准：matplotlib mathtext 的语法子集**（事实标准，论文图大量使用）+ **Unicode Math 字母表（U+1D400–U+1D7FF）** 作为字符映射。

| 级别 | 覆盖 | 规模 |
|---|---|---|
| L1 | 上下标（含嵌套）、希腊字母 48、运算符 40、放不下时线性化 `a/b` | ~1.5k |
| L2 | `\frac/\dfrac`、`\sqrt[n]`、`\sum/\prod/\int` 上下限、2D 盒模型（分数占 3 行，根号用延伸字符） | ~2.5k |
| L3 | 7 字体切换（`\mathrm/\mathbf/\mathit/\mathcal/\mathbb/\mathsf/\mathtt`）、重音（`\hat/\vec/\bar/\dot`）、`\left(\right)` 自动伸缩、间距（`\, \; \quad`） | ~1.5k |

**硬前置**：`layout/axis` 必须先支持**多行标签高度协商**（标签行高预算要能被 mathtext 盒模型改写）；否则 L2 无法挂载。

判据：

1. 50 个表达式 × 3 种宽度（40 / 80 / 120 列）golden；
2. 与 `backend/vector/latex_backend.hpp` 出的 TikZ 做结构对照（同一表达式 token 顺序与嵌套一致）；
3. token 位置与 matplotlib 渲染偏差 ≤ 1 字符格；
4. 放不下时必须触发可预测降级（线性化），不得截断或溢出。

### 20.5 四轴依赖顺序

```
多行标签（layout） ──► ticker L3（多行/共享标） ──► mathtext L2
                   └─► mathtext L1（上下标亦需行高预算）
仿射节（AffineChain）──► 断轴 / 双轴 / 极坐标 ──► 各尺度族逐个接入
色表 ── 独立，无前置
符号与命令表（§20.7）──► 依赖 L1 盒模型；与多行标签无关（只影响单个符号盒）
```

### 20.6 四轴总账

| 项 | 行数 | 前置 |
|---|---|---|
| 色表（700–900 张） | 10k–13k | 无（脚本生成） |
| 刻度 | 3k–4k | 多行标签（仅 L3） |
| 尺度 + 仿射节 | 5k–6.3k | 无 |
| 数学排版（L1–L3 引擎） | 4.5k–6k | **多行标签** |
| 符号与命令表（§20.7） | 8k–12k | L1 盒模型 |
| **合计** | **30.5k–41.3k** | |

### 20.7 数学符号与命令表：mathtext 的 T1 层（1,800–2,400）

**先纠一个口误**：口头说过"符号表 3,000+"，那是把 8 档字体变体当乘数算出来的，属于注水。本版按"一个码位一盒"重数：

| 表 | 条数 | 来源与口径 |
|---|---|---|
| 数学字母表 | **1,024 码位** | U+1D400–U+1D7FF 整块（𝐀–𝟿 等），一码位一 glyph 盒 |
| 运算符 / 关系 / 箭头 / 定界 / 大运算符 | ~600 | U+2200–U+22FF、U+27C0–U+27EF、U+2A00–U+2AFF 的可用子集 |
| TeX 命令 | ~200 | matplotlib mathtext 兼容子集（以其支持表逐条对照，落地时以对照结果为准） |
| **合计** | **1,800–2,400** | 达标线 **1,800** |

三条口径纪律（防注水）：

1. **组合序列不另计**（`\hat x`、`x^2`）——那是 §20.4 的 L1–L3 盒模型引擎，不是符号条目；
2. **字体变体不乘**（rm/bf/it/bb/cal/frak/sf/tt）——只声明"支持哪几档"，缺档走 fallback 并计入 miss；
3. **未分配 / 保留码位不计**。

行数 **8k–12k**（表 + 盒构造 + fallback miss 表）。验收：§20.4 的 50 表达式 × 3 宽度 golden，外加一份**符号覆盖率报告**——常用 500 符号集 miss ≤ 0.5%，整表 miss ≤ 3%，且每个 miss 必须能指出是"字体缺"还是"引擎缺"。

### 20.8 色表从 400 扩到 700–900，许可族 5 → 8

§20.1 定的是 400。按"尽可能多"再清点，还能加四族：

| 新增族 | 约数 | 许可 | 核实状态 |
|---|---|---|---|
| cmasher | ~250 | 待核（仓库 LICENSE 未逐条确认） | **未核** |
| gnuplot / pm3d 默认表 | ~120 | gnuplot 自身许可 | **未核** |
| VTK / ParaView | ~80 | BSD 系 | **未核** |
| palettable（wesanderson / tableau / cartocolors / lightbartlein） | ~90 | MIT（palettable 本体） | **未核** |

清点去重后约 **700–900**。两条硬规则：

1. **`_r` 反转不单独计数**——它是同一张表的参数，不是新表（matplotlib 报 166 是 83×2 的报法；本库按 83 计，`_r` 由 API 参数提供）；
2. **900 只在四族许可全部核实后才挂**；核不完就挂 700，**不预留注水的 200**。

许可管理：`data/colormaps/LICENSES.md` 从 5 条扩到 **8 条**（每族一条，含原文与出处链接），生成器把 SPDX 与来源写进产物头注释，`check_generated` 校验一致。行数 8k–10k → **10k–13k**。

---

## 21. 落地增量预算、战斗力排序与优先级

### 21.1 基线（`a527161` 实测）

`include + src` **166,211 行**。动画相关 **508 行**；样式相关 **426 行**；`scale/` **11 文件 635 行 / 7 种尺度**；`color/colormap.hpp` **42 行 / 5 张**；ticker = 5 个定位函数 + 1 个默认格式器；mathtext = **0**。

### 21.2 两条主线的增量

| 批 | 内容 | 行数 |
|---|---|---|
| A 样式 / 动画 / 联动（§5–§9） | 9 原语 + 120 装饰件 + 1,221 样式参数 + 动画内核 + 1,028 动词 + 63 缓动 + 编排 14 + 物理 3 + 时钟 8 + 联动 60 | **33k–53k** |
| B 图表语言专家级（§20，含 20.7 符号表 / 20.8 色表扩容） | 色表 700–900 + 刻度 30 类 + 尺度 41 + 数学排版 L1–L3 + 符号与命令 1,800–2,400 | **30.5k–41.3k** |
| C 第四曲线（§17.20–§17.23） | 图像后处理 209（满 443）+ 操作面板 900 + 导出预设 50 + 主题互导 41 + 终端矩阵 20 + 数据 op 400（预设/矩阵按 v0.5f 剔除后口径——错误清单 B7）（v0.5d 扩到 2,070，挪进 D 批） | **30.5k–44.5k** |
| D 三条新千级轴（§17.25–§17.27，v0.5d） | 字形合成 1,088→1,504 + 命名色 1,250 + 数据与统计算子 2,070→2,570 | **48.4k–85k** |
| **合计** | | **142k–224k**，终态约 **308k–390k 行** |

### 21.3 战斗力判据（不许拿行数当战斗力）

三项可测指标，落地前后各测一次：

| 指标 | 定义 | 现在 | 目标 |
|---|---|---|---|
| 用户代码行数 | 完成"40 图种增长动画出片"所需的用户侧代码 | 300–600 行 | **≤ 30 行** |
| 到文件时间 | 从想法到 mp4/gif 落盘 | 小时级 | 分钟级 |
| 外部依赖数 | 运行时 + 构建期 | 0 | **0（硬约束）** |

- **真提升清单**：动画内核、9 原语、导出 6×8 接线、ticker 全、色表、仿射节。
- **库存清单**：1,028 动词中约 80% 参数变体、1,221 样式中约 80% 相似的、色表第 200 张之后。
- **判定规则**：一项若不能让上述三个指标之一变好，就归库存，进 P3 而不是 P0。

### 21.4 golden LOD 闸（必须先立）

按 §5 + §7 + §20 全量出金标会到 **5,300 张以上**（1,221×4 + 120×3 + 9×10），CI 时间与仓库体积双爆。规则：

1. **金标配额**：每个目录/族只对"族代表 + 原语"出图，配额登记在 `devtools/golden_budget.json`；
2. **结构指纹兜底**：非代表项只跑结构指纹（现成能力）+ 参数往返，不出图；
3. **失败分级**：指纹不一致 = 阻断；代表金标不一致 = 阻断；其余 = 警告并归档；
4. **季度重采样**：把警告集里失败率高的项升为代表、替换旧代表，防止配额僵化。

**v0.5 追加的 golden 预算**（并入 `golden_budget.json`，不另开一套）：

| 来源 | 全量 | LOD 后 | 形式 |
|---|---|---|---|
| 图像后处理 443 项 × 2 张 | 886 | 族代表每族 6 张 + 原语 209 项各 1 张 ≈ **300** | 图 |
| 操作面板 900 条 | 900 | 全量（文本，成本≈0） | 文本快照 |
| 符号表 1,800–2,400 | — | 50 表达式 × 3 宽度 + miss 报告 | 图 + 报告 |
| 色表 700–900 | — | 每族 1 条参考条 = **8** | 图 |
| 百级轴（预设 50 / 矩阵 20 / 主题 41） | 111 | 全量（预设与矩阵是参数表，可纯文本） | 文本 + 少量图 |
| 三条新千级轴（§17.25–§17.27） | 1,088×2 + 1,250 + 2,070×6 = **15,846** | 字形 2,176 张（每张 < 1 KB）+ 命名色色块 1,250 + 数据算子数值文本 12,420 | 极小图 + 文本 |

结论：**新增"大图类"golden 不超过 320 张**，其余是文本或极小图（8×8 PGM 每张几十字节，整个字形集不到 200 KB）；这是"千级"能落地的实际前提。v0.5d 的 15,846 份看着吓人，但其中 12,420 份是**数值文本**（`%.17g` 一行一条，跑得比图快得多），真正占体积的只有字形 2,176 张。

### 21.5 唯一优先级（按此顺序，不并行）

| 批 | 内容 | 行数 | 交付物 |
|---|---|---|---|
| **P0** | 动画内核 + 9 原语 + 导出 6×8 接线 | 8k–12k | 40 段图表增长动画出 GIF/AVIF，末帧=标准图逐像素一致 |
| **P1** | ticker 全 + 色表 700（挂账数） | 13k–17k | 时间轴、对数轴、热力图、等高线全部受益 |
| **P2** | 仿射节 + 尺度 41 + 断轴/双轴 | 5k–6.3k | 窄屏断轴、双轴、极坐标；命中反算 O(1) |
| **P2.5** | 图像后处理 P 批（209）+ 符号与命令表（1,800） | 18k–25k | 抖动 / 量化 / 色调映射 / 色彩空间可选；公式能排版 |
| **P3** | 样式/动词数据全量（1,221 / 1,028） | 20k–30k | README 数字对齐；按需补 |
| **P4** | 多行标签 + mathtext L1 → L2 → L3 | 4.5k–6k + 0.8k | 公式标注；SVG/PDF 已有 TikZ 兜底 |
| **P5** | 操作面板 900 + 百级可用性轴（预设 / 主题互导 / 终端矩阵 / 数据 op） | 30.5k–44.5k | `--help` 自描述；文档数字自动生成 |

理由：P0 决定"能不能出片"，P1 决定"图看起来像不像专业工具"，P2 决定"窄屏与交互能不能用"，P2.5 是 v0.5 新增的**真战力批**（直接改善出图质量与公式表达，且不依赖别的块），P3 只是库存，P4 最贵且可降级，P5 是可用性批，排在能力之后。

### 21.6 里程碑映射（M0–M10 保留，加批次映射）

| 里程碑 | 对应批次 | 出口判据 |
|---|---|---|
| M0（MVP-0） | P0 的 1/3 | 20 样式 + 8 verb + 3 图种 + 120 张金标 |
| M2 | P0 完成 | 40 图种 × 1 出场可出片 |
| M4 | P1 完成 | ticker 30 域 + 色表代表族全绿 |
| M6 | P2 完成 | 断轴 / 双轴 / 极坐标 golden |
| M8 | P4 完成 | 50 表达式 × 3 宽度 |
| M9 | P2.5 完成 | 后处理 209 项 golden 全绿（2 色/16 色/256 色三档）+ 符号表 miss ≤ 0.5%（常用集） |
| M10 | P5 完成 | `--help` 覆盖 900 条；README 数字由 `capdesc stats` 生成 |

### 21.7 新增决策（并入 §18.6，编号 D13–D19）

本章触发 7 条决策，已并入 **§18.6 决策记录**，不在这里重复正文：

| 编号 | 一句话 |
|---|---|
| D13 | 非线性不进仿射链，边界＝归一化之后全仿射 |
| D14 | 尺度 41 种，通用栈与专家尺度都做 |
| D15 | 色表许可按族计 5 条，ColorCET 需署名 |
| D16 | 色表数据与代码分离、脚本生成、SPDX 标注 |
| D17 | golden 走 LOD：配额 + 结构指纹 |
| D18 | mathtext 基线 = matplotlib 子集 + Unicode Math |
| D19 | tier 事实与意图分离：代码 `C` / plan `intended_tier=A` / 卡片 `C (意图 A)` |

### 21.8 千级总账与 CapDesc 纪律（防"第二次 564 / 601 / 602"）

#### 21.8.1 三本账（先定口径，再谈数字）

| 账 | 定义 | 计数规则 | 例 |
|---|---|---|---|
| **K1 算法项** | 有独立 kernel 函数、参数 schema、golden | 一 kernel 一项；改参数值不算 | 抖动 16 种、尺度 41 种、调色板算法 10 种 |
| **T1 表项** | 纯数据行，可脚本生成，无算法 | 一行一项；`_r` / 量化档 / 字体变体不算 | 色表、符号、导出预设 |
| **G1 胶水项** | 组合已有 API，无新算法 | 单独报，**不计入能力数** | 操作面板 900、装饰件 120 |

千级只在 **K1 + T1** 上算。G1 再多也不改"能力数"——这是防止"200 组件 vs Qt 50"那类事故的唯一机械办法（与 §3.9 的"承重 / 端口"是同一套思维，粒度更细）。

#### 21.8.2 千级总账（累计，含 v0.3/v0.4 已规划项）

| 轴 | 级别 | 现状 | 目标 | 本版状态 |
|---|---|---|---|---|
| 样式 | T1 | 0 | 1,221 | v0.3 规划 |
| 动画动词 | K1 + 参数 | 508 行 | 1,028 | v0.3 规划 |
| 图像后处理 | K1 | 0 | 209 → 443 | **v0.5 新增** |
| 符号与命令表 | T1 | 0 | 1,800–2,400 | **v0.5 新增** |
| 色表 | T1 | 5 | 700–900 | **v0.5 上调（原 400）** |
| 操作面板 | G1 | 0 | 900 | **v0.5 新增** |
| 刻度 | K1 | 5 个定位函数 + 1 格式器 | 30 类 | v0.4 |
| 尺度 + 仿射 | K1 | 7 种 / 635 行 | 41 | v0.4 |
| 导出预设 | T1 | 6 格式 × 8 选项 | 120 | v0.5 |
| 主题互导 | K1 | 0 | 41 格式 | v0.5 |
| 终端能力矩阵 | T1 | 0 | 120 | v0.5 |
| 数据与统计算子 | K1 | 未清点（`capdesc scan` 待跑） | **2,070 → 2,570**（原 400） | **v0.5d 上调（§17.27）** |
| 字形合成 | T1 + K1 | 0 | **1,088 → 1,504** | **v0.5d 新增（§17.25）** |
| 命名色 | T1 | 0 | **约 1,250** | **v0.5d 新增（§17.26）** |

#### 21.8.3 CapDesc 字段（一张表管所有轴）

| 字段 | 必填 | 说明 |
|---|---|---|
| `name` | ✓ | 唯一；`snake_case` 或 `:cmd` |
| `category` | ✓ | 轴名（`dither` / `colormap` / `cmd` / `scale` …） |
| `level` | ✓ | `K1` / `T1` / `G1` |
| `params` | ✓ | JSON schema；`--help`、UI、文档三处都从它生成 |
| `kernel` | K1 必填 | 函数限定名；T1/G1 为 `null` |
| `golden` | K1/T1 必填 | golden tag 或文本快照名 |
| `deps` | ✓ | 恒为 `none`；非 `none` 直接 fail（零依赖硬化） |
| `origin` | 选填 | 如 `inspiration:gmic/floyd_steinberg`；仅内部，禁出现在公开头与 `api.md` |
| `since` | ✓ | 引入版本；退役清单（§18.4）靠它 |

#### 21.8.4 机检五项（`tools/check_capdesc.py`）

1. **无未登记项**：代码里出现的 `kernel_*` / `:cmd` 必须都在表里；
2. **无重复名、无死项**：`kernel` 指针不可达即 fail；
3. `level=K1` 必须有 `golden`，且 golden 文件存在；
4. `deps != none` 一律 fail；
5. **文档数字比对**：`capdesc stats` 的输出与 `README` / 本文档里的数字逐字一致，不一致即 fail。

#### 21.8.5 数字红线

`README`、本文档、幻灯片、发布会材料里的**任何能力数字**，只能来自 `python tools/capdesc.py stats --json`，人工写的一律 fail。

理由不用再解释：门面复测里 564 / 563 / 601 / 602 / 37 / 35 六个数字在三处互相矛盾，根因就是"人手写数字"。

#### 21.8.6 不凑数承诺（四条否定，写死）

1. **图种不做千级**：1,000 只能靠 combo 混算，违反"原语型才计数"。三本账分开报：原语 293 / combo 27（上限 300，且全部 `composed_of` 标注）/ 派生不计。
2. **滤镜不做千级**：自研上限 **443**（§17.20.4）；再往上必须调 G'MIC 二进制，破零依赖。
3. **色表不按乘数注水**：`_r`、量化档、字体变体都不计项。
4. **语法糖不当 op**：别名、只改默认值的、需要辅助图的，一律不进 K1。

---

## 22. 附录

> v0.3 中本章编号为 §19；v0.4 新增 §20/§21 后顺延为 §22。

### 22.1 术语表

| 术语 | 含义 |
|---|---|
| Scene IR | `scene::Scene` 持有的命令序列，一帧一份 |
| 后处理 | 动画不改图种代码，只在已有 Scene 上按进度改写 |
| 安全阀 | 未启动时 `progress()` 返回 1.0 |
| 组（Group） | `GroupOp` 包住的一段几何；组内才是数据 |
| 样式参数模型 | 1,221 个样式 = 参数集 + 少量专属装饰 |
| 原语 | 9 个闭合的绘制自由度（stroke/fill/stamp/warp/offset/modulate/composite/tile/clip），数量此后不变 |
| 装饰件 | 120 个具名效果，由原语 + 默认参数组合，必须声明 `composed_of` |
| NarrationStep | 叙事时间轴的一行：何时 / 多长 / 怎么缓 / 对谁 / 做什么 |
| NarrationState | 叙事的状态机，双 tick 口径，未 start 时 progress 恒 1.0 |
| Narrate | 8 个叙事 verb 的枚举（Chapter / Say / Focus / Reveal / Transform / Compare / Pace / Exit） |
| ResolvedTarget | 四种寻址归一化后的结果：kind + index + qualified（名字永远跟着走） |
| L1 / L2 / L3 | 数量可信度分级：能单独出图+golden / 与同族共享内核 / 只有名字 |
| MVP-0 | 最小可用版本：20 样式 + 8 verb + 3 图种 + 1 导出 + 120 张 golden（20×3×2 色深） |
| 降级矩阵 | 20 族 × 4 色深 = 88 张基准图 |

### 22.2 现有文件索引

```
include/termchart/scene/scene.hpp
include/termchart/scene/command.hpp
include/termchart/scene/builder.hpp
include/termchart/chart/animation.hpp
include/termchart/chart/scene_animation.hpp
include/termchart/math/scalar/easing.hpp
include/termchart/app/animation.hpp
include/termchart/math/interpolate/interp_1d.hpp
include/termchart/math/interpolate/interp_2d.hpp
include/termchart/math/interpolate/interp_scattered.hpp
include/termchart/chart/spatial4d/rotation_anim.hpp
include/termchart/backend/web/animation_scheduler.hpp
include/termchart/backend/adapter/web/animation_frame.hpp
include/termchart/widget/core/animation_driver.hpp   （生成组件，非驱动）
include/termchart/render/damage.hpp
include/termchart/render/diff.hpp
include/termchart/interaction/crosshair.hpp
include/termchart/interaction/brush.hpp
include/termchart/interaction/legend_toggle.hpp
include/termchart/gui/hover_chart.hpp
```

### 22.3 修订记录

| 版本 | 日期 | 变更 |
|---|---|---|
| v0.1 | 2026-12-19 | 首稿：现状盘点 + 五层设计 + 12 条防雷 + 5 档里程碑 |
| v0.2 | 2026-12-20 | 样式层 5 → 305（10 家族），新增参数模型、签名细节、P0–P3 优先级；**动画层 4 类原语 → 94 动词（7 组，6 算子 + 12 专属）**；**缓动 7 → 31 条 + 4 类参数化**；**新增物理动画（Spring 解析解 / Inertia / SmoothDamp）、FLIP、scrub、帧调度**；Stagger 4 → 6 策略；组合算子 7 个；时钟 5 → 8 类；**新增 §4.2 算法并集：13 个数学内核统一归 `math/`**；防雷 R13–R17；里程碑 M0–M6 重排 |
| **v0.3** | **2026-12-20** | **样式层 305（10 家族）→ 1,220（20 家族）**，新增 K 数据新闻 / L 游戏像素 / M 科学 / N 金融 / O 工业 HUD / P 音频 / Q 街头 / R 建筑 / S 二次元 / T 天文 十族；**装饰原语 20 → 60 → 再切成「原语 9（闭合）+ 装饰件 120」**；**主题槽位 3 → 6，组合 7,320**；P0 20 → 60、P1 50 → 160、P2 100 → 520、P3 135 → 480；**动画层 94（7 组）→ 1,028（12 组）**，新增 H 图表专项 200 / I 叙事 80 / J 反馈 60 / K 加载空态 60 / L 庆祝 48；**算子 6 → 8（+ `path` / `light`）**；**缓动 31 + 4 类 → 63 条 + 8 类**；**新增 §18 工程化补齐：把 3,400 拆成 L1 920 / L2 2,480 两级、补 8 字段验收模板、定 MVP-0（20 样式 × 3 图种 × 2 色深 = 120 张 golden）、列退役清单 7 项与决策记录 D1–D10**；**新增 §17 第三增长曲线（17.12–17.18）：brushing & linking 6 类 60 条、渲染精度阶梯 8 档、自省 12 类因果查询、性能计数器 16 指标 × 3 粒度、故事模板 12 × 6 步 × 24 locale、样式插值 8 参数类 × 4 空间 = 32 条，合计约 300 项**；**新增 §17 第二增长曲线：图种 140+ → 320、叙事时间轴表（表行 + 8 verb 枚举 + 双时钟状态机 + 未 start 恒终态安全阀）、a11y 40 条、i18n 24 locale × 4 类、导出 6 格式 × 8 选项、主题生成器 8 算法 × 12 来源、插件 3 类、LOD 5 级、手势 120 条；合计约 740 个可数新增项，整库可数项到约 3,100**；里程碑 M0–M6 → **M0–M8**；测试策略新增 catalog 一致性、主题矩阵、样式降级、动画配方、幂等五类 |
| **v0.4** | **2026-12-28** | 现状锚点 `6f04837`/`c0b6b36` → **`a527161`**，新增 §3.9 实测复核（166,211 行 / 1,498 头 / 单头 75,680 行 / 445 组件 / 70 图种 / 缓动 7 条 / 色表 5 张 / mathtext 0）；**新增 §20 图表语言专家级扩容**：色表 ~400 张（5 族 / 许可 5 条）、刻度 Locator 15 + Formatter 15 + 终端宽度预算、尺度 41 种（5 族）+ 仿射节（边界：归一化后全仿射，机检）、数学排版 L1–L3（基线 matplotlib mathtext 子集）；**新增 §21 增量预算**：两条主线 53.5k–79.3k 行（基线 +32%–+48%）、战斗力三项判据、golden LOD 闸、唯一优先级 P0–P4、决策 D13–D19；§1–§19 原样保留 |
| **v0.4a** | **2026-12-28（补）** | 按本地落地结果修正 §3.9 组件层事实：**双 CRTP 底座 + 显式 `final` 类**（弃用单底座 `IdentityComponent`）；`gen_api_docs.py` 展开 widget 宏使 209 行为组件重回 `api.md`；契约卡 445（209+236）；新增 `test_component_identity.cpp` 与 `test_identity_components.py`；`-Werror` 全量构建修复；`ctest` 97/97、`tools/tests` 45/45、`check_all` 15 项；**新增决策 D19**（tier 事实与意图分离：代码 `C`、plan `intended_tier=A`、卡片 `C (意图 A)`） |
| **v0.5** | **2026-12-28** | **新增第四增长曲线（§17.20–§17.23）**：图像后处理目录 **209 → 443**（11 族，逐族项数与行数，六条"才算数"判据）、操作面板 **900 条**（G1，10 类）、百级可用性轴 4 条（导出预设 120 / 主题互导 41 / 终端矩阵 120 / 数据 op 400）；**§20.7 符号与命令表 1,800–2,400**（纠正"3,000+"的注水算法，按码位重数）、**§20.8 色表 400 → 700–900**（新增 cmasher / gnuplot / VTK / palettable 四族，许可族 5 → 8，`_r` 不计项）；**§21 预算扩为 A/B/C 三批：94k–139k（基线 +57%–+84%），终态约 260k–305k 行**；新增 **P2.5 / P5 两个批次与 M9 / M10 两个里程碑**；**§21.8 千级总账与 CapDesc 纪律**（三本账 K1/T1/G1、9 字段、5 项机检、数字红线、四条不凑数）；决策 **D20（G'MIC 只作清单）/ D21（三本账）/ D22（四条否定）**；§0.3 变更表、目录、§17.19 追加批次表同步 |
| **v0.5a** | **2026-12-28** | **A 族（手绘与艺术）新增 A81 graphite-draft**：铅笔草稿（叠描 + 帧间锁定手抖）；同时立 **A 族族级规则**——手抖唯一来源 `hash(seed, path_id, quantize(arc_len))`，禁 `rand()`，沿弧长参数化 / 每 pass 独立 seed / 输出钳回 `[0,1]` 三约束，A01–A81 全部适用（顺手修掉 `SketchPen` 按遍历顺序取随机数导致"动画里线在呼吸、GIF 逐帧 diff 全红"的实测痛点）；**新增防雷 R28 手抖漂移**（4 条验收，含 `grep rand` 为空） |
| **v0.5b** | **2026-12-28** | **新增 §10.1 多后端适配（核心）**：`render/sampler.hpp`（cell / pixel 双采样器）、`render/capability.hpp`（每后端能力 manifest）、`style/tex.hpp`（~20 个归一化连续域纹理函数 `f(u,v)`）、`style/params.hpp` 参数三分类（geometry / density / device）、`gen_style_presets.py` 输出 `required_caps` + `degrade_chain`、§13 golden 改为"每族代表 × 能力位矩阵"（8,547 → 约 140 张 + sentinel）；**三条不变量**（样式不含绘制代码 / 纹理与抖动只在连续域 / 降级靠能力位固定链）；成本 **4.5k–6k 行**；**参数口径修订**：A07 `alpha=0.85`→`density_gain=0.85`、A08 `alpha=0.4`→`density_gain=0.4, overprint=true`、A14 `multiply=true`→`overprint=true`、I02 `alpha=0.3`→`density_gain=0.3`；**新增防雷 R29 两域语义漂移**（4 条验收，含 `grep alpha=` 为空） |
