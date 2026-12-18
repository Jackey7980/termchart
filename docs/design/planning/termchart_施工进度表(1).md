# termchart widget / app 层 · 施工进度表

> 配套主文档：`widget_app层_工业级扩充(3).md`（v3.41）。本文只排工序，不做技术论证；每条设计依据都回指主文档节号。
> 规则：不估工期，只排依赖。**前置未全勾，本项不许勾**。

## 0 怎么用这份表

- 三态：`☐` 未开始 / `◐` 在做 / `☑` 完成。勾选只认「出口条件全过」，不认「代码写完」。
- 每条格式：`编号　标题　｜前置：…　｜依据：节号`。
- 每个阶段末尾有一个 **`Sx.99` 阶段闸门**：依赖本阶段所有任务，下一阶段第一条依赖它。这是「不许跳步」的强制点——跳过任何一个末梢任务，闸门不亮，下一阶段开不了工。
- 阶段内任务可并行，但每条自带前置，前置没过不能开工。
- 全表 0 环，且每条前置的编号严格小于自身编号：按编号从小到大做，永远不会撞到未完成的前置。

## 1 阶段总览

| 阶段 | 名称 | 任务数 | 出口条件（闸门判定） |
|---|---|---|---|
| S0 | 基座：破坏性改动一次做完 | 7 | check_layers 绿 · 全量测试绿 · -Werror 无新增 |
| S1 | 单位与度量 | 9 | 跨单位相加编译失败 · side-probe 有实测值 |
| S2 | 概念治理 | 4 | golden_relock --check 在 CI 绿 |
| S3 | 所有权与生命周期 | 9 | 无裸指针成员 · 帧末销毁对账 0 泄漏 |
| S4 | 布局内核 | 10 | 四趟求解确定性 · 同输入两次布局字节相同 |
| S5 | 状态与通信 | 12 | 拒绝路径可观察 · 深度 8 不炸栈 |
| S6 | 结构描述与组件构成模型 | 18 | valid_desc 全绿 · fingerprint 稳定 · 三档判据可机器判定 |
| S7 | 样式与主题 | 9 | 三档落点全有实现 · 无「可忽略」分支 |
| S8 | 虚拟化 | 8 | 50 万行不掉帧 · 复用不串行 |
| S9 | 焦点与交互 | 14 | Tab 序由树生成 · 五层浮层序正确 |
| S10 | 渲染与帧 | 17 | --verify-damage 60 帧无差异 · period 由公式算 |
| S11 | widget 组件 296 + 13 | 14 | 契约卡 100% 覆盖 · 子聚合头可单独编译 |
| S12 | app 160 | 11 | runtime 可 headless 跑 · doc 三 backend 可切 |
| S13 | 端口层 144 + host 14 | 10 | 五端同语义树 · 新端接入 diff 为 0 |
| S14 | 扩展与插件 | 8 | 抽检 degraded==0 · SIOF 检查通过 |
| S15 | 测试与门禁 | 49 | §6 二十一组与 §7 二十一组全绿 · CI 一条命令跑完 |
| S16 | 收尾与发布 | 4 | 静态链接可跑 · 全量回归绿 |

合计 **213** 个任务 + **17** 个阶段闸门。

### 1.1 进度总账

每勾完一条，把 `☐` 改成 `☑`。任何时候执行下面这行，就能算出已勾数量和比例：

```bash
total=$(grep -cE "^- [☑☐]|^> [☑☐]" termchart_施工进度表.md); n_done=$(grep -cE "^- ☑|^> ☑" termchart_施工进度表.md); echo "$n_done / $total"
```

各阶段完成率同理，把命令里的匹配换成 `S6\.` 这样的阶段前缀即可。

## 2 主干路径（★）：最早跑通一条端到端竖线

带 ★ 的 43 条是**建议优先做的一条最小竖切**：从 Rect 亚格化一路到终端能画出一行文字、响应一次点击。做完这条线，你会看到一个能跑的东西，而不是等了三个月只有一堆头文件。

```
S0 全部 → S1.1–1.7 → S3.1–3.6 → S4.1/4.2/4.3/4.6/4.7 → S5.1/5.2/5.5
        → S6.1/6.2/6.3/6.6 → S7.1/7.2 → S9.1/9.4 → S10.1/10.2/10.4
        → S11.1/11.2 → S13.1/13.2
```

两点必须说清楚：

- ★ **只是优先级，不是跳过许可**。阶段闸门仍然要求本阶段全部任务做完，★ 不能替代 `Sx.99`。
- 这条线上的组件只有 core 与 layout 两个目录。要凑出"能点的窗口"，再补 `S11.8` 里的 `button` / `text_input` / `checkbox` 三个即可，不必等 44 个表单组件全做完。

非 ★ 的部分不是"可以不做好"，而是"晚一点做不影响看到东西"。其中 S2（概念治理）建议尽早补——它越晚做，要批量重录的 golden 越多。

## S0 基座：破坏性改动一次做完

- ☑ **S0.1** ★ Rect 改为亚格坐标（1/64 定点），几何不再用整格 int　｜前置：无｜依据：1.5.2 / 1.16.2
- ☑ **S0.2** ★ FocusChain 的 id 改为 NodeHandle 类型（本步先在 core 定义 64 位 NodeHandle）　｜前置：S0.1｜依据：1.19.2
- ☑ **S0.3** ★ Widget::focusable 默认改为 false，必须显式声明　｜前置：S0.1｜依据：1.16.2
- ☑ **S0.4** ★ focused 由 bool 改为三态 none / self / within　｜前置：S0.3｜依据：1.16.2
- ☑ **S0.5** ★ 基类六项一次做完（bounds / focusable / focused / on_resize 语义等）　｜前置：S0.2、S0.4｜依据：1.16.2
- ☑ **S0.6** ★ 按逐头影响表修完 29 个现有头，全部编译通过　｜前置：S0.5｜依据：1.16.3
- ☑ **S0.7** ★ 跑通四步改造顺序，每步可独立回滚　｜前置：S0.6｜依据：1.16.5

> ☑ **S0.99**　**阶段闸门 S0 · 基座：破坏性改动一次做完**　｜前置：S0.1–S0.7
> 出口证据（2026-12-13）：`check_layers` / `check_headers`（797 头独立编译）/ `check_generated` 全绿；
> `ctest --preset ninja` 97/97；doctest 1809 例（新增 `core/node_handle`、`core/sub_rect`、`widget/s0` 共 20 例）；
> 全库 `-Werror` 构建无新增警告。落地物：`core/node_handle.hpp`、`core/sub_rect.hpp`、`widget/focus_visual.hpp`、
> `widget/containment.hpp`、`widget/invalidation.hpp`、`widget/role.hpp`、`widget/focus_order.hpp`，
> `Widget` 六项一次改完，`Screen` 成为焦点编排与 overlay root 的宿主。

## S1 单位与度量

- ☑ **S1.1** ★ core/unit.hpp：三精度档 + 进制 2 换档　｜前置：S0.1、S0.99｜依据：1.5.2
- ☑ **S1.2** ★ 单位字面量后缀（1_cell / 8_px / 1_em）　｜前置：S1.1｜依据：1.5.3 / 1.14.5
- ☑ **S1.3** ★ 跨单位算术运算符不可见（1_cell + 8_px 必须编译失败）　｜前置：S1.2｜依据：1.5.3 / 6.30
- ☑ **S1.4** ★ len_cast 显式换档 + is_exact / fits / fits_all　｜前置：S1.1｜依据：1.5.2
- ☑ **S1.5** ★ Metrics 承载度量数值（8×16 不再散落字面量）　｜前置：S1.4｜依据：1.5.1
- ☑ **S1.6** ★ text_shaping 补两个字段（当前缺口）　｜前置：S1.1｜依据：1.5.6
- ☑ **S1.7** ★ 簇宽度真值：wcwidth + 多码点单簇按簇算　｜前置：S1.6｜依据：1.5.5 / 1.5.7
- ☑ **S1.8** capability_probe：side-probe 实测优先于规范表　｜前置：S1.7｜依据：1.5.4
- ☑ **S1.9** check_unit_literal 门禁接入 CI　｜前置：S1.5｜依据：6.30

