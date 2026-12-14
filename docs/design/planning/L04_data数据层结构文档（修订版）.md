# L04_data 数据层结构文档（修订版）

> 本版基于评审意见（5 条 C++ 内存与性能地雷）对初版做修订。修订范围仅限被点名的 5 处，其余结构、注释、防雷标记、联动约定全部沿用初版，不做删减。

## 1. 层定位

L04_data 分两套接口：

- **array 部分**：NumPy 多维数组（保留原基准版本）。
- **frame 部分**：Pandas 风格 DataFrame，含子模块、配套 `.cpp`、防雷注释、边界约定，以及容易漏掉的细节（索引类型、时序索引、join、缺失值语义、类型提升在表格里的规则）。

## 2. 链路位置

```text
L01_io → L02_ingest（输出 RawTable） → L04_data::frame（from_ingest 转成 DataFrame / Series） → DataArray → L03_math
```

上层取数统一走 `DataArray::to_span()`，L04 不认识任何图表层类型：

```text
L18_chart ──调用──> L04_data::DataArray::to_span() ──> std::span<const T>
```

## 3. 五处修订一览

| # | 地雷 | 原设计 | 修订后 |
| --- | --- | --- | --- |
| 1 | Series 与 DataFrame 索引复制灾难 | DataFrame 持有一组 Series，每个 Series 各自持一份行索引 | 行索引抽象为 `std::shared_ptr<const Index>`，DataFrame 与全部 Series 共享同一指针；仅 concat / join 产生新索引时才新建 |
| 2 | Series 返回 View 还是 Copy 的悬垂风险 | Series 持有一个 DataArray + 行索引，底层内存归属不明 | DataArray 必须持有 `std::shared_ptr<Storage>`；`df["col"]` 默认返回浅拷贝 Series（共享底层内存），需要独立操作必须显式 `.copy()` |
| 3 | 缺失值在整型列里无位可放 | dtype 只对齐 NumPy，int 无 NaN | 新增 `core/mask.hpp`：一列 int 配一条 bool 掩码标记缺失；推荐位掩码方案 |
| 4 | 隐式对齐的性能核弹 | `df1 + df2` 时隐式按索引对齐 | 二元运算默认要求索引绝对一致；提供 `is_aligned()` 快速检查，不一致直接报错并提示显式调用 `.align()` |
| 5 | `termchart_bridge.hpp` 定位违规 | `interop/termchart_bridge.hpp` 是“Termchart 专属适配” | 该文件从 L04 移除；L04 只暴露 `to_span()` 返回 `std::span<const T>`，由 L18_chart 自己来调 |

---

## 4. 目录树（修订后）

