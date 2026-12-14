# Termchart Data 层 — 顺序待讨论清单

> 用途：逐条讨论、逐条敲定。每完成一项，在文末「进度记录」里标记 ✅ 并记下结论摘要。
> 配套文档：`data_layer_conventions.md`（阶段性快照，非定稿）

---

## 一、Unit 相关

1. **Unit 基础实现**
   - 成员访问方式（`operator[]` / 具名访问 / `comp[N]`）
   - 构造：默认构造、聚合初始化、带参构造
   - 对齐要求：是否强制紧凑（无填充）、是否要求特定 `alignas`
   - 是否允许 `trivially copyable`
2. **编译期元工具完整定义**
   - `is_unit_v<T>`：标量输入时返回什么
   - `rank_v<T>`：标量输入、嵌套 Unit 的返回值
   - `inner_count_v<T>`：非 Unit 输入时的行为
   - `inner_type_t<T>`：非 Unit 输入时的行为
3. **Unit 相等比较规则**
   - 逐分量比较
   - 嵌套 Unit 的相等判定方式
   - 浮点分量比较是否要求精确相等
4. **Unit 运算符策略**
   - 是否自带逐分量算术运算符
   - 还是全部交给外部 math 层
   - 若自带，是否只在同 Scalar、同 N 之间定义

## 二、标量 / 通分 / 转换体系

5. **完整二元通分 trait 表**
   - 任意两个标量组合的公共计算类型
   - 是否允许 `f32 + f32 → f64` 这类例外
   - 整数与浮点混合、整数与整数混合的规则
6. **浮点互转规范**
   - `f64 → f32` 溢出、精度丢失的处理
   - `inf` / `NaN` 传播策略
   - 与整数饱和分开定义
7. **`saturate_cast` 完整规范**
   - 各标量组合的行为、边界
   - 是否开断言
   - 负数、超上限、`NaN → 整数` 的处理
8. **标量白名单最终敲定**
   - 正式支持（带完整 trait 与算子）：`u8` / `f32` / `f64`？
   - 仅语法允许但不提供配套 trait 的类型
   - 是否纳入 `i8/i16/u16/i32/u32/i64`
9. **转换与提升的错误策略**
   - 断言 / 返回 NaN / UB / 抛异常
   - 调试版与发布版是否不同

## 三、DataArray 剩余细节

10. **缓冲区所有权模型**
    - 拥有缓冲区 vs 借用视图
    - 拷贝语义（深拷贝 / 共享）
    - 移动语义
    - 是否引用计数
11. **数组级广播完整规则**
    - 形状对齐规则
    - 广播失败条件与报错
12. **结构变换 API 行为**
    - `reshape` / `transpose` / `squeeze` / `expand_dims`
    - 校验策略：是否校验元素总数一致
    - 是否提供校验开关
13. **拷贝 / 视图 API 区分**
    - 何时自动拷贝
    - 何时强制视图
    - 何时强制拷贝
14. **迭代器约定**
    - 连续缓冲区迭代器
    - 非连续跨步视图迭代器
    - 是否提供逐元素、逐行、展平三种迭代
15. **内存分配器**
    - 是否支持自定义分配器
    - 对齐要求（SIMD 友好对齐？）
16. **越界检查开关**
    - 宏约定
    - 越界后的行为（断言 / 异常 / UB）
17. **特殊数组**
    - 零大小数组
    - 空数组
    - 单元素数组
    - 单维的退化形状

## 四、运算与批量管线（math 层）

18. **批量逐元素运算入口**
    - 独立自由函数 vs 算子对象
    - 是否支持原地运算
19. **三类广播的交互**
    - 数组级广播
    - Unit 分量级广播
    - 标量与 Unit 广播
20. **运算输出类型策略**
    - 运算结果生成新数组
    - 是否允许原地改类型
    - 通分后结果标量类型如何回归
21. **归约操作**
    - `sum` / `min` / `max` / `mean` 支持范围
    - 归约遇到嵌套 `Unit` 如何定义
    - 归约的输出容器类型
22. **批量运算中的数值异常传播**
    - `NaN`、`inf`、溢出在批量路径里如何流动
    - 是否提供快速失败模式