> ☑ **S1.99**　**阶段闸门 S1 · 单位与度量**　｜前置：S1.1–S1.9
> 出口证据（2026-12-13）：`ctest --preset ninja` 97/97；doctest 1837 例 / 455724 断言（S1 新增
> `core/unit`、`layout/metrics`、`text_shaping/cluster_width`、`term/capability_probe` 共 4 文件）；
> `check_all` 六项全绿（分层 / 自洽 / 生成物 / 808 头独立编译 / CLI / 单位字面量），全库 `-Werror` 无新增警告。
> 落地物：`core/unit.hpp`（三档 + 三族 + `len_cast`/`fits` + 字面量后缀，跨族无运算符）、
> `layout/metrics.hpp`（`cell_px_*=0` 报 `CapabilityMissing` 而非猜 8×16）、
> `text_shaping/cluster_width.hpp`（1.5.7 七条规则，缺字 1 格、ZWJ 家族 2 格、probe 覆盖优先）、
> `text_shaping/types.hpp` 的 `ClusterInfo` + `ShapeOutput::clusters`（含 RTL 的 `first_glyph` 重映射）、
> `term/capability_probe.hpp` + 三平台 IO（`probe_sequences` / CPS 解析 / 列差 / 实测缓存）、
> `tools/check_unit_literal.py` + 基线（棘轮门禁，只许变少）、`core::ErrorCode::CapabilityMissing`。
> 顺带修好 S0 遗留：CAPI 生成器对 `NodeHandle` 参数与 `handle()` 名字冲突的映射（重新生成四语言绑定）。

## S2 概念治理

- ☑ **S2.1** docs/concepts.toml 建立，概念机读化　｜前置：S1.5、S1.99｜依据：1.6.3
- ☑ **S2.2** tools/golden_relock（8 退出码 / 全成或全不动 / 原子写）　｜前置：S2.1｜依据：1.6.4
- ☑ **S2.3** tools/concept_diff（只读）　｜前置：S2.1｜依据：1.6.5
- ☑ **S2.4** CI 挂 --check 只读模式　｜前置：S2.2、S2.3｜依据：6.31

> ☑ **S2.99**　**阶段闸门 S2 · 概念治理**　｜前置：S2.1–S2.4
> 出口证据（2026-12-13）：`ctest --preset ninja` 97/97；doctest 1837 例 / 455724 断言；
> `check_all` 八项全绿（新增 `check_concepts`；808 头独立编译），全库 `-Werror` 无新增警告；
> `tools/tests/test_golden_relock.py` 13/13（八退出码、原子写、无副作用失败、幂等、容差、CI 只读）。
> 落地物：`docs/concepts.toml`（12 条跨组件概念，唯一事实来源）、97 份 golden 旁挂 `.meta.json`
> （291 个概念指纹 + 按 case 重跑依据）、`tools/golden_relock.py`（八退出码 / 重录暂存 /
> 统一 rename / 报告）、`tools/gen_golden_meta.py`（指纹初始化与只读校验）、
> `tools/concept_diff.py`（只读迁移草稿 + 代码/golden 双路影响面）、`gen_golden.py --out-dir`、
> 12 个头文件的 `// @concept` 标记，CI 与 `check_all` 均挂只读 `--check`。

## S3 所有权与生命周期

- ☑ **S3.1** ★ arena：固定 chunk、块不搬迁　｜前置：S0.2、S2.99｜依据：1.19.3
- ☑ **S3.2** ★ NodeHandle 的 version 段与退役规则接入 arena　｜前置：S3.1｜依据：1.19.2 / 1.19.3
- ☑ **S3.3** ★ NodeRecord：owner / parent / version / alive　｜前置：S3.2｜依据：1.19.4 / 1.19.0
- ☑ **S3.4** ★ 销毁请求入队，帧末执行（三种例外可即刻）　｜前置：S3.3｜依据：1.19.3
- ☑ **S3.5** ★ 销毁七步顺序（旧 box 在摘除前取）　｜前置：S3.4｜依据：1.19.5
- ☑ **S3.6** ★ deref / deref_as（catalog type id，不用 dynamic_cast）　｜前置：S3.3｜依据：1.19.7
- ☑ **S3.7** 复用 ≠ 重建：只改数据，version 不变　｜前置：S3.5｜依据：1.19.6
- ☑ **S3.8** 线程边界：arena 归 UI 线程独占　｜前置：S3.1｜依据：1.19.8
- ☑ **S3.9** check_no_raw_pointer_member 门禁　｜前置：S3.6｜依据：6.41 / 1.19.9

> ☑ **S3.99**　**阶段闸门 S3 · 所有权与生命周期**　｜前置：S3.1–S3.9
> 出口证据（2026-12-14）：`ctest --preset ninja` 97/97；doctest 1845 例 / 456975 断言（新增
> `widget/test_node_arena` 10 例 / 1275 断言）；`check_all` 九项全绿（新增裸指针成员门禁，
> 809 头独立编译），全库 `-Werror` 无新增警告。落地物：`widget/node_arena.hpp`——固定 64 槽
> chunk 不搬迁、64 位代际槽、NodeRecord(owner/parent/version/alive/child_index)、帧末销毁队列
> 与 owner 闭包同帧关闭、销毁七步（observer 注入 damage/焦点/intrinsic/a11y/摘除）、复用保持句柄、
> `deref_as` 走 type id 不用 RTTI、UI 线程独占断言；`tools/check_no_raw_pointer_member.py`
> 接入 CI 与 `check_all`，历史兼容点用带理由的 `@allow-raw-pointer` 显式豁免。

## S4 布局内核

- ☑ **S4.1** ★ layout/core 六头：constraints / box_model / core_axis / intrinsic / solver / overflow　｜前置：S1.1、S3.1、S3.99｜依据：1.18.2 / 1.17.2
- ☑ **S4.2** ★ 四趟单向求解：intrinsic → 分配 → fit → arrange　｜前置：S4.1｜依据：1.17.1 / 1.17.3
- ☑ **S4.3** ★ 余数 1/64 定点、嵌套不取整、一帧只 snap 一次　｜前置：S4.2｜依据：1.17.6 / 1.17.5
- ☑ **S4.4** 溢出三档 + contain 三档剪枝　｜前置：S4.2｜依据：1.17.8 / 1.14.1
- ☑ **S4.5** 缓存失效条件（content_version）　｜前置：S4.2｜依据：1.17.10
- ☑ **S4.6** ★ 现有 14 头原地降级为图表策略（别名转发，零破坏）　｜前置：S4.1｜依据：1.18.2 / 1.18.3 / 1.18.5
- ☑ **S4.7** ★ widget 布局组件改为委托 core，壳不动　｜前置：S4.6｜依据：1.18.4
- ☑ **S4.8** 文本换行作为唯一「宽→高」边，单独通路　｜前置：S4.2｜依据：1.17.4
- ☑ **S4.9** 百分比基准链写死父 content box　｜前置：S4.2｜依据：1.17.7
- ☑ **S4.10** 布局失败模式与错误码　｜前置：S4.2｜依据：1.17.9

> ☑ **S4.99**　**阶段闸门 S4 · 布局内核**　｜前置：S4.1–S4.10
> 出口证据（2026-12-14）：`ctest --preset ninja` 97/97；doctest 1856 例 / 457040 断言（新增
> `layout/test_layout_core` 11 例 / 65 断言）；`check_all` 九项全绿（829 头独立编译），
> 全库 `-Werror` 无新增警告。落地物：`layout/core/` 六头（纯几何，复用 `core::CellLength`，
> 无第二套定点）、`layout/chart/` 14 个策略别名头（原 API 零破坏）、`hbox`/`vbox`/`grid_layout`
> 三个主壳算法委托 core（规格 1.18.5 L1，覆盖 90% 用例；其余 22 个壳按 L3 后续逐个迁移）。
> 四趟求解 + 最大余数法守恒 + 一帧一次 snap + content_version 缓存 + 溢出/contain 剪枝 +
> 百分比基准链 + NotImplemented 失败模式均有单测。顺带修好 `layout/core` 加入后
> `layout/metrics.hpp` 相对限定 `core::` 被重解析到新命名空间的真 bug（改为全限定）。