```text
L04_data/
├── data.hpp                     # 【总对外入口】统一头文件，使用者只需要 include 这个，导出全部公开 API
│                                # 【联动约定】内部引入 L03_math 声明，所有元素运算转发 L03 原语
│                                # 【联动约定】同时暴露 array（numpy）、frame（pandas）两套接口
│                                # ⚠️【架构防雷】不向外暴露内部私有实现头文件，所有内部实现隔离在 cpp
├── core/                        # 【array 核心：NumPy ndarray 底层基础】
│   ├── dtype.hpp                # 数据类型定义：f32, f64, i8, i16, i32, i64, u8, u16, u32, u64, bool；定义类型提升规则、类型转换规则，对齐 NumPy 类型提升行为
│   │                            # ⚠️【架构防雷】：类型提升千万别在运行时写 if-else，必须用二维查表矩阵决定最终类型
│   ├── dtype.cpp
│   ├── mask.hpp                 # 【修订·地雷 3】缺失值掩码：一列整型配一条 bool 掩码，标记哪个位置是缺失值
│   │                            # 备选方案：把整列自动升级为 float，用 NaN 占位
│   │                            # ⚠️【架构防雷】：强烈建议用位掩码（1 列 int + 1 条 bool 数组），省内存且语义严谨；禁止把 int 列悄悄升级为 float 导致精度丢失
│   │                            # ⚠️【架构防雷】：掩码长度必须与 DataArray 的行数严格一致，任何 reshape / 切片 / concat 都必须同步搬运掩码，漏搬即数据错位
│   ├── mask.cpp
│   ├── shape_stride.hpp         # shape、stride、offset 模型；多维索引与扁平下标换算、广播 shape 推导、判断内存是否连续
│   │                            # ⚠️【架构防雷】：广播推导在这里一次性算完，后续运算直接按指针步进，循环内部不重复计算 shape
│   ├── shape_stride.cpp
│   ├── storage.hpp              # 存储层抽象：区分拥有内存（own）、只读视图（view）；支持堆分配、Arena 分配、外部裸内存视图；生命周期管理
│   │                            # 【修订·地雷 2】Storage 一律以 std::shared_ptr<Storage> 持有，引用计数兜住生命周期，杜绝裸指针悬垂
│   ├── storage.cpp
│   ├── data_array.hpp           # 主类 DataArray，对标 numpy.ndarray；持有 dtype、shape、stride、storage 引用；基础成员接口
│   │                            # ⚠️【架构防雷】：DataArray 内部必须是纯 POD，严禁虚函数，百万量级数据运算避免虚函数开销
│   │                            # 【修订·地雷 2】storage 成员类型固定为 std::shared_ptr<Storage>，禁止裸指针
│   │                            # 【修订·地雷 5】对外只提供 to_span() -> std::span<const T>，这是上层取数的唯一出口
│   ├── data_array.cpp
│   ├── array_iterator.hpp       # 多维迭代器，支持行优先/列优先遍历，适配非连续 stride 的数组
│   └── array_iterator.cpp
├── creation/                    # 【array 数组创建接口】
│   ├── create.hpp               # 数组创建总入口，统一包装全部创建函数
│   ├── constants.hpp            # 对标 np.zeros, np.ones, np.empty, np.full, np.eye, np.identity
│   ├── sequences.hpp            # 对标 np.arange, np.linspace, np.logspace, np.geomspace 等差、等比、对数序列
│   │                            # 【联动约定】步长、区间计算直接调用 L03 标量数学函数
│   ├── meshgrid.hpp             # 对标 np.meshgrid，生成网格坐标，热力图、3D 曲面绘图必备
│   ├── from_buffer.hpp          # 从外部原始内存包装为视图，不拷贝；对接外部数据、粒子缓冲区、传感器数据
│   └── from_buffer.cpp
├── indexing/                    # 【array 索引、切片】
│   ├── slice_spec.hpp           # 切片描述结构：start, stop, step；支持省略号 ...、newaxis 新增维度标记
│   ├── slice_spec.cpp
│   ├── indexing.hpp            # 索引调度：整数索引、切片索引、布尔掩码索引、花式索引（整数数组索引）
│   ├── indexing.cpp
│   ├── take_put.hpp            # 对标 np.take / np.put：按索引批量读取、批量写入元素
│   └── take_put.cpp
├── ops/                         # 【array ufunc 运算】
│   ├── unary.hpp               # 一元 ufunc 集合：abs, sign, sqrt, cbrt, log, log10, log2, exp, expm1, sin, cos, tan, asin, acos, atan, sinh, cosh, tanh, floor, ceil, round, trunc, isnan, isinf, isfinite
│   │                            # 【联动约定】逐个元素求值转发 L03 对应的标量函数
│   ├── binary.hpp              # 二元 ufunc：加减乘除、取模、幂运算、取大取小；内置广播引擎，严格遵循 NumPy 广播匹配规则
│   │                            # ⚠️【架构防雷】：针对左标量（如 2.0 * array）做模板特化，绕过完整广播流程，直接运算提速
│   ├── compare.hpp             # 比较运算：==, !=, <, >, <=, >=，返回 bool 类型 DataArray
│   ├── logic.hpp               # 逻辑运算：logical_and, logical_or, logical_not, logical_xor；any, all 归约
│   ├── where.hpp               # 对标 np.where，条件选择，三目选择数组元素
│   ├── clip.hpp                # 对标 np.clip，元素钳位，限制数值上下界；内部调用 L03::clamp
│   ├── nan_ops.hpp             # NaN 安全版本：nansum, nanmean, nanvar, nanstd, nanmin, nanmax，自动跳过 NaN，真实数据集预处理高频
│   │                            # 【修订·地雷 3】整型列的“NaN”判定不走浮点 isnan，改查 mask.hpp 的掩码
│   ├── reduce.hpp              # 轴向归约：sum, prod, mean, var, std, min, max, argmin, argmax；支持 axis 参数、keepdims 保留维度
│   ├── accumulate.hpp          # 累积运算：cumsum, cumprod，生成累积曲线，时序图常用
│   └── outer.hpp               # 外积 outer，向量外积生成二维矩阵
├── reshape/                     # 【array 形状变换】
│   ├── reshape.hpp             # reshape，重塑维度；优先返回视图，无法视图时拷贝
│   ├── reshape.cpp
│   ├── transpose.hpp           # transpose 转置、swapaxes 交换轴、moveaxis 移动轴
│   ├── expand_squeeze.hpp      # expand_dims 增加维度、squeeze 移除单元素维度
│   └── ravel_flatten.hpp       # ravel（尽量返回视图）、flatten（一定拷贝）
├── sort_search/                 # 【array 排序、查找】
│   ├── sort.hpp                # sort, argsort，数组排序、返回排序下标，支持指定 axis
│   ├── search.hpp              # nonzero, argwhere, searchsorted，查找元素位置、有序数组二分查找
│   └── unique.hpp              # unique, unique_counts, unique_inverse，提取唯一值、计数、逆映射
├── transform/                   # 【array 通用变换】
│   ├── normalize.hpp           # 数据标准化：min-max 归一化、Z-score 标准化，绘图前缩放数据到可视区间；底层公式复用 L03
│   ├── rolling.hpp             # 滚动窗口运算：滚动均值、滚动方差、滚动中位数，时序平滑
│   ├── sampling.hpp            # 下采样、重采样、随机采样，大数据绘图降采样，避免卡顿；随机采样调用 L03 随机原语
│   ├── pad.hpp                 # 数组填充：constant, edge, reflect, wrap 四种填充模式，对标 np.pad
│   ├── roll.hpp                # 循环移位 roll，对标 np.roll
│   └── fillna.hpp              # 填充 NaN，fillna，把缺失值替换为指定常数
│                                # 【修订·地雷 3】整型列的填充同样走 mask.hpp：填完后同步清除对应掩码位
├── linalg/                     # 【array 线性代数子集】
│   ├── dot_cross.hpp           # dot 点积、cross 叉积、vdot；直接复用 L03 vec 向量实现
│   ├── matmul.hpp              # 矩阵乘法 matmul，遵循 NumPy @ 运算符规则
│   ├── inv_det.hpp             # 方阵求逆、行列式计算
│   └── solve_ls.hpp            # 最小二乘求解，拟合曲线、线性回归
├── fft/                        # 【array 可选频谱模块】
│   ├── fft.hpp
│   └── fft.cpp                 # 编译开关 WITH_FFT 控制是否开启；频谱图、波形分析
├── interop/                    # 【array 跨层适配桥接】
│   ├── l03_math_bridge.hpp    # 和 L03_math 互通：批量转换数组到 vec2 / vec3 缓冲区，复用 L03 标量数学函数
│   │                            # ⚠️【架构防雷】：单向依赖，本模块引入 L03；L03 永远不 include L04_data
│   └── （termchart_bridge.hpp 已移除，见地雷 5；上层取数统一走 core/data_array.hpp 的 to_span()）
├── utils/                      # 【array 内部工具】
│   ├── data_print.hpp         # 数组打印工具，复刻 NumPy 打印样式，控制打印长度、长数组省略
│   ├── data_print.cpp
│   ├── validate.hpp           # 校验工具：校验 shape 合法性、dtype 匹配、广播兼容性、下标越界检查
│   └── data_algo_aux.hpp     # 内部辅助算法：分区、比较辅助、安全类型转换工具，内部使用，不对外暴露
└── frame/                      # 【Pandas 域：表格、序列层】
    ├── frame.hpp               # DataFrame 总入口，暴露表格对外 API
    │                           # ⚠️【架构防雷】：DataFrame 内部持有一组 Series，附带列名、行索引，不重复实现底层数值计算
    │                           # 【修订·地雷 1】行索引以 std::shared_ptr<const Index> 持有，与全部 Series 共享同一个 Index 实例
    │                           # 【修订·地雷 2】df["col"] 返回浅拷贝 Series，与 DataFrame 共享底层 Storage
    ├── frame.cpp
    ├── series.hpp              # Series：单列一维带索引序列，对标 pandas.Series
    │                           # ⚠️【架构防雷】：Series 内部持有一个 DataArray + 行索引，是 DataFrame 的基础单元
    │                           # 【修订·地雷 1】行索引为 std::shared_ptr<const Index>，与 DataFrame 共用，不各自复制
    │                           # 【修订·地雷 2】底层 DataArray 必须含 std::shared_ptr<Storage>；df["col"] 返回浅拷贝（共享内存），需要独立操作必须显式 .copy()
    ├── series.cpp
    ├── from_ingest.hpp         # 粘合适配：接收 ingest::RawTable，转换为 DataFrame
    │                           # ⚠️【架构防雷】：唯一一处感知 ingest 结构的胶水代码，集中管理，修改只改这里
    ├── from_ingest.cpp
    ├── index/
    │   ├── index.hpp           # 行索引基类：普通顺序索引、时序索引（时间戳）、分类索引
    │   │                        # 【修订·地雷 1】Index 视为不可变对象，一律 const 共享；新建只发生在 concat / join 产生新索引时
    │   ├── index.cpp
    │   ├── align.hpp           # 表格对齐逻辑：join、merge、二元运算时按索引对齐，是 Pandas 核心语义
    │   │                        # 【修订·地雷 4】二元运算默认要求索引绝对一致，不隐式对齐；提供 is_aligned() 快速检查，不一致直接报错并提示显式 .align()
    │   ├── align.cpp
    │   ├── sort_index.hpp      # 按索引排序、重排表格
    │   └── sort_index.cpp
    ├── transform/
    │   ├── astype.hpp         # 列类型转换：转换一列或多列到目标 dtype
    │   │                        # 【修订·地雷 3】int ↔ float 互转时必须一并处理 mask，禁止把缺失位直接算成 0
    │   ├── astype.cpp
    │   ├── fill_missing.hpp    # 缺失值填充：ffill、bfill、常数填充、插值填充，对标 pandas fillna
    │   │                        # 【修订·地雷 3】判定缺失统一走 mask.hpp，不依赖浮点 NaN
    │   ├── fill_missing.cpp
    │   ├── rolling.hpp         # 表格滚动窗口：滚动统计、移动平均，支持多列同时运算
    │   ├── rolling.cpp
    │   ├── resample.hpp        # 时序重采样：按时间窗口聚合，适合行情、时序数据
    │   ├── resample.cpp
    │   ├── aggregate.hpp       # 聚合运算：sum、mean、count、min、max，支持多列聚合、自定义聚合函数
    │   ├── aggregate.cpp
    │   └── ohlc.hpp            # K 线聚合：时间窗口合成 ohlc 行情数据
    │   └── ohlc.cpp
    ├── groupby/
    │   ├── groupby.hpp         # 分组逻辑：按列分组，分组后聚合、变换、过滤
    │   └── groupby.cpp
    ├── join/
    │   ├── join.hpp            # 表格合并：inner / left / right / outer join，支持多键 join
    │   │                        # 【修订·地雷 1】join 产生新索引，此处才新建 Index 实例
    │   └── join.cpp
    ├── combine/
    │   ├── concat.hpp         # 表格纵向、横向拼接，对标 pd.concat
    │   │                        # 【修订·地雷 1】concat 产生新索引，此处才新建 Index 实例
    │   └── concat.cpp
    ├── select/
    │   ├── select_col.hpp      # 列选择、列重命名、新增列、删除列
    │   ├── select_col.cpp
    │   ├── filter_row.hpp     # 行过滤：布尔条件筛选行
    │   └── filter_row.cpp
    ├── dedup/
    │   ├── drop_duplicates.hpp # 去重：按指定列判断重复行，保留策略控制
    │   └── drop_duplicates.cpp
    └── utils/
        ├── frame_print.hpp     # DataFrame 打印，复刻 pandas 表格打印效果
        ├── frame_print.cpp
        ├── frame_validate.hpp # 表格校验：列长度一致、索引合法性校验、列名唯一性校验
        └── frame_validate.cpp
```