## 五、配套与边界

23. **序列化**
    - `Unit` / `DataArray` 二进制存取
    - 是否需要版本头、字节序标记
24. **与上层绘图层的衔接**
    - 数组如何喂给 `Field` / `CellBuffer` / 渲染管线
    - 是否需要桥接视图，避免拷贝
25. **constexpr 可用范围**
    - `Unit` 能否编译期构造
    - `DataArray` 能否编译期构造
26. **模板报错与静态断言规范**
    - 报错信息包装
    - `static_assert` 提示文案约定
27. **性能取舍清单**
    - 哪些路径允许非连续
    - 哪些路径建议用户主动连续化
    - 是否有自动连续化开关

## 六、长期备选（更后面）

28. 掩码数组（mask / masked array）
29. 时间类型、特殊字段类型
30. 与 Ingest 层对接（外部数据导入）
31. 与 Math 层线性代数对接（矩阵、张量收缩）

---

## 进度记录

| 序号 | 状态 | 结论摘要 |
|------|------|----------|
| 1 | ✅ 已完成 | 裸数组不公开；`operator[]` 只读；具名 `x/y/z` 用 `enable_if`，N>3 也映射前三；`data()` 只在已指定类型上有；已指定类型无默认构造；`set_all` 默认哨兵 `Ellipsis`；无填充 `static_assert`，不加 `alignas`；必须 trivially copyable；数据源编译期卡类型与长度、运行期不查对齐与连续性，直接强转接管 |
| 2 | ✅ 已完成 | 四个元工具全保留；`is_unit_v` 对任意类型合法（非 Unit 返回 false）；`rank_v` / `inner_count_v` / `inner_type_t` 只对 Unit 提供，传标量编译报错；库内部不得用它们隐式递归 |
| 3 | ✅ 已完成 | `==` 逐分量递归精确比较（嵌套递归逐层，整数可整块加速）；`approx_equal` 两参版本禁用、默认容差按类型给；`hash` 全类型提供但只作「不同则不等」快筛，浮点跳过 hash |
| 4 | ✅ 已完成 | Unit 自带逐分量运算符（它是值类型）；自动通分，小转大、整转浮；结果是公共类型，不原地改写；N 不同不隐式广播 |
| 5 | ✅ 已完成 | 同类型窄整数：`operator` 默认 Wrap，`add<Promote>` / `add(a,b,Promote{})` 可切；整数混合按「max 位宽 + 符号混合加 1」取最小可容纳类型；≤32 位整数与浮点自动精确通分，`i64`/`u64` 与浮点编译期拒绝；需 >64 位时有 `__int128` 则升 `i128`，否则编译期报错提示手动 `Wide` |
| 6 | ✅ 已完成 | 浮点窄化必须显式（`static_cast` 或 `to<To>()`）；`is_lossless` 返回 `Exact`/`Lossy`/`Overflow` 三态；NaN/inf 默认 IEEE 传播，`Checked` 策略才拦截；错误用库内既有 `expected<T,E>`；另有 `is_finite`/`is_nan`/`is_inf`/`classify` 谓词 |
| 7 | ✅ 已完成 | `saturate_cast<To>(v)` 默认饱和钳位必给值；`Checked` 策略切严格。有限值超范围=钳位成功；`inf` 默认钳边界、Checked 失败；`NaN` 任何模式都失败（不是数，钳位无意义） |
| 8 | ✅ 已完成 | 白名单全量十种（u8/u16/u32/u64/i8/i16/i32/i64/f32/f64），因为不带 i64/u64 会让 `Promote` 策略没有落点；进白名单不等于全都能混合，2^53 规则仍生效 |
| 9 | ✅ 已完成 | 转换失败只返回 `expected`，调试版与发布版行为完全一致，不加 assert；调试靠断点 |
| 10 | ✅ 已完成 | 三档所有权 borrow/share/own 已定；拷贝构造默认 COW（共享 + 写时克隆）；写入口只给 `mutable_data()`/`write()`，`data()` 只读；detach 用克隆不用夺权；计数只在取可写视图时查一次；取可写视图即作废旧指针 |
| 11 | ✅ 已完成 | 形状用 `Shape<Rank>` 小结构按值传（不用 vector）；底层动态 + `FixedArray` 静态薄壳分层；广播用 stride 0 视图、零拷贝、结果只读；编译期自动广播、运行期必须显式 `broadcast_to`、标量广播永远自动 |
| 12 | ✅ 已完成 | capacity 与 shape 分离，reshape 只校验「不超容」；transpose 支持任意置换（运行期序列 + 编译期薄壳）；squeeze / expand_dims 作为 reshape 薄封装，只对 size==1 维度操作 |
| 13 | ✅ 已完成 | 读写三分：视图（slice/reshape/transpose 等）写穿原数组、无 COW；拷贝构造走 COW；clone 深拷贝；广播（stride 0）绝对只读。判据：一对一可写、多对一只读。库无隐式拷贝，只有运算结果与 clone 会分配新内存 |
| 14 | ✅ 已完成 | 迭代器编译期分派（连续=裸指针、跨步=stride 版，零运行期分支）；元素/逐行/展平三种入口全给 |
| 15 | ✅ 已完成 | 分配器用模板参数 `DataArray<T, Alloc = DefaultAlloc>`，默认分配器保证 32 字节对齐 |
| 16 | ✅ 已完成 | `at(i)` 永远检查（返回 expected）、`operator[]` 默认不检查；宏 `TECHART_BOUNDS_CHECK` 打开时 `[]` 也检查；交出裸指针后无法检查 |
| 17 | ✅ 已完成 | 零大小数组合法（总数 ≤ capacity，可 reshape 回来）；0 维不支持，DataArray 至少 1 维 |
| 18 | ✅ 已完成 | 批量运算三种入口全给（运算符 / 自由函数带策略 / 算子对象），落到同一实现；原地运算支持 `a += b` 与 `add_into`，完全别名安全、部分重叠报错、stride 0 目标拒绝 |
| 19 | ✅ 已完成 | 分量级广播只有一条规则：一边是 Unit<1> 就广播，否则 N 必须相等；不做笛卡尔积枚举；外积/补齐必须显式 |
| 20 | ✅ 已完成 | 新建结果类型不可指定（永远公共类型）；原地 `add_into<To>` 可指定目标类型，一遍遍历零临时 |
| 21 | ✅ 已完成 | 归约两种输出都给（全归约 Unit / 轴归约数组）；嵌套 Unit 编译期拒绝；累加器自动提升（整数 i64/u64、f32→f64），另给 `sum_as<To>` |
| 22 | ✅ 已完成 | `expected` 只带错误码、不带位置；定位另给 `first_invalid` / `scan_invalid`；`Checked` 遇错早退（结果部分有效）、`CheckedFull` 跑完整批再统一报错（结果完整） |
| 23 | ✅ 已完成 | 两种入口全给：`save`/`load` 自描述格式 + `raw` 裸数据；字段用语义枚举 `Field{Magic,Version,TypeId,Shape,Stride,Offset,Data}`，用户传一串 `Field` 定顺序，`Data` 必须最后；默认布局可覆盖；`layout_id` 用 32 位 nibble 编码（每字段 4 位存位置，0xF=不写，可逆无碰撞，默认 `0x04FF3210`），头里只放 id 不整份写布局，不匹配直接报错；强制小端存储 |
| 24 | ✅ 已完成 | 边界只交付 span 不交付 DataArray：`ConstArrayView`/`ArrayView` 两类型（只读性是类型属性），存 `ptr/elem_size/scalar/unit_n/w,h/row_stride`，POD ≤64B 可跨动态库；`as_view()` 永远成功，`as_mutable_view()` 返回 expected 并继承既有规则（stride0 拒绝、COW 先 detach、交可写即作废旧指针、写穿原数组）；双入口（模板薄壳 static_assert 卡白名单 + 擦除版运行期报码）共用一份 `render_impl`，入口两层 switch 各一次后热循环零分支；view 是借用不可缓存；尺寸不做适配，重采样归管线 |
| 25 | ✅ 已完成 | 物理限制（C++20 P0784 transient allocation）决定：`Unit` 全量 constexpr（构造/访问/比较/算术/set_all）且可作全局常量；`DataArray` 静态版（FixedArray 薄壳）全量 constexpr；动态版只保证常量求值中可作临时容器、求值结束前必须销毁，不承诺全局 constexpr；不自造 consteval 专用堆 |
| 26 | ✅ 已完成 | 分层：concept 当外层签名门（SFINAE 友好）、trait + static_assert 当内层诊断（文案精确可读）；约束抽成具名 trait（`is_same_scalar_v` 等）集中定义，报错指向语义名而非模板深处；文案必须回答「怎么办」并给出口（broadcast/to/as_contiguous/saturate_cast）；公开 API 禁裸 enable_if、禁无信息断言、禁 static_assert(false) 兜底 |
| 27 | ✅ 已完成 | 不设人工白名单；默认路径一个入口 + 入口判一次连续性 + 双内核（裸指针可向量化 / stride 迭代器）；零拷贝零报错用户无感；`<Fast>` 是校验不是拷贝、不满足报错并提示 `as_contiguous()`；`as_contiguous()` 为全库唯一显式拷贝点；不把连续性塞进类型（避免 Const/Mutable 组合成 4 种 view）；**不加 `AutoContig` 标签**，机制只有两个；跨步代价表写进文档不写进代码 |
| 28 | ✅ 已完成 | **不做掩码数组**。回到既有原则：`Unit`/标量只能整体有值或整体没值，`int` 拆两份存=optional 且破坏原子性，已排除。`DataArray` 同构 + `Unit` 原子 ⇒ 逐格缺失无法用类型表达；逐格缺失**不支持**。整块缺失用 `Unspecified`（零内存、运算编译期炸）；图上断点用**分段**（切成多个完整区间，系列持区间列表），零新机制。否决 A 哨兵 NaN、B 公开掩码对象、D `NullableArray` 位图（参照 NumPy masked_array 与 pandas Arrow，后者成功前提是掩码永不外露） |
| 29 | ✅ 已完成 | **时间不进 `DataArray`**（底层只认整数、上层只认语义；白名单不扩、模板不爆）。三件套：`TimeUnit`(4 档枚举) / `Time{i64,v}` 边界 POD / `TimeRange`。单位换算用**整数倍率函数**（否决 `double scale_to_seconds`，同事实单一来源）。转换四类全给：精确整数（可能溢出→expected）/ 相对浮点（**绝对时间戳绝不转 double**，i64ns≈1.6e18 尾数 53 位只剩 ~256ns 精度，只转相对偏移）/ chrono 双向显式（不禁 auto）/ 外部表示（unix、f64+ref、struct tm、ISO 串）。溢出：纳秒上限约 2262 年，`checked_cast` 返错误码不静默降级，`best_unit_for_range` 自动选粗单位。格式化自实现（Hinnant days_from_civil/civil_from_days 纯整数），不用 `std::format`（模板成本+tzdb 依赖），`iso8601` 含小数位、`format(pattern)`、`label_for_span` 自动选标签形态。`nice_ticks` 用人类步长表（1/2/5/10/15/30s、1/2/5/10/15/30min、1/2/3/6/12h、1/2/7/14/28d、1/2/3/6月、1/2/5/10年），不套 10^n。单调性用**版本号自动失效**（`DataArray` 写入口 ++epoch），否决手动 `invalidate_sorted()`。明确不做：tzdata/DST/闰秒/非公历/本地化 |
| 30 | ✅ 已完成 | 三层硬边界：IO 层滑窗适配字节流（不管语义、不管长度）→ Ingest 层逻辑流式解析攒行（`csv_lexer` 留在此处处理跨 chunk 引号换行，长度在此锚定、产出 RawTable）→ Data 层只接定长。**Data 层不提供 `push_back`**，只有 `reserve(n)` + `set(i,v)` / 整块拷，动态增长与向量化连续性要求直接冲突。对接契约：类型由 Ingest 声明或推断、Data 不猜；长度=行数永远已知；数值列可 `own(Take)` 零拷贝接管。**严格默认**（首个坏行返回 `ColumnParseError{row,col,excerpt≤40字符,code}`）；**容错显式调用且不跳行**——产出「等长数组 + Bitset 无效位 + bad_rows」，复用 31.7 的 Segment+Bitset 同一机制，行号天然对齐，需丢弃时再 compact。整列全坏即使容错也报错 |
| 31 | ✅ 已完成 | **完整 N 维 stride 元组**（否决 2D-only、否决 rank 编译期固定）。`NDView<T, MaxRank=8>`：`ptr/rank/ext[8]/stride[8]`，**stride 以元素为单位**（T 已知，索引零乘法、编译期折叠）；`MaxRank=8` 不堆分配保 POD，超限报错不截断；`stride=0` 即广播、`ext=0` 即空数组（沿用既有语义）；转置=交换 ext/stride 不搬数据。两套 view 分工：渲染层 `ArrayView` 类型擦除 + 2D + **字节**单位；Math 层 `NDView<T>` 模板 + N 维 + **元素**单位；统一规则「有类型用元素，无类型用字节」。矩阵乘：`is_row_major_contiguous` / `as_row_major`（不连续显式成本）/ `alignment()` 供选 SIMD；ABI 只走 NDView 不传 DataArray；别名检查复用 24.7。张量收缩用 stride 元组逻辑重排零搬运，拆 batch+内积交 gemm，与多轴归约共用轴操作原语。边界：不认缺失/不认单位/不做 IO |
| 28 | ✅ 已完成 | **不做掩码数组**。既有原则：`Unit`/标量只能整体有值或整体没值，`int` 拆两份=optional 且破坏原子性。`DataArray` 同构 + `Unit` 原子 ⇒ 逐格缺失无法用类型表达，故 **Data 层不承载**。逐格缺失的承载方案放在系列层：`Series{ segs }`，每 `Segment = DataArray + Bitset`（空=全有效零成本）；大段空洞用分段、稀疏散点用位图、全有效零开销；整数也能缺失；缺失**不进运算层**，入口必须先 `compact()` / `interpolate()` / `to_float_nan()` 三选一解决（这是避开 NumPy mask 传播坑的关键）；绘图遇段边界或无效位抬笔。否决 A 哨兵 NaN、B 公开掩码对象、D `NullableArray` 位图 |