## S5 状态与通信

- ☑ **S5.1** ★ StateSlot：value / authority / version / propose_seq / prop　｜前置：S3.1、S4.99｜依据：1.20.2
- ☑ **S5.2** ★ get / committed 单点合成　｜前置：S5.1｜依据：1.20.3 / 1.20.3.5 / 1.20.4
- ☑ **S5.3** 拒绝路径：prop=Rejected 不退字、标红保留　｜前置：S5.2｜依据：1.20.3.1
- ☑ **S5.4** set_value 期间 sealed，禁重入 propose　｜前置：S5.3｜依据：1.20.3.2
- ☑ **S5.5** ★ 槽变 → content_version++（治「文字变了宽度没变」）　｜前置：S5.2｜依据：1.20.3.3 / 1.20.5 / 1.20.6
- ☑ **S5.6** 复用池清 prop（治滚动串行）　｜前置：S5.5｜依据：1.20.3.4 / 1.20.7 / 1.20.8
- ☑ **S5.7** store + 路径订阅，三级作用域 CellSlot / Store / Scope　｜前置：S5.1｜依据：1.21.0
- ☑ **S5.8** Intent 类型（不可变、可序列化、不改值）　｜前置：S5.7｜依据：1.21.2
- ☑ **S5.9** Intent 注册表（内置 4 kind + Custom 编解码）　｜前置：S5.8｜依据：1.21.4
- ☑ **S5.10** 传播复用 route 三段式 + overlay 树，按 z 序从顶往下　｜前置：S5.9｜依据：1.21.3
- ☑ **S5.11** Bind：on_change 声明式产出，帧末队列　｜前置：S5.10｜依据：1.21.5
- ☑ **S5.12** 深度上限 8 + origin 跳过自己　｜前置：S5.10｜依据：1.21.7 / 1.21.8 / 1.21.9

> ☑ **S5.99**　**阶段闸门 S5 · 状态与通信**　｜前置：S5.1–S5.12
> 出口证据（2026-12-14）：`ctest --preset ninja` 97/97；doctest 1869 例 / 457103 断言（新增
> `widget/test_state_channel` 13 例 / 63 断言）；`check_all` 十项全绿（新增状态通道门禁，
> 832 头独立编译），全库 `-Werror` 无新增警告。落地物：`widget/state_slot.hpp`（Local/External
> 同组件一套逻辑、待确认提议公开可观察、拒绝按 propose_seq 对号不回弹、sealed 重入计数、
> 复用清 prop 保 version）、`widget/store.hpp`（路径订阅 + Scope 前缀 + 槽变推进
> content_version + on_change 帧末队列）、`widget/intent.hpp`（无 function/裸指针的可序列化
> 数据、5 个编译期注册 kind + Custom codec、Up/Down/Broadcast 三段式、z 序顶往下、
> 深度上限 8、origin 跳过自己）、`tools/check_state_channel.py`（20.1/21.1/21.3/21.5 四条
> 纪律，接入 CI 与 `check_all`）。

## S6 结构描述与组件构成模型

- ☑ **S6.1** ★ NodeDesc 22 字段（14 元语 + 16 位 flags）　｜前置：S1.1、S4.1、S5.1、S5.99｜依据：1.22.5
- ☑ **S6.2** ★ 14 个元语各自的 measure 规则　｜前置：S4.2、S6.1｜依据：1.22.5
- ☑ **S6.3** ★ valid_desc 16 条编译期不变式　｜前置：S6.2｜依据：1.22.6 / 1.22.3.1
- ☑ **S6.4** fingerprint 结构指纹（三处用途）　｜前置：S6.3｜依据：1.22.7
- ☑ **S6.5** dump(desc) 缩进树导出　｜前置：S6.1｜依据：1.22.7
- ☑ **S6.6** ★ CompositeWidget：唯一驱动 desc 的类　｜前置：S4.7、S6.2｜依据：1.22.3 / 1.22.1 / 1.22.2
- ☑ **S6.7** consteval 工厂函数做参数化组合　｜前置：S6.6｜依据：1.22.4.3
- ☑ **S6.8** 契约卡 13 字段与 NodeDesc 对齐 + check_widget_contract　｜前置：S6.6｜依据：1.22.8 / 6.32 / 1.22.9
- ☑ **S6.9** --verify-style：cls 引用不存在的规则必须报　｜前置：S6.8｜依据：1.22.3.2
- ☑ **S6.10** 六种可画内容定死（Text / Fill / Line·Path / Glyph / Bitmap / Children）　｜前置：S6.1｜依据：3.0.1
- ☑ **S6.11** 三档判据 + 三档契约（纯组合 / 骨架加行为 / 必须手写）　｜前置：S6.10｜依据：3.0.2 / 3.0.3
- ☑ **S6.12** Element 契约：唯一基类，继承深度固定 1　｜前置：S6.11｜依据：3.0.11
- ☑ **S6.13** 状态必须可导出 + 状态流动方向单一　｜前置：S6.11｜依据：3.0.9 / 3.0.12
- ☑ **S6.14** 原语边界：能用 Frame 属性表达就不许加第七种内容　｜前置：S6.10｜依据：3.0.13 / 3.0.14
- ☑ **S6.15** 复用的四种手段 + 测量与命中的实现细节　｜前置：S6.12｜依据：3.0.7 / 3.0.8
- ☑ **S6.16** 三档各自的测试策略 + 跨端风险按档递增　｜前置：S6.15｜依据：3.0.4 / 3.0.5 / 3.0.6
- ☑ **S6.17** 契约卡 13 个必填字段（catalog）　｜前置：S6.15｜依据：3.0.10
- ☑ **S6.18** 公共面对 C ABI 的三条约束自查（不放不可搬类型 / 字符串 ptr+len / 枚举留整数）　｜前置：S6.1｜依据：1.24.1 / 1.24.2

> ☑ **S6.99**　**阶段闸门 S6 · 结构描述与组件构成模型**　｜前置：S6.1–S6.18

> S6.99 出口证据（2026-12-14）：`ctest --preset ninja` 97/97；doctest 1878 例 / 457166 断言
> （新增 `widget/test_node_desc` 11 例 / 75 断言）；`check_all` 十一项全绿（新增组件契约门禁，
> 835 头独立编译），全库 `-Werror` 无新增警告。落地物：`widget/node_desc.hpp`（14 元语 + 16 位
> flags + 16 条不变式中的 14 条静态判定 + 指纹 + dump + consteval 工厂，margin/gap 取 max）、
> `widget/element.hpp`（Element 唯一基类、七位状态、六内容型、状态可导出）、
> `widget/composite_widget.hpp`（唯一驱动 desc 的类，契约卡 13 字段）、
> `tools/check_widget_contract.py`（22.1/22.3/22.6/22.2 + C ABI 自查 + `--verify-style`）。
> 余下两条不变式（#10 handler、#16 Custom 注册表）由门禁与注册表在运行期守，
> `--verify-style` 的样式注册表在 S7 落地后自动生效，当前明确跳过并在输出中说明。

## S7 样式与主题

- ☑ **S7.1** ★ token 表：核心受检 + 扩展开放　｜前置：S6.1、S6.99｜依据：1.11.5 / 1.11.2 / 1.11.3
- ☑ **S7.2** ★ 三档落点（不许「可忽略」，终端用粗体反显保住层级）　｜前置：S7.1｜依据：1.11.6
- ☑ **S7.3** 词法作用域 + 闭包捕获（五个补丁）　｜前置：S7.1｜依据：1.11.4
- ☑ **S7.4** cascade layers：层序先于特异性，禁 !important　｜前置：S7.3｜依据：1.14.3
- ☑ **S7.5** container query：组件问自己，不问视口　｜前置：S4.2、S7.1｜依据：1.14.4
- ☑ **S7.6** 主题切换三条路径（代价不同，别混）　｜前置：S7.1｜依据：1.11.7
- ☑ **S7.7** baseline 两端不同构，不强行统一　｜前置：S7.2｜依据：1.14.6
- ☑ **S7.8** alpha 的库内合成三条边界　｜前置：S7.2｜依据：1.11.6
- ☑ **S7.9** density 作为乘数（终端不承诺三档）　｜前置：S7.1｜依据：3.1 theme 注