---

## 5. 五条修订的落地细则

### 5.1 地雷 1：索引共享，`shared_ptr<const Index>`

**问题**：一万行 × 一千列的表，如果每个 Series 各存一份一万行时间戳索引，内存直接翻掉。

**定死**：

- `Index` 是**不可变对象**，一律以 `std::shared_ptr<const Index>` 持有。
- `DataFrame` 与它底下**所有** `Series` 共享同一个 `Index` 指针，引用计数管生命周期。
- 只有 `concat`、`join` 这类**产生新索引**的操作才允许 `make_shared` 新建 Index。

```text
DataFrame(index ─┐)
   ├ Series A ───┤
   ├ Series B ───┼──> 同一个 shared_ptr<const Index>（1 份内存）
   └ Series C ───┘
```

### 5.2 地雷 2：Shared Storage + 显式 `.copy()`

**问题**：C++ 没有 Pandas 的 `SettingWithCopyWarning`。如果 `df["col"]` 返回一个只握裸指针的 Series，DataFrame 一销毁或扩容，Series 立刻变野指针。

**定死**：

- `DataArray` 的 storage 成员类型固定为 `std::shared_ptr<Storage>`，**禁止裸指针**。
- `df["col"]` 默认返回**浅拷贝 Series**：共享同一块底层内存与同一个 Index。
- 要独立操作必须显式 `.copy()`，返回一份独立 Storage 的深拷贝。
- 语义表：