*当前进度：31 / 31*

> 讨论规矩：一次只问一个问题，上一个没答完不问下一个。

*文件版本：v2.4（2026-12-08）—— 31 项全部走完；一致性复查完成；命名闭环；主文档已升 v5.0 精简版（修 12 处硬伤，见主文档第 38 章）。*

---

## 复查收尾（2026-07 同日）

| 项目 | 结果 |
|---|---|
| 已敲定条目 | 31 / 31 |
| 复查发现矛盾 | 5 处（第 7 章自相矛盾、3.4 vs 21.1 白名单、15 vs 30 隐式拷贝、24.1 vs 30.5 连续性类型化、13.4 vs 31 缺失出口） |
| 复查发现过时 | 4 处（4.2 通分表、第 5 章早期 saturate 描述、第 11 章空待办、第 23 章后残留的 v2.1 版本行） |
| 统一命名 | 1 处（`Mask::NaN` → `InvalidKind::NaN`） |
| 新增结构 | 目录 + 状态图例 + 术语表 + 第 35 章复查记录 |
| 仍未闭环 | 0 项（`CheckedFull` 命名已于当日确认保留） |
| 清单外话题 | 4 项已登记（文本整形 / CellBuffer↔Series / 4D 渲染归属 / `RawTable` 内部结构） |


---

## 清单外衍生话题（全部收口，均判为「不属于 Data 层职责」）

| # | 话题 | 结论 | 状态 |
|---|---|---|---|
| E1 | 光栅化：数值 → `Cell` 网格 | 该层早已存在，边界固定；Data 层只交 view + 采样原语 | 收口 |
| E2 | HarfBuzz 字形位置形状 | 由使用者决定，库只接任意 trivially copyable `T` | 收口 |
| E3 | 4D 投影 / 旋转走哪条链 | 与 Data 层无关，能力边界止于 `(N,4)` 连续内存 | 收口 |

**总计：31 / 31（清单）＋ 3 / 3（衍生话题）＝ 全部收口。**

> （注：部分内容由豆包 AI 生成）