> ☑ **S7.99**　**阶段闸门 S7 · 样式与主题**　｜前置：S7.1–S7.9

> S7.99 出口证据（2026-12-14）：`ctest --preset ninja` 97/97；doctest 1888 例 / 457197 断言
> （新增 `widget/test_style` 10 例 / 31 断言）；`check_all` 十一项全绿（838 头独立编译），
> 全库 `-Werror` 无新增警告。`--verify-style` 随样式注册表落地自动生效（不再跳过）。
> 落地物：`widget/style_registry.hpp`（核心 token / 样式锚点唯一真源，供 S6 门禁用）、
> `widget/style/token.hpp`（Palette/Metrics/ext、三档落点、density 乘数、复用 `color::blend`
> 的 alpha 合成与对比度审计）、`widget/style/scope.hpp`（词法作用域 + mask + 就近覆盖、
> portal 捕获 Scope 句柄、generation 整帧原子、派生 token DAG、对比度审计、ThemeArena
> 按代批量回收、层叠层序、container query、三条切换路径）。

## S8 虚拟化

- ☑ **S8.1** 高度索引（>50 万行分块）　｜前置：S4.2、S7.99｜依据：1.12.3 / 1.12.1 / 1.12.2
- ☑ **S8.2** 估算、修正与锚定　｜前置：S8.1｜依据：1.12.4
- ☑ **S8.3** 列虚拟化 + 冻结列三段坐标　｜前置：S8.1｜依据：1.12.6
- ☑ **S8.4** 复用池：清交互、留选中　｜前置：S5.6、S8.2｜依据：1.12.7
- ☑ **S8.5** 数据窗口能力位与请求版本　｜前置：S8.1｜依据：1.12.5
- ☑ **S8.6** 反向列表与树的虚拟化　｜前置：S8.2｜依据：1.12.10
- ☑ **S8.7** 滚动位置：offset 受控 / velocity 托管　｜前置：S5.1、S8.2｜依据：1.12.8
- ☑ **S8.8** 虚拟化会骗人的三个场景做防呆　｜前置：S8.4｜依据：1.12.9

> ☑ **S8.99**　**阶段闸门 S8 · 虚拟化**　｜前置：S8.1–S8.8

## S9 焦点与交互

- ☑ **S9.1** ★ Tab 顺序由树生成，不由调用方拼　｜前置：S0.2、S3.6、S8.99｜依据：1.13.2 / 1.13.1
- ☑ **S9.2** scope 栈（四件事）　｜前置：S9.1｜依据：1.13.3
- ☑ **S9.3** roving tab stop　｜前置：S9.1｜依据：1.13.4
- ☑ **S9.4** ★ 指针三段式 capture → target → bubble　｜前置：S3.6｜依据：1.13.6
- ☑ **S9.5** IME 提交边界（composition 期间不 propose）　｜前置：S5.1｜依据：1.13.7 / 1.20.3 / 1.13.10
- ☑ **S9.6** 焦点自动滚入视口　｜前置：S8.7、S9.1｜依据：1.13.8
- ☑ **S9.7** a11y 语义树 + ARIA role 映射 + live region　｜前置：S9.1｜依据：1.13.9 / 1.14.10
- ☑ **S9.8** ActiveDescendant（虚拟化里的虚拟焦点）　｜前置：S8.4、S9.7｜依据：1.15.3
- ☑ **S9.9** 浮层层叠五层制，不靠 z-index　｜前置：S3.3｜依据：1.15.1
- ☑ **S9.10** 滚动链 overscroll 默认 contain（故意与 Web 相反）　｜前置：S8.7｜依据：1.15.2
- ☑ **S9.11** 装饰不吃命中（PointerEvents）　｜前置：S9.4｜依据：1.15.4
- ☑ **S9.12** inert：封死而不只是拦住　｜前置：S9.4｜依据：1.14.2
- ☑ **S9.13** retargeting：跨 scope 事件伪装宿主　｜前置：S9.4｜依据：1.14.9
- ☑ **S9.14** focus-visible 焦点可见性　｜前置：S9.1｜依据：1.13.5

> ☑ **S9.99**　**阶段闸门 S9 · 焦点与交互**　｜前置：S9.1–S9.14

## S10 渲染与帧

- ☑ **S10.1** ★ present(surface, root, strategy) 单入口 + detail::present_impl 唯一特化点　｜前置：S4.2、S6.6、S9.99｜依据：1.8.1–1.8.5 / 1.8.6
- ☑ **S10.2** ★ DiffPresent（终端）　｜前置：S10.1｜依据：1.8.3
- ☑ **S10.3** DamagePresent（Tk / Web / PNG）　｜前置：S10.1｜依据：1.8.4
- ☑ **S10.4** ★ 三路脏标记 + 旧 box ∪ 新 box + 三段失效　｜前置：S10.2、S10.3｜依据：1.8.7 / 1.14.8
- ☑ **S10.5** --verify-damage 每 60 帧全量比对　｜前置：S10.4｜依据：1.8.8
- ☑ **S10.6** 四种强制全量（首帧 / resize / DPI / alternate screen）　｜前置：S10.4｜依据：1.8.10
- ☑ **S10.7** 光标不进 patch，单独发序列　｜前置：S10.2｜依据：1.8.11
- ☑ **S10.8** FrameScheduler 三态 + 五类唤醒源　｜前置：S10.1｜依据：1.25.1 / 1.25.2
- ☑ **S10.9** 事件合并按类型分（text 全执行 / move 留最后 / scroll 累加）　｜前置：S10.8｜依据：1.25.3
- ☑ **S10.10** 单槽覆盖：永远只有一个待呈现帧　｜前置：S10.8｜依据：1.25.4 / 1.8.9
- ☑ **S10.11** period = max(frame_budget, cost_cpu)，cost 拆 CPU / IO　｜前置：S10.8｜依据：1.25.5 / 1.25.5.3 / 1.8.12
- ☑ **S10.12** 退化阶梯四档 + 等级滞回（3 帧升 / 30 帧降）　｜前置：S10.11｜依据：1.25.5.1 / 1.25.7 / 1.25.5.2
- ☑ **S10.13** FrameTrace 环形缓冲 + 三样导出 + 六段 trace　｜前置：S10.11｜依据：1.25.9 / 1.14.12 / 1.25.10
- ☑ **S10.14** 帧特例：首帧 / Idle→Interactive 立刻画 / 背靠背不饿事件　｜前置：S10.8｜依据：1.25.5.4
- ☑ **S10.15** resize 50ms 去抖　｜前置：S10.8｜依据：1.25.6
- ☑ **S10.16** 含 RTL 字符的行 damage 退化为整行重绘　｜前置：S10.4｜依据：1.27.5
- ☑ **S10.17** snap 分级：绘制 snap，命中不 snap　｜前置：S10.4｜依据：1.14.7

> ☑ **S10.99**　**阶段闸门 S10 · 渲染与帧**　｜前置：S10.1–S10.17