| 操作 | 返回 | 底层内存 | 风险 |
| --- | --- | --- | --- |
| `df["col"]` | 浅拷贝 Series | 与 DataFrame 共享 | 写入会**互相影响**，这是约定行为，不是 bug |
| `df["col"].copy()` | 独立 Series | 新分配 | 无 |
| DataFrame 析构 | — | 引用计数归零才真正释放 | 浅拷贝 Series 仍存活则内存不释放 |

### 5.3 地雷 3：`core/mask.hpp`，整型列的缺失值

**问题**：NumPy 的 int 类型没有 NaN。一列 int 中间有个空格（缺失值），存什么？

**两种解法，选位掩码**：

| 方案 | 做法 | 代价 |
| --- | --- | --- |
| 方案 A：升级为 float | 整列自动变 float，用 NaN 占位 | 大整数精度丢失，内存翻倍 |
| 方案 B：位掩码（**推荐**） | 一列 int + 一条 bool 数组，标记缺失位 | 每元素多 1 字节，语义严谨、精度无损 |

**连带约束**（掩码必须跟着数据走，否则整列错位）：

- `reshape` / `transpose` / 切片 / `concat` / `join`：数据搬一次，mask 必须同步搬一次。
- `astype`（int ↔ float）：转换时必须一并处理 mask，禁止把缺失位当成 0 算进去。
- `fill_missing` / `fillna`：填完后同步清除对应掩码位。
- `nan_ops`（nansum 等）：整型列的“NaN 判定”走 mask 查询，不走浮点 `isnan`。