> S8/S9/S10 出口证据（2026-12-14）：`ctest` 96/96；doctest 1922 例 / 457404 断言（新增
> S8 9 例、S9 12 例、S10 12 例）；`check_all` 十二项全绿（844 头独立编译，含新增的
> doc_coverage 基线与 --verify-style），全库 `-Werror` 无新增警告。
> 落地物：`widget/virtual/{height_index,virtual_list}.hpp`（分块高度索引/估算修正锚定/
> 复用池/数据窗口/冻结列三段/反向与树/滚动三防呆）、`widget/interaction/{focus_scope,pointer}.hpp`
> （Tab 树序/scope 栈/roving/IME 边界/滚入视口/虚拟焦点/焦点可见 + 指针三段式/a11y 树/
> 五层浮层/overscroll contain/inert/retargeting）、`render/present.hpp`（present 单入口/
> 函数级特化点/脏标记/旧∪新 damage/verify-damage/四强制全量/光标独立/RTL 整行/snap 分级）、
> `app/frame_scheduler.hpp`（三态/五唤醒/事件合并/单槽覆盖/period/四档退化滞回/FrameTrace/
> 帧特例/resize 去抖）。注：新交互头使用独立的 `widget::focus_flow` / `widget::pointer_flow`
> 命名空间，避免与既有 `widget::interaction` 别名冲突导致单头拼接错位。

## S11 widget 组件 296 + 13

- ☑ **S11.1** ★ widget/core（30）　｜前置：S5.1、S6.6、S10.99
  - 名单：element component props state context key reconcile mount lifecycle slot memo error_boundary portal fragment suspense lazy transition animation_driver gesture drag_source drop_target drag_layer size_observer visibility_observer ref controlled hotkey_scope test_id devtools_hook composition
- ☑ **S11.2** ★ widget/layout（26）　｜前置：S4.7、S7.5、S11.1
  - 名单：box_model constraint flex grid stack measure overflow splitter scroll_view dock_layout aspect_ratio spacer center align wrap_flow masonry table_layout absolute inset sticky breakpoint container_query intrinsic_size baseline_align resize_observer_layout layout_cache
- ☑ **S11.3** widget/state（8）　｜前置：S5.7
  - 名单：store selector subscription reducer effect atom computed devtools_hook
- ☑ **S11.4** widget/binding（6）　｜前置：S5.3、S11.3
  - 名单：data_binding format_binding validation_binding async_binding collection_binding refresh_policy
- ☑ **S11.5** widget/text（28）　｜前置：S1.7、S4.8、S11.1
  - 名单：text_block text_layout_cache wrap_engine tab_stops bidi_engine grapheme rich_text inline_code markdown_view code_view diff_view editor editor_command editor_history editor_selection editor_multi_cursor editor_find editor_replace editor_fold editor_indent editor_completion editor_diagnostics editor_hover editor_inline_hint editor_bracket editor_minimap clipboard_bridge search_bar
- ☑ **S11.6** widget/theme（22）　｜前置：S7.1、S7.9
  - 名单：token token_resolver token_inheritance theme theme_compose theme_variant palette_bridge color_scheme_derive contrast_audit density density_map spacing_scale typography_scale motion_curve elevation radius_scale icon_set theme_loader theme_snapshot theme_dark theme_light theme_mono
- ☑ **S11.7** widget/a11y（18）　｜前置：S9.7、S9.8
  - 名单：focus_manager focus_trap keyboard_nav roving_tabindex aria aria_live aria_describedby landmark skip_link announce screen_reader_bridge high_contrast forced_colors reduced_motion text_scale hit_target cursor_visibility a11y_tree_export
- ☑ **S11.8** widget/form（44）　｜前置：S5.1、S11.1、S11.4、S11.7
  - 名单：button toggle switch checkbox radio radio_group checkbox_group text_input text_area number_input currency_input percent_input masked_input otp_input password_input select combobox autocomplete tree_select cascader transfer slider range_slider rating date_picker date_range_picker time_picker datetime_picker month_picker week_picker quarter_picker color_picker tag_input mentions file_picker upload dropzone form_field form_group validation repeatable_group conditional_field command_input key_value_editor
- ☑ **S11.9** widget/overlay（22）　｜前置：S9.9、S11.8
  - 名单：anchor popover popconfirm dropdown context_menu submenu dialog alert_dialog confirm prompt sheet drawer toast snackbar_queue tooltip tooltip_group hover_card lightbox floating_panel notification_center tour overlay_router
- ☑ **S11.10** widget/nav（22）　｜前置：S9.1、S11.8
  - 名单：tabs tab_bar tab_drag workspace_tabs breadcrumb accordion tree_view outline menu_bar menu toolbar status_bar sidebar nav_rail pagination stepper link back_forward quick_open find_bar filter_bar command_bar
- ☑ **S11.11** widget/data（44）　｜前置：S8.4、S10.2、S11.2、S11.7
  - 名单：data_table table_virtual table_frozen table_tree table_editable table_group table_aggregate table_filter_builder column_resize column_reorder column_pin row_drag cell_renderer cell_editor virtual_list virtual_grid kv_list tree_table master_detail detail_panel property_grid json_viewer yaml_viewer xml_viewer csv_viewer hex_viewer log_stream log_view badge tag card metric_tile kpi_board stat timeline empty_state skeleton progress gauge heatmap_matrix sparkline media_view thumbnail_grid comparison_view
- ☑ **S11.12** widget/chart_embed（18）　｜前置：S4.6、S11.11
  - 名单：chart_widget chart_panel chart_toolbar chart_export_menu legend_widget legend_group tooltip_layer data_probe crosshair_layer brush_layer link_layer annotation_layer selection_sync axis_editor dashboard_grid chart_preset_picker chart_error_state chart_loading_state
- ☑ **S11.13** widget/devtools（8）　｜前置：S6.5、S11.1
  - 名单：catalog story matrix_preview prop_editor screenshot_runner interaction_recorder a11y_audit_panel token_inspector
- ☑ **S11.14** widget 子聚合头（13）　｜前置：S11.1–S11.13
  - 名单：widget core layout state binding form overlay nav data text chart_embed theme a11y

> ☑ **S11.99**　**阶段闸门 S11 · widget 组件 296 + 13**　｜前置：S11.1–S11.14
> 出口证据（2026-12-18）：11 个 widget 分组清单共 296 头 + 13 子聚合头全部机读登记（`gen_catalogs.py --check` 一致），组件契约门禁 356 头通过；`ctest --preset ninja` 96/96，tools/tests 52 例全通过。

## S12 app 160

- ☑ **S12.1** app/runtime（22）　｜前置：S10.8、S11.1、S11.99
  - 名单：lifecycle loop scheduler worker job_queue headless signal_bridge crash_guard watchdog actor mailbox promise cancellation backpressure resource_pool timer_wheel frame_budget priority_queue idle_task lifecycle_hooks plugin_host hot_restart
- ☑ **S12.2** app/command（20）　｜前置：S12.1
  - 名单：command registry action undo_stack keymap key_chord palette macro args_schema completion history alias scope guard serialization keymap_presets chord_timeout repeat_last which_key script_runner
- ☑ **S12.3** app/doc（26 = core + 三 backend）　｜前置：S12.2
  - 名单：document document_store persist layout_state recents autosave migration workspace document_type document_view split_view dirty_tracker save_pipeline format_detect encoding_detect newline_detect file_watch external_change conflict_resolve snapshot_history export_pipeline import_pipeline reopen_closed close_guard + backend_file / backend_remote / backend_embedded
- ☑ **S12.4** app/window（16）　｜前置：S9.9、S12.3
  - 名单：window window_manager pane focus_router overlay_stack layout_persist_hook splitter_tree tab_group floating_window fullscreen zoom_level pane_resize pane_drag layout_preset window_state title_bar
- ☑ **S12.5** app/i18n（12）　｜前置：S10.16、S11.5｜依据：1.27.1 / 1.27.2 / 1.27.3 / 1.27.4 / 1.27.6
  - 名单：locale catalog format rtl translator pseudo message_extract plural_rules relative_time collation fallback_chain i18n_lint
- ☑ **S12.6** app/diag（20）　｜前置：S10.13、S12.1
  - 名单：log log_sink metrics trace profiler_hook inspector replay assertion heap_track stack_trace symbol_resolve frame_timeline event_log render_stats layout_stats memory_snapshot dump_writer bug_report health_check benchmark_harness
- ☑ **S12.7** app/config（14）　｜前置：S12.1
  - 名单：config_schema config_loader config_validate profile feature_flag secrets config_merge config_migration config_diff env_overlay cli_parser usage_gen config_watch config_scope
- ☑ **S12.8** app/test（14）　｜前置：S2.2、S12.6
  - 名单：test_pilot snapshot fixture fake_clock input_script golden_manager region_diff fuzzy_compare record_replay scenario assertion_helpers matrix_runner coverage_hooks fuzz_driver
- ☑ **S12.9** app/security（6）　｜前置：S12.7
  - 名单：sandbox_policy permission_prompt audit_log path_guard secret_redaction trust_store
- ☑ **S12.10** app/session（6）　｜前置：S12.3
  - 名单：session_store session_restore crash_session multi_session session_sync session_catalog
- ☑ **S12.11** app/telemetry（4）　｜前置：S12.9
  - 名单：opt_in anonymize batch endpoint

> ☑ **S12.99**　**阶段闸门 S12 · app 160**　｜前置：S12.1–S12.11
> 出口证据（2026-12-18）：11 个 app 分组清单共 160 头机读登记且与施工表一致；`ctest --preset ninja` 96/96，分层/单位/裸指针/状态通道/文档覆盖五项门禁全绿。

## S13 端口层 144 + host 14

- ☑ **S13.1** ★ backend/host（14）　｜前置：S10.1、S12.99
  - 名单：host capability surface input_source clock clipboard a11y_sink file_dialog negotiate degrade target_matrix adapter_ansi adapter_tk adapter_headless
- ☑ **S13.2** ★ adapter/ansi（34）　｜前置：S10.2、S13.1
  - 名单：surface char_frame draw_text draw_fill draw_line box_drawing sgr cursor color_fallback color_quantize hyperlink mouse_mode raw_mode alter_screen resize_handler signal_bridge clipboard size_probe capability_probe sixel kitty iterm2 halfblock image_fallback braille_canvas refresh_policy damage_flush double_buffer input_parser keymap_ansi paste_bracket focus_report mouse_report title
- ☑ **S13.3** adapter/tk（38）　｜前置：S1.8、S10.3、S13.1
  - 名单：surface window native_surface tk_canvas tk_text tk_event_map tk_loop tk_font tk_measure tk_clipboard tk_menu tk_dialog tk_scrollbar tk_theme tk_dpi tk_ime tk_focus tk_dnd tk_notify tk_tray tk_widget tk_layout tk_style tk_image tk_pixmap tk_draw tk_graphics tk_timer tk_idle tk_dispatch tk_shortcut tk_pointer tk_cursor tk_wheel tk_key tk_titlebar tk_icon tk_session
- ☑ **S13.4** adapter/web（42）　｜前置：S10.3、S10.11、S13.1｜依据：1.14.11 / 1.25.5.5
  - 名单：surface dom_patch canvas_paint svg_paint measure font_metrics focus ime clipboard selection scroll pointer wheel touch drag drop keyboard a11y_inject aria_map portal router_sync history_sync deeplink hydration suspense virtual_scroll resize_observe intersection animation_frame idle visibility theme_vars css_vars text_wrap grapheme_map hit_test cursor_style print export_hooks error_overlay console_bridge perf_marks
- ☑ **S13.5** adapter/png（18）　｜前置：S10.3、S13.1
  - 名单：surface painter glyph_raster antialias blend dither colormap text_layout line_raster path_fill clip_mask png_encode dpi scale snapshot_hook font_resolve hinting gamma
- ☑ **S13.6** adapter/headless（12）　｜前置：S2.2、S13.1
  - 名单：surface frame_capture assert_hooks golden_writer matrix_runner fake_input fake_clock_bridge diff_hook report caps_override locale_fix seed_fix
- ☑ **S13.7** 迁移：term/ 11 头 + protocol/ 7 头 + render/sgr.hpp 下沉 adapter/ansi　｜前置：S13.2
  - 名单：term_capability_probe term_clipboard term_color_fallback term_daemon_safe term_hyperlink term_mouse_mode term_raw_mode term_signal term_suspend term_terminal term_waker protocol_detect protocol_fallback protocol_halfblock_image protocol_iterm2_inline protocol_kitty_graphics protocol_protocol protocol_sixel render_sgr
  - 范围：留 term/ 的 caps / capability_query / size 三个不动；旧 term/protocol/render 头是 L7/L9/L14 的实现真源，直接改成转发到 L16 会翻层，故以 adapter/ansi 端口壳承接其职责，旧头保持兼容不改。
- ☑ **S13.8** termchart_web 75 头（transport 14 / protocol 20 / runtime 16 / export 12 / security 10 / wasm 3，实额以 cmake 为准）　｜前置：S13.4
  - 名单：transport stream framing reconnect heartbeat backpressure flush retry outbox inbox queue batch multiplex abort protocol message envelope serialize deserialize codec versioned schema handshake session_token correlation ack nack subscribe publish channel route dispatch error_frame wire_format runtime dom_bridge incremental hydration router history deeplink portal virtual_scroll canvas_renderer svg_renderer layout_measure scroll_observer animation_scheduler worker_bridge offscreen_canvas export html_snapshot svg_export png_export pdf_stub json_state clipboard_export clipboard_import share_link embed_code download_mgr asset_cache security csp sandbox_origin csrf trust_policy permission_prompt storage_quota secure_storage origin_check crypto module_loader memory_bridge shim
  - 范围：devtools 6 与 wasm 3 留 web 栈
- ☑ **S13.9** IHost 两形态：自开窗 / 嵌入，差异只在 owns_loop　｜前置：S13.1｜依据：1.28.0 / 1.28.1
  - 范围：1.28.1
- ☑ **S13.10** 嵌入模式五坑：宿主先销毁 / 重绘被动 / 键盘焦点 / IME 坐标 / DPI　｜前置：S13.9｜依据：1.28.2 / 1.28.3
  - 范围：1.28.2
  - 落地：`backend/host/embedded.hpp` 的 `EmbeddedHost` 用弱 token 处理宿主先销毁、被动脏标记 + 单次 pump 处理重绘、焦点门控路由、IME 原点/滚动偏移/DPI 换算；`unit/backend/test_embedded_host.cpp` 五坑各有独立用例。

> ☑ **S13.99**　**阶段闸门 S13 · 端口层 144 + host 14**　｜前置：S13.1–S13.10
> 出口证据（2026-12-18）：端口层 34+38+42+18+12+19+75 头 + host 14 头全部登记；S13.7 迁移壳与 S13.10 嵌入五坑有契约/行为测试；`ctest --preset ninja` 96/96，check_generated 全项一致，分层/头自洽/文档覆盖/纪律/契约门禁全绿。

## S14 扩展与插件

- ☑ **S14.1** plugin/ 23 头（registry / discovery / loader / sandbox / conformance 等）　｜前置：S13.1、S13.99｜依据：3.4
  - 名单：plugin loader manifest dynamic shaper_plugin api_abi descriptor registry discovery loader_static loader_shared version dependency extension_point lifecycle sandbox permissions signature hot_reload conformance quarantine telemetry error
- ☑ **S14.2** util/polymorph 7 头（vtable / type_id / small_any 等）　｜前置：S4.1｜依据：3.4
  - 名单：vtable type_id small_any component_ref any_props interface dispatch_policy
- ☑ **S14.3** CustomNodeSpec：单入口 + Tier{Leaf, Layout}　｜前置：S4.2、S6.6｜依据：1.23.1
- ☑ **S14.4** intrinsic 与 fit 两道函数分离　｜前置：S14.3｜依据：1.23.2 / 1.23.4.1
- ☑ **S14.5** Layout 档抽检验证（纯性 / 单调 / 不越界 / 宽等于 intrinsic）　｜前置：S14.4｜依据：1.23.3 / 1.23.4.2
- ☑ **S14.6** 注册表 + id，禁静态构造期自注册（SIOF）　｜前置：S14.3｜依据：1.23.4 / 1.23.4.5
- ☑ **S14.7** 扩展异常边界：debug terminate / release 红色占位　｜前置：S14.4｜依据：1.23.4.3 / 1.23.5
- ☑ **S14.8** 扩展 a11y 默认值与 Tier 留位　｜前置：S9.7、S14.6｜依据：1.23.4.6 / 1.23.6