### 5.4 地雷 4：禁止隐式对齐

**问题**：`df1 + df2` 若隐式按索引对齐，底层就是哈希查找或排序查找。一次简单加法耗时 1 秒，性能不可接受。

**定死**：

- **二元运算默认要求索引绝对一致**，不做任何隐式对齐。
- 提供 `is_aligned()` 做 O(1) / O(n) 的快速检查（指针相同即直接返回 true）。
- 索引不一致时**直接报错**，错误信息里提示用户显式调用 `.align()`。
- 对齐只在 `align.hpp` 里按用户显式调用时发生，且对齐结果替换为新 Index。

```text
df1 + df2
  ├ is_aligned(df1, df2) == true  → 直接逐元素算
  └ false → 抛错：索引不一致，请先显式调用 df1.align(df2)
```

### 5.5 地雷 5：`termchart_bridge.hpp` 移出 L04

**问题**：L04 是底层数据层，没理由知道上层有个叫 termchart 的东西。这是反向依赖。

**定死**：

- 删除 `interop/termchart_bridge.hpp`。
- L04 只在 `core/data_array.hpp` 暴露 `to_span()`，返回 `std::span<const T>`，纯粹吐数据。
- 谁要画图谁自己来调：`L18_chart` 拿 `DataArray` 调 `to_span()`，L04 完全不感知调用方身份。
- `interop/` 里只保留 `l03_math_bridge.hpp`（向下依赖 L03，方向正确）。

---

## 6. 模块明细（修订后）

### 6.1 总入口

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `data.hpp` | 统一头文件，使用者只需要 include 这个，导出全部公开 API | 内部引入 L03_math 声明，所有元素运算转发 L03 原语；同时暴露 array（numpy）、frame（pandas）两套接口；不向外暴露内部私有实现头文件，所有内部实现隔离在 cpp |

### 6.2 core/ — array 核心

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `dtype.hpp` | 数据类型定义：f32, f64, i8, i16, i32, i64, u8, u16, u32, u64, bool；定义类型提升规则、类型转换规则，对齐 NumPy 类型提升行为 | 类型提升禁止运行时 if-else，必须用二维查表矩阵决定最终类型 |
| `mask.hpp` | **【新增】** 缺失值掩码：一列整型配一条 bool 掩码，标记缺失位；备选方案为整列升级 float 用 NaN 占位 | 强烈建议位掩码，省内存且严谨；禁止把 int 列悄悄升级为 float 导致精度丢失；掩码长度必须与行数严格一致，任何 reshape / 切片 / concat 必须同步搬运 |
| `shape_stride.hpp` | shape、stride、offset 模型；多维索引与扁平下标换算、广播 shape 推导、判断内存是否连续 | 广播推导一次性算完，后续按指针步进，循环内不重复计算 shape |
| `storage.hpp` | 存储层抽象：own / view；堆分配、Arena 分配、外部裸内存视图；生命周期管理 | **一律以 `std::shared_ptr<Storage>` 持有**，引用计数兜住生命周期，杜绝裸指针悬垂 |
| `data_array.hpp` | 主类 DataArray，对标 numpy.ndarray；持有 dtype、shape、stride、storage 引用；基础成员接口 | 纯 POD，严禁虚函数；storage 固定为 `std::shared_ptr<Storage>`；对外只提供 `to_span() -> std::span<const T>` |
| `array_iterator.hpp` | 多维迭代器，行优先/列优先，适配非连续 stride | — |

### 6.3 creation/ — 数组创建

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `create.hpp` | 数组创建总入口，统一包装全部创建函数 | — |
| `constants.hpp` | np.zeros, np.ones, np.empty, np.full, np.eye, np.identity | — |
| `sequences.hpp` | np.arange, np.linspace, np.logspace, np.geomspace | 步长、区间计算直接调用 L03 标量数学函数 |
| `meshgrid.hpp` | np.meshgrid，生成网格坐标，热力图、3D 曲面必备 | — |
| `from_buffer.hpp` | 外部原始内存包装为视图，不拷贝；对接外部数据、粒子缓冲区、传感器数据 | — |

### 6.4 indexing/ — 索引、切片

| 文件 | 职责 |
| --- | --- |
| `slice_spec.hpp` | 切片描述结构：start, stop, step；支持省略号 `...`、newaxis |
| `indexing.hpp` | 索引调度：整数索引、切片索引、布尔掩码索引、花式索引 |
| `take_put.hpp` | np.take / np.put：按索引批量读写 |

### 6.5 ops/ — ufunc 运算

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `unary.hpp` | abs, sign, sqrt, cbrt, log, log10, log2, exp, expm1, sin, cos, tan, asin, acos, atan, sinh, cosh, tanh, floor, ceil, round, trunc, isnan, isinf, isfinite | 逐元素转发 L03 标量函数 |
| `binary.hpp` | 四则、取模、幂、取大取小；内置广播引擎，严格遵循 NumPy 广播规则 | 左标量（如 `2.0 * array`）做模板特化，绕过完整广播提速 |
| `compare.hpp` | `==, !=, <, >, <=, >=`，返回 bool DataArray | — |
| `logic.hpp` | logical_and / or / not / xor；any / all 归约 | — |
| `where.hpp` | np.where，条件三目选择 | — |
| `clip.hpp` | np.clip 元素钳位；内部调 `L03::clamp` | — |
| `nan_ops.hpp` | nansum, nanmean, nanvar, nanstd, nanmin, nanmax，自动跳过 NaN | 整型列的缺失判定走 mask，不走浮点 isnan |
| `reduce.hpp` | sum, prod, mean, var, std, min, max, argmin, argmax；axis、keepdims | — |
| `accumulate.hpp` | cumsum, cumprod，累积曲线 | — |
| `outer.hpp` | 外积，生成二维矩阵 | — |

### 6.6 reshape/ — 形状变换

| 文件 | 职责 |
| --- | --- |
| `reshape.hpp` | 重塑维度；优先视图，无法视图时拷贝 |
| `transpose.hpp` | transpose / swapaxes / moveaxis |
| `expand_squeeze.hpp` | expand_dims / squeeze |
| `ravel_flatten.hpp` | ravel（尽量视图）、flatten（必拷贝） |

### 6.7 sort_search/ — 排序、查找

| 文件 | 职责 |
| --- | --- |
| `sort.hpp` | sort / argsort，支持指定 axis |
| `search.hpp` | nonzero / argwhere / searchsorted（有序数组二分） |
| `unique.hpp` | unique / unique_counts / unique_inverse |

### 6.8 transform/ — 通用变换

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `normalize.hpp` | min-max 归一化、Z-score 标准化；底层公式复用 L03 | — |
| `rolling.hpp` | 滚动均值 / 方差 / 中位数，时序平滑 | — |
| `sampling.hpp` | 下采样、重采样、随机采样，绘前降采样 | 随机采样调 L03 随机原语 |
| `pad.hpp` | constant / edge / reflect / wrap，对标 np.pad | — |
| `roll.hpp` | 循环移位，对标 np.roll | — |
| `fillna.hpp` | NaN 填充为指定常数 | 整型列同样走 mask，填完同步清掩码位 |

### 6.9 linalg/ — 线性代数子集

| 文件 | 职责 |
| --- | --- |
| `dot_cross.hpp` | dot / cross / vdot；复用 L03 vec |
| `matmul.hpp` | 矩阵乘法，遵循 NumPy `@` 规则 |
| `inv_det.hpp` | 方阵求逆、行列式 |
| `solve_ls.hpp` | 最小二乘、线性回归 |