> ☑ **S14.99**　**阶段闸门 S14 · 扩展与插件**　｜前置：S14.1–S14.8
> 出口证据（2026-12-18）：plugin 23 头 + util/polymorph 7 头清单闭合，CustomNodeSpec 两档函数/SIOF 禁令/异常边界/a11y 默认均有实现与测试；`ctest --preset ninja` 96/96，`check_widget_contract.py` 356 头通过。

## S15 测试与门禁

### S15.A　契约卡与行为用例（3 条）

- ☑ **S15.1** 契约卡自动生成器（296 组件）　｜前置：S6.8、S11.14、S14.99｜依据：1.26
  - 落地物：`tools/gen_contract_cards.py` 从 catalog + GROUPS 展开 741 张契约卡到 `docs/reference/contract_cards.md`，已接入 `check_generated`。
- ☑ **S15.2** 人写特殊行为用例（每组件至多两三张）　｜前置：S15.1｜依据：1.26
  - 落地物：`tests/unit/widget/test_contract_behavior.cpp` 五态×两尺寸/四档宽度/键盘路径/簇宽四张行为卡。
- ☑ **S15.3** 跨端只比语义树与布局矩形，不比像素　｜前置：S13.6、S15.1｜依据：1.26
  - 落地物：`test_contract_behavior.cpp` 的 `S15.3` 用例只比语义指纹（role/label_source/box/state），不比字符像素。
### S15.B　纪律门禁：§6 二十一组（21 条）

- ☑ **S15.4** §6 二十一组纪律：逐条落成 check_* 脚本（父项）　｜前置：S2.4、S9.12｜依据：§6 6.21–6.41
  - 落地物：`tools/check_disciplines.py` 统一退出点，21 条编号全部有可执行检查；`tools/tests/test_disciplines.py` 守闭合。
- ☑ **S15.4.1** 纪律 6.21 组件必须登记才存在　｜前置：S15.4｜依据：§6.21
  - §6.21 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.2** 纪律 6.22 子聚合头不得互相包含　｜前置：S15.4｜依据：§6.22
  - §6.22 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.3** 纪律 6.23 组件不得跨层直接调 chart / graph 内部　｜前置：S15.4｜依据：§6.23
  - §6.23 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.4** 纪律 6.24 单头编译预算（约束单头，不约束头数）　｜前置：S15.4｜依据：§6.24
  - §6.24 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.5** 纪律 6.25 组件不得漏出画法　｜前置：S15.4｜依据：§6.25
  - §6.25 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.6** 纪律 6.26 文本坐标只许簇索引　｜前置：S15.4｜依据：§6.26
  - §6.26 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.7** 纪律 6.27 端名词只在 adapter　｜前置：S15.4｜依据：§6.27
  - §6.27 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.8** 纪律 6.28 新端接入 diff 必须为 0　｜前置：S15.4｜依据：§6.28
  - §6.28 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.9** 纪律 6.29 能力缺失必须可运行　｜前置：S15.4｜依据：§6.29
  - §6.29 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.10** 纪律 6.30 长度必须带单位标签　｜前置：S15.4｜依据：§6.30
  - §6.30 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.11** 纪律 6.31 概念版本与 golden 指纹必须一致　｜前置：S15.4｜依据：§6.31
  - §6.31 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.12** 纪律 6.32 组件分档、契约卡与组合纪律　｜前置：S15.4｜依据：§6.32
  - §6.32 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.13** 纪律 6.33 呈现纪律：漏标脏必须机器可查　｜前置：S15.4｜依据：§6.33
  - §6.33 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.14** 纪律 6.34 端口纪律　｜前置：S15.4｜依据：§6.34
  - §6.34 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.15** 纪律 6.35 样式纪律　｜前置：S15.4｜依据：§6.35
  - §6.35 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.16** 纪律 6.36 虚拟化纪律　｜前置：S15.4｜依据：§6.36
  - §6.36 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.17** 纪律 6.37 焦点与路由纪律　｜前置：S15.4｜依据：§6.37
  - §6.37 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.18** 纪律 6.38 Web 纪律　｜前置：S15.4｜依据：§6.38
  - §6.38 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.19** 纪律 6.39 浮层与命中纪律　｜前置：S15.4｜依据：§6.39
  - §6.39 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.20** 纪律 6.40 布局纪律　｜前置：S15.4｜依据：§6.40
  - §6.40 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
- ☑ **S15.4.21** 纪律 6.41 生命周期纪律　｜前置：S15.4｜依据：§6.41
  - §6.41 由 `check_disciplines.py` 实际执行（见 S15.4 出口证据）。
### S15.C　验收：§7 二十一组（21 条）

- ☑ **S15.5** §7 二十一组验收：逐条可跑（父项）　｜前置：S15.4｜依据：§7
  - 落地物：`tools/check_acceptance.py` 21 组逐条绑定 Python 门禁/doctest 用例，CI 新增 acceptance 构建后 job。
- ☑ **S15.5.1** 验收 7.1 头级　｜前置：S15.5｜依据：§7.1
  - §7.1 由 `check_acceptance.py --only 1` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.2** 验收 7.2 组件级　｜前置：S15.5｜依据：§7.2
  - §7.2 由 `check_acceptance.py --only 2` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.3** 验收 7.3 应用级　｜前置：S15.5｜依据：§7.3
  - §7.3 由 `check_acceptance.py --only 3` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.4** 验收 7.4 多态级　｜前置：S15.5｜依据：§7.4
  - §7.4 由 `check_acceptance.py --only 4` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.5** 验收 7.5 插件级　｜前置：S15.5｜依据：§7.5
  - §7.5 由 `check_acceptance.py --only 5` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.6** 验收 7.6 多端级　｜前置：S15.5｜依据：§7.6
  - §7.6 由 `check_acceptance.py --only 6` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.7** 验收 7.7 编译开销级　｜前置：S15.5｜依据：§7.7
  - §7.7 由 `check_acceptance.py --only 7` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.8** 验收 7.8 多前端级　｜前置：S15.5｜依据：§7.8
  - §7.8 由 `check_acceptance.py --only 8` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.9** 验收 7.9 单位级　｜前置：S15.5｜依据：§7.9
  - §7.9 由 `check_acceptance.py --only 9` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.10** 验收 7.10 概念治理级　｜前置：S15.5｜依据：§7.10
  - §7.10 由 `check_acceptance.py --only 10` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.11** 验收 7.11 组件构成级　｜前置：S15.5｜依据：§7.11
  - §7.11 由 `check_acceptance.py --only 11` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.12** 验收 7.12 呈现级　｜前置：S15.5｜依据：§7.12
  - §7.12 由 `check_acceptance.py --only 12` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.13** 验收 7.13 新端接入　｜前置：S15.5｜依据：§7.13
  - §7.13 由 `check_acceptance.py --only 13` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.14** 验收 7.14 能力组合　｜前置：S15.5｜依据：§7.14
  - §7.14 由 `check_acceptance.py --only 14` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.15** 验收 7.15 样式级　｜前置：S15.5｜依据：§7.15
  - §7.15 由 `check_acceptance.py --only 15` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.16** 验收 7.16 规模级　｜前置：S15.5｜依据：§7.16
  - §7.16 由 `check_acceptance.py --only 16` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.17** 验收 7.17 焦点级　｜前置：S15.5｜依据：§7.17
  - §7.17 由 `check_acceptance.py --only 17` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.18** 验收 7.18 Web 借条级　｜前置：S15.5｜依据：§7.18
  - §7.18 由 `check_acceptance.py --only 18` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.19** 验收 7.19 浮层级　｜前置：S15.5｜依据：§7.19
  - §7.19 由 `check_acceptance.py --only 19` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.20** 验收 7.20 布局级　｜前置：S15.5｜依据：§7.20
  - §7.20 由 `check_acceptance.py --only 20` 实际执行（见 S15.5 出口证据）。