### 6.10 fft/ — 可选频谱

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `fft.hpp` / `fft.cpp` | 频谱分析，供频谱图、波形分析 | 编译开关 `WITH_FFT` 控制是否开启 |

### 6.11 interop/ — 跨层桥接

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `l03_math_bridge.hpp` | 数组批量转 vec2 / vec3 缓冲区，复用 L03 标量函数 | 单向依赖，L03 永不 include L04 |
| ~~`termchart_bridge.hpp`~~ | **已删除** | 反向依赖，L04 不感知任何图表层类型 |

### 6.12 utils/ — 内部工具

| 文件 | 职责 |
| --- | --- |
| `data_print.hpp` | 复刻 NumPy 打印样式，控制长度、长数组省略 |
| `validate.hpp` | shape 合法性、dtype 匹配、广播兼容、下标越界 |
| `data_algo_aux.hpp` | 分区、比较辅助、安全类型转换；内部使用，不对外 |

### 6.13 frame/ — Pandas 域

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `frame.hpp` | DataFrame 总入口 | 内部持有一组 Series + 列名；行索引为 `std::shared_ptr<const Index>`，与全部 Series 共享；不重复实现底层数值计算；`df["col"]` 返回浅拷贝 Series |
| `series.hpp` | Series：单列一维带索引序列 | 内部一个 DataArray + 行索引；索引为 `std::shared_ptr<const Index>` 与 DataFrame 共用；DataArray 必须含 `std::shared_ptr<Storage>`；独立操作必须显式 `.copy()` |
| `from_ingest.hpp` | 接收 `ingest::RawTable` 转 DataFrame | 唯一感知 ingest 结构的胶水代码，集中管理 |

#### 6.13.1 frame/index/

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `index.hpp` | 行索引基类：顺序 / 时序时间戳 / 分类索引 | Index 不可变，const 共享；仅 concat、join 产生新索引时才新建 |
| `align.hpp` | 按索引对齐（join / merge / 二元运算） | 二元运算**默认不隐式对齐**，要求索引绝对一致；提供 `is_aligned()`；不一致直接报错并提示显式 `.align()` |
| `sort_index.hpp` | 按索引排序、重排 | — |

#### 6.13.2 frame/transform/

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `astype.hpp` | 列类型转换，一列或多列到目标 dtype | int ↔ float 互转必须一并处理 mask，禁止缺失位当 0 |
| `fill_missing.hpp` | ffill / bfill / 常数 / 插值填充 | 缺失判定统一走 mask，不依赖浮点 NaN |
| `rolling.hpp` | 表格滚动统计、移动平均，多列同时算 | — |
| `resample.hpp` | 时序重采样，按时间窗口聚合 | — |
| `aggregate.hpp` | sum / mean / count / min / max，多列、自定义聚合 | — |
| `ohlc.hpp` | 时间窗口合成 OHLC 行情 | — |

#### 6.13.3 frame/groupby/

| 文件 | 职责 |
| --- | --- |
| `groupby.hpp` | 按列分组，分组后聚合、变换、过滤 |

#### 6.13.4 frame/join/

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `join.hpp` | inner / left / right / outer，支持多键 join | 产生新索引，此处才新建 Index 实例 |

#### 6.13.5 frame/combine/

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `concat.hpp` | 纵 / 横拼接，对标 pd.concat | 产生新索引，此处才新建 Index 实例 |

#### 6.13.6 frame/select/

| 文件 | 职责 |
| --- | --- |
| `select_col.hpp` | 列选择、重命名、新增、删除 |
| `filter_row.hpp` | 布尔条件筛行 |

#### 6.13.7 frame/dedup/

| 文件 | 职责 |
| --- | --- |
| `drop_duplicates.hpp` | 按指定列判重，保留策略控制 |

#### 6.13.8 frame/utils/

| 文件 | 职责 |
| --- | --- |
| `frame_print.hpp` | 复刻 pandas 表格打印 |
| `frame_validate.hpp` | 列长度一致、索引合法性、列名唯一性 |

---

## 7. 三套数据对象的区分（修订后）

| 对象 | 定位 | 内部持有 | 共享关系 |
| --- | --- | --- | --- |
| `DataArray` | 纯数组 | dtype、shape、stride、`shared_ptr<Storage>`；纯 POD，禁虚函数 | 提供 `to_span()` 供上层取数 |
| `Series` | 带索引的一列 | 一个 DataArray + `shared_ptr<const Index>` | 与 DataFrame 共享 Index 与 Storage |
| `DataFrame` | 多列表格 | 一组 Series + 列名 + `shared_ptr<const Index>` | 所有成员列共享同一个 Index |

---

## 8. 本次补齐清单（初版内容，保留）

1. **Series**：单列序列，Pandas 必备，很多表格接口返回 Series。
2. **astype** 类型转换、**concat** 拼接、**drop_duplicates** 去重。
3. 全部 frame 下的功能配套 `.cpp` 实现文件，和 array 保持一致风格。
4. 分类索引、时序索引的位置。
5. 多键 join、分组变换，不只是分组聚合。
6. 表格专属校验：列名唯一、所有行长度对齐。
7. 区分：`DataArray`（纯数组）、`Series`（带索引的一列）、`DataFrame`（多列表格）。

---

## 9. 架构防雷与联动约定汇总（修订后）

| 位置 | 类型 | 内容 |
| --- | --- | --- |
| `data.hpp` | 防雷 | 不向外暴露内部私有实现头文件，所有内部实现隔离在 cpp |
| `data.hpp` | 联动 | 内部引入 L03_math 声明，元素运算转发 L03 原语；同时暴露 array、frame 两套接口 |
| `core/dtype.hpp` | 防雷 | 类型提升禁止运行时 if-else，必须用二维查表矩阵 |
| `core/mask.hpp` | 防雷 | 整型列缺失值用位掩码（1 列 int + 1 条 bool 数组），禁止悄悄升级 float 丢精度 |
| `core/mask.hpp` | 防雷 | 掩码长度必须与行数一致，reshape / 切片 / concat 必须同步搬运 |
| `core/storage.hpp` | 防雷 | Storage 一律 `shared_ptr<Storage>` 持有，引用计数管生命周期 |
| `core/shape_stride.hpp` | 防雷 | 广播推导一次性算完，后续按指针步进，循环内不重算 shape |
| `core/data_array.hpp` | 防雷 | 纯 POD，严禁虚函数，百万量级运算避免虚函数开销 |
| `core/data_array.hpp` | 防雷 | storage 固定 `shared_ptr<Storage>`，禁裸指针 |
| `core/data_array.hpp` | 防雷 | 对外只提供 `to_span() -> std::span<const T>`，上层取数的唯一出口 |
| `creation/sequences.hpp` | 联动 | 步长、区间计算直接调用 L03 标量数学函数 |
| `ops/unary.hpp` | 联动 | 逐元素转发 L03 标量函数 |
| `ops/binary.hpp` | 防雷 | 左标量做模板特化，绕过完整广播流程提速 |
| `ops/nan_ops.hpp` | 防雷 | 整型列缺失判定走 mask，不走浮点 isnan |
| `transform/fillna.hpp` | 防雷 | 填充后同步清除对应掩码位 |
| `interop/l03_math_bridge.hpp` | 防雷 | 单向依赖，L03 永不 include L04 |
| `frame/frame.hpp` | 防雷 | 持有一组 Series + 列名，不重复实现底层数值计算 |
| `frame/frame.hpp` | 防雷 | 行索引 `shared_ptr<const Index>`，与全部 Series 共享 |
| `frame/frame.hpp` | 防雷 | `df["col"]` 返回浅拷贝 Series，共享底层内存 |
| `frame/series.hpp` | 防雷 | 持一个 DataArray + 行索引，是 DataFrame 的基础单元 |
| `frame/series.hpp` | 防雷 | DataArray 必须含 `shared_ptr<Storage>`；独立操作必须显式 `.copy()` |
| `frame/from_ingest.hpp` | 防雷 | 唯一感知 ingest 结构的胶水代码 |
| `frame/index/index.hpp` | 防雷 | Index 不可变 const 共享，仅 concat / join 新建 |
| `frame/index/align.hpp` | 防雷 | 二元运算默认不隐式对齐，`is_aligned()` 检查，不一致报错提示显式 `.align()` |
| `frame/transform/astype.hpp` | 防雷 | int ↔ float 互转必须一并处理 mask |

---

## 10. 待定项

- **L03 隐患二（标量类型泛化）**：vec / matrix / geom 是否写死 `float`、未来如何支持 `double` / `int`，等待补充方案。与此相关的连带点：`mask.hpp` 的掩码在类型泛化后如何与 dtype 提升矩阵对齐，一并等方案确定后再定。
- 其余结构项仍以初版为准，未做改动。
> （注：部分内容由豆包 AI 生成）