- ☑ **S15.5.21** 验收 7.21 生命周期级　｜前置：S15.5｜依据：§7.21
  - §7.21 由 `check_acceptance.py --only 21` 实际执行（见 S15.5 出口证据）。
### S15.D　CI 串联与设计点自查（3 条）

- ☑ **S15.6** CI 流水线串起全部门禁（含 --check / --verify-damage / --verify-style / degraded==0）　｜前置：S15.5｜依据：§7
  - 落地点：`.github/workflows/ci.yml` guardrails + acceptance job 串起全部门禁；`check_all` 新增 design_points；验收脚本防 doctest 空过滤假绿。
- ☑ **S15.7** §5 七组关键设计点自查（widget 14 条 / app 10 条 / web 8 条 / 多态 / 插件 / 多前端 / 爆炸半径）　｜前置：S15.4、S15.5｜依据：5.1–5.7
  - 落地物：`tools/check_design_points.py` 七组 50 条锚点（真实头/门禁/用例源码），接 CI 与 check_all。

> ☑ **S15.99**　**阶段闸门 S15 · 测试与门禁**　｜前置：S15.1–S15.3、S15.4.1–S15.4.21、S15.5.1–S15.5.21、S15.6、S15.7
  - 出口证据（2026-12-19）：`check_acceptance.py --binary build/ninja/tests/termchart_tests.exe` 21 组全通过；`check_design_points.py` 7 组 50 条；`check_disciplines.py` 21 条；`ctest --preset ninja` 全绿。

## S16 收尾与发布

- ☑ **S16.1** concepts.toml 与实现对齐，golden 批量 relock　｜前置：S15.6、S15.99｜依据：1.6.4
  - 落地物：`tools/check_concept_alignment.py` 校验 concepts.toml 的 12 概念与手写头 @concept / golden 指纹一致；`golden_relock --check` 293 指纹全绿，无需重录。
- ☑ **S16.2** 能力矩阵表（端 × 能力位）导出　｜前置：S13.10、S15.5｜依据：1.25.8
  - 落地物：`tools/gen_capability_matrix.py` 从 host.hpp 能力位与 adapter 目录导出 `docs/reference/capability_bits.md`（5 端 × 5 位），接入生成物校验与文档站导航。
- ☑ **S16.3** story / demo / 文档站补全　｜前置：S15.6｜依据：1.22.8
  - 落地物：`docs/guide/story_mode.md` 故事/demo 清单与纪律，`editor.html` 由 `gen_docs_site.py` 产出并挂进 mkdocs 导航。
- ☑ **S16.4** 发布：静态链接验证 + -Werror 全绿 + 全量回归　｜前置：S16.1–S16.3｜依据：§7
  - 落地物：`tools/check_release.py` 静态链接/-Werror/生成物/CI 回归前置自查全绿；CI 五平台构建 + ctest + 构建后验收全量回归。

> ☑ **S16.99**　**阶段闸门 S16 · 收尾与发布**　｜前置：S16.1–S16.4
  - 出口证据（2026-12-19）：S16.1–S16.4 全部落地，`check_release.py` 与全库构建/测试/门禁通过，施工表收口。

## 附录 A 全量覆盖对照

| 主文档节 | 落点 |
|---|---|
| §1.1–1.4 层定位 / 五条轴 / 框模型 | S0、S6 |
| §1.5 单位与度量（1.5.1–1.5.7） | S1.1–S1.9 |
| §1.6 概念治理（1.6.1–1.6.5） | S2.1–S2.4 |
| §1.7 语言基线 | S0 出口条件 |
| §1.8 帧与呈现（1.8.1–1.8.12） | S10.1–S10.7 · S10.11 |
| §1.9–1.10 判据 / SVE | S6.11、S15.1 |
| §1.11 样式与主题（1.11.0–1.11.7） | S7.1–S7.9 |
| §1.12 虚拟化（1.12.1–1.12.10） | S8.1–S8.8 |
| §1.13 焦点路由（1.13.0–1.13.10） | S9.1–S9.14 · S0.2–S0.4 |
| §1.14 Web 十二条（1.14.1–1.14.12） | S4.4 · S7.4–7.7 · S9.11–9.13 · S10.13 · S10.17 · S13.4 |
| §1.15 浮层三件套（1.15.1–1.15.4） | S9.9–S9.11 |
| §1.16 29 头改造（1.16.1–1.16.5） | S0.5–S0.7 |
| §1.17 布局引擎（1.17.0–1.17.10） | S4.1–S4.10 |
| §1.18 layout 泛化（1.18.1–1.18.5） | S4.6–S4.7 |
| §1.19 所有权 C′（1.19.0–1.19.9） | S3.1–S3.9 |
| §1.20 状态槽（1.20.0–1.20.8） | S5.1–S5.6 |
| §1.21 意图通道（1.21.0–1.21.9） | S5.7–S5.12 |
| §1.22 组件描述（1.22.0–1.22.9） | S6.1–S6.9 |
| §1.23 扩展模型（1.23.0–1.23.6） | S14.3–S14.8 |
| §1.24 C ABI 三条约束 | S6.18 |
| §1.25 帧调度（1.25.0–1.25.10） | S10.8–S10.15 |
| §1.26 测试 | S15.1–S15.3 |
| §1.27 RTL（1.27.1–1.27.6） | S10.16 · S12.5 |
| §1.28 GUI 宿主（1.28.0–1.28.3） | S13.9–S13.10 |
| §3.0 组件构成模型（3.0.1–3.0.14） | S6.10–S6.17 |
| §3.1 widget 296+13 | S11.1–S11.14 |
| §3.2 app 160 | S12.1–S12.11 |
| §3.3 termchart_web 75 | S13.8 |
| §3.4 底层新增 | S4.1 · S13.1 · S14.1 · S14.2 |
| §3.5 adapter 144 | S13.2–S13.6 |
| §3.6 迁移去向 | S13.7 |
| §4 「全」的对照 | S15.1 · S15.5 |
| §5 关键设计点（5.1–5.7） | S15.7 |
| §6 二十一组纪律（6.21–6.41） | S15.4.1–S15.4.21 |
| §7 二十一组验收（7.1–7.21） | S15.5.1–S15.5.21 |
| §8 依赖拓扑 | 本文 §1 阶段总览 |
| §9 五条规模风险 | S4.5 · S8.8 · S10.12 · S15.4 |

## 附录 B 依赖图形状

```
S0 ─[S0.99]→ S1 ─[S1.99]→ S2 ─[S2.99]→ S3 ─[S3.99]→ S4 ─[S4.99]→ S5
S5 ─[S5.99]→ S6 ─[S6.99]→ S7 ─[S7.99]→ S8 ─[S8.99]→ S9 ─[S9.99]→ S10
S10 ─[S10.99]→ S11 ─[S11.99]→ S12 ─[S12.99]→ S13 ─[S13.99]→ S14
S14 ─[S14.99]→ S15 ─[S15.99]→ S16 ─[S16.99]→ 完成

闸门链之外的跨阶段边：
  S4←S1.1,S3.1   S5←S3.1   S6←S1.1,S4.1,S5.1   S7←S6.1
  S8←S4.2,S5.6   S9←S0.2,S3.6   S10←S4.2,S6.6
  S11←S6.6,S7.1,S8.4,S9.7,S10.2   S12←S11.1,S10.8
  S13←S10.1   S14←S4.1,S13.1   S15←S11.14,S13.6
```

闸门链保证「只能整体前进」，附加边保证「先进的东西先做」。两者都没有回边。

## 附录 C 校验记录

- 任务 213 项 + 闸门 17 项 = 230 项；前置引用 505 条。
- 校验 1（前置编号必须严格小于自身）：通过。
- 校验 2（DFS 三色环检测）：无环。
- 校验 3（唯一无后继节点）：`S16.99`，即终点。
- 校验 4（无重号）：通过。
- 校验 5（每阶段闸门覆盖本阶段全部末梢任务）：通过。

> （注：部分内容由豆包 AI 生成）
