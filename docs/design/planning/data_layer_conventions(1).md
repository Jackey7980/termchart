# Termchart Data 层架构约定（`Unit` / `DataArray`）

> **v5.0 精简版**。与 v4.7 信息等价，只做三件事：论证压成一句判据、合并重复、修掉 12 处内部矛盾（清单见第 38 章）。
> 硬性依据：命名、通分、嵌套、序列化、边界一律以本文件为准；**改代码前先改本文件**。

**状态图例**：`现行` 有效 ｜ `已更正` 复查修正 ｜ `归并` 结论已并入他章，仅留判据 ｜ `备查` 只留结论与理由，不作条文依据

---

## 术语表（全库统一叫法，写代码照此命名）

| 术语 | 含义 | 不要混用 |
|---|---|---|
| `Unit<N,S>` | 元素级打包单元，N 个同类型分量 | 不叫 `Vec`（仅别名）、不叫 `Pack`/`Atom` |
| `Unspecified<S>` | 整份无值标记，零内存 | 不表示逐格缺失 |
| 元素 / 分量 | 元素＝一个 `Unit`；分量＝Unit 内的一个标量 | 不把两者都叫「项」 |
| `DataArray<T>` | 同构元素缓冲区 | 不叫 `Array`、`Buffer` |
| `capacity` / `offset` | 缓冲容量 / 起始偏移 | 不与 `shape` 混 |
| `shape` / `stride` | 视图各维长度 / 步长 | 二维 `ArrayView` 的 `row_stride` 是**字节** |
| `ConstArrayView` / `ArrayView` | 渲染层 span，2D，**字节** stride | 不是 Math 层的 `NDView` |
| `NDView<T>` | Math 层视图，N 维，**元素** stride | 不与 `ArrayView` 互转 |
| `Series{ Segment{ data, Bitset } }` | 系列层承载逐格缺失 | `Bitset` 不叫 `Mask` |
| `InvalidKind` | 数值异常筛选类别（`NaN`/`Inf`/`Both`） | 不叫 `Mask`（那是位图） |
| `expected<T,E>` | 库内既有错误返回类型（C++20） | 不是 `std::expected` |
| `RawTable` | Ingest 产出的完整表 | 不叫 `Table`/`Frame` |
| `Field` / `layout_id` | 序列化字段枚举 / 32 位布局编码 | `layout_id` 不是哈希 |
| `clone` / `share` / `borrow` / `own` | 四种所有权与拷贝入口 | **不存在「隐式拷贝」** |
| 策略标签 | `Wrap` / `Promote`（整数）｜`Checked`（浮点与转换） | 不存在 `AutoContig` |

---

## 1. 项目定位 `现行`

- **Termchart**：零依赖全栈图表与多媒体渲染库。Data 层对标 NumPy：连续、紧凑、可向量化的批量缓冲区。
- 三个目标互相拉扯：**对外清爽**（不写满 `f32/f64/u8` 后缀）、**性能与内存**（连续紧凑、可向量化）、**能力齐全**（多分量大小 + 多分量数）。
- 复杂度不来自 `Unit` / `DataArray` 本身，只来自「既要多种存储大小、又要统一计算、又要运行时可换类型」三者并存。舍弃任一项，复杂度立刻降一大截。
- 当前路线：**存储留紧凑类型，计算时通分/提升**（另两条路线见 §9）。

---

## 2. 核心类型命名 `现行`

**`Vec` 不再是独立类型**：它自带「数学矢量、默认浮点」的暗示，装 `Vec<3,u8>` 会产生违和感，但整数分量确实要用来存颜色与掩码。故：

```cpp
template <size_t N, typename Scalar>
struct Unit { Scalar comp[N]; };

template <size_t N, typename Scalar>
using Vec = Unit<N, Scalar>;       // 仅别名，读起来自然
```

- `Unit` 只负责「把 N 个同类型分量捆在一起」，不预设语义。示例：`Unit<1,double>` 标量、`Unit<2,double>` 坐标、`Unit<3,u8>` RGB、`Unit<1,u8>` 掩码/灰度。
- **禁止 `Unit<..., Vec<...>>` 式双层打包**：`Vec` 只是别名，不是成员类型。
- 两套维度永远分开：**DataArray 的 shape**＝多少个顶层单元；**Unit 的 N**＝单元内几个分量。互不推导、互不替代。

---

## 3. 标量类型别名 `已更正`

**前缀固定**：`f` = 浮点（不指 `float` 这个具体类型）、`i` = 有符号、`u` = 无符号。

```cpp
using f32=float, f64=double;
using i8=int8_t, i16=int16_t, i32=int32_t, i64=int64_t, i128=__int128;
using u8=uint8_t, u16=uint16_t, u32=uint32_t, u64=uint64_t;
```

- `f64` 就是 `double`（64 位 IEEE），可被**转换**成 `f32`，但转换是独立运算，不代表它同时是两种格式。
- **`f64` ≠ 两个 `f32`**：`Unit<2,f32>` 与 `Unit<1,f64>` 字节数巧合相等，但类型、分量含义、运算规则完全不同；**禁止比特 reinterpret 当浮点提升**。
- 浮点互转＝精度丢失 + 范围收缩，**不属于整数式饱和**；只有**浮点 → 整数**才需饱和钳位（§20）。
- 白名单终版**十种**（§21.1）：`u8/u16/u32/u64/i8/i16/i32/i64/f32/f64`。`i128` 与 `Wide<N>` 属**扩展层**，可进 `Unit`，不参与自动通分（§18.4、§21.3）。

---

## 4. 存储与运算策略 `现行`

- **紧凑原生存储**：不为统一计算把所有数据存成 `double`；颜色仍 1 字节分量；`Unit` 无额外填充。
- **二元通分**：两操作数各自提升到**公共计算类型**再做运算（类比分数通分），公共类型须能无损表示两边。完整规则表见 **§18**。
  - 例：`Unit<3,u8> × Unit<1,f32>` → 两边先通分到 `Unit<3,f32>` 再乘。
- **通分 ≠ 固定提升**：固定提升是无脑全升 `double`；通分是双向对齐，有时只到 `f32`。规则集中在**一处 trait 查找表**，不散落在算子里。
- **两条通路别混**：纯计算通路（波形、坐标）可直接用 `Unit<N,f64>` 存储，零转换；图像/颜色/掩码通路存储紧凑，读时提升、写时饱和。

---

## 5. 饱和转换的动机 `归并 → §20`

- 只要允许「窄类型存储 + 结果写回」，就绕不开钳位；但**不散落 case**，全部收拢到唯一入口 `saturate_cast`。
- 曾设想的「免饱和路线」（小类型只读、运算一律落浮点、绝不回写整数）与 §24.9 的 `add_into<To>` 冲突，**已不采用**。
- 终版规则以 **§20** 为准（`inf` 默认钳边界、`NaN` 任何模式都失败）。

---

## 6. 嵌套规则 `现行`（最易踩雷）

- **嵌套合法**：`Scalar` 可以是另一个 `Unit`。例：`Unit<2, Unit<3,f64>>`＝一个单元含两个 RGB 单元。
- **库绝不自动拍平**：不做隐式摊平；不允许算子在遍历/通分/算术时偷偷递归钻进内层把 `Unit<2,Unit<3,f64>>` 当 6 个连续标量。「两个单元」≠「六个 `f64`」，不可互换。
- **算子只作用于直接一层**：`Unit<N,Scalar>` 走单层规则；`Unit<N,SomeUnit>` 基础算子不递归。想操作内层，用户自己循环/递归。
- **布局**：按 C++ 原生组合布局连续存放（`Unit<2,Unit<3,u8>>`＝连续两个 `Unit<3,u8>`）。
- **DataArray 对内部结构不透明**：只管存了多少个 `T`，stride 只跳到下一个顶层元素。
- **风险**：一旦放开自动递归，就出现两套维度（数组维度 / 单元结构维度），分量计数、通分、广播、遍历、子元素访问全部要分支——这正是 §6.2 要规避的爆炸源。
- **定位**：基础管线、绘图、波形、终端渲染只面向扁平 `Unit<N, Scalar>`；嵌套是可选高级用法。

---

## 7. 编译期元工具 `已更正`

> 曾一度标注「全部作废」，与 §7.1、§8.1 冲突。**真相是四个全保留**——删掉它们并不能阻止别人递归，只会把写正确递归的人一起关在门外；要守的线是「库自身不调用它们递归」。

| 工具 | 作用 |
|---|---|
| `is_unit_v<T>` | 是否为 `Unit` 特化 |
| `rank_v<T>` | 嵌套深度：单层 1，`Unit<2,Unit<3,f64>>` 为 2 |
| `inner_count_v<T>` | 直接下一层的元素数量（**不是**摊平总标量数） |
| `inner_type_t<T>` | 直接内层类型 |

- 元工具**只做结构自省**，供用户写自定义逻辑；库不调用它们去偷偷展开。
- **`is_unit_v` 是唯一对任意类型合法的**（非 `Unit` 返回 `false` 才合理）；其余三个**只对 `Unit` 提供**，传标量直接编译报错——于是「编译通过 ⇒ T 一定是 Unit」，无需处理「标量是几层」。
- 不提供 `flatten_size_v` / `flatten_t` 作为库内建行为；需要就由用户基于自省工具自己实现。
- 用户侧典型递归：

```cpp
template <class T> void walk(const T& v) {
    if constexpr (is_unit_v<T>)
        for (size_t i = 0; i < inner_count_v<T>; ++i) walk(v[i]);
    else print_scalar(v);
}
```

---

## 8. 边界与禁止 `现行`

**允许**：`Unit<N,Scalar>` 单层 ｜ `Vec` 作别名 ｜ 嵌套 `Unit` ｜ 自省元工具 ｜ 二元通分 ｜ 集中式 `saturate_cast`

**禁止**：

1. 单数组内混放不同 `Unit`（DataArray 永远同构）
2. 复刻完整 NumPy dtype 系统（itemsize/字节序/stride 配解释器）
3. `Unit<..., Vec<...>>` 双层打包
4. 库自动隐式拍平嵌套
5. 基础算子自动递归进内层
6. 两个 `f32` 比特重解释为 `double`
7. 算子内部散落饱和/转换 case

**异构与运行时分发**：不做元素级异构（不做 Python list 式混装）；不做完整 dtype 系统；运行时 variant/基类/tagged **不纳入基础路线**。若将来确需 DataFrame 式异构列，再单独评估 `variant` 分发（代价：`visit` 胶水、类型判断、报错可读性）。

---

## 9. 三条备选路线 `归并`

| 路线 | 做法 | 代价 |
|---|---|---|
| A 最简 | 全统一 `Unit<N,f64>` | 内存浪费，大图/波形缓存压力 |
| **B 折中（当前）** | 存储留紧凑类型，计算临时通分/提升 | 复杂度集中到「转换 + 饱和 + 提升」一小块 |
| C 全能 | 全类型 + 运行时 variant 分发 | 编译膨胀、visit 胶水、运行时类型转换 |

---

## 10. `DataArray` 职责 `现行`

> 一句话：**同类型元素的多维容器。管「元素放哪、怎么跳到下一个」；元素长什么样、代表什么、怎么算，全交给元素类型与上层。**

**负责（9 项）**：① 缓冲区分配/释放/对齐/所有权；② `shape` 与合法性校验；③ `stride` 与下标→偏移换算；④ 索引与越界检查开关；⑤ 视图与切片（复用缓冲、不拷贝、自带 shape/stride）；⑥ 同构保证；⑦ 基础遍历原语（交付完整 `T`，不拆元素）；⑧ 数组级 reshape/swap/维度置换（只改 shape/stride）；⑨ **数组级广播**（只管形状适配）。

**绝不负责（8 项）**：拆开/递归 `T` ｜ 自动摊平 ｜ 元素数学运算（加减乘点积插值通分饱和）｜ 标量范围/溢出/精度/数值含义 ｜ 推断语义（颜色？波形？）｜ 自动类型转换 ｜ 分量级广播 ｜ 元素内递归访问。

**硬性规则（10 条）**：

1. `T` 只要求 trivially copyable / 可放置，无其他特殊要求
2. 偏移只用 `sizeof(T)` + stride，不解析内部布局
3. 视图不延长缓冲寿命，调用方保证原缓冲存活
4. 视图不拥有内存；只有拥有者负责释放
5. stride 可非连续（跨步视图），但 shape 与 stride 必须自洽
6. 越界检查可选（发布可关，调试默认开）
7. 不能通过接口改元素类型；换类型必须外部显式转换出新数组
8. 两个 DataArray 只有**元素类型相同 + 形状匹配（或满足数组广播）**时可配对运算
9. 只知道 `sizeof(T)`，只知道大小，不知道里面是什么
10. 两个不同 `T` 即便元素大小相等，也当完全不同类型，绝不等价、绝不互转

**风险点**：非连续 stride 遍历慢且不自动拷贝 ｜ 嵌套 `T` 只当定长块 ｜ 视图生命周期错＝野指针（用者责任）｜ reshape 校验见 §23.1 ｜ 所有权混淆是最大内存坑 ｜ **数组级广播与分量级广播必须分清**。

---

## 11. 早期待办 `归并`

2026-12-06 九条开放问题**全部闭环**，逐项结论见 `data_layer_todo_list.md`：白名单→§21、通分表→§18、超范围钳位→§20/§24.8、扩展整型→§21.1、接口全集→§10/§22/§24、reshape 校验→§23.1、数组广播→§22.5/22.6、Unit 成员与运算→§12/§17、自省工具→§7.1。

---

## 12. `Unit` 实现细则 `现行`

**12.1 成员与访问**
- 裸数组 `comp[N]` **不公开**（会让人当向量用）。
- `operator[]` **只读**：`Unit` 是原子整体，不存在「只写某一分量」的合法状态。
- 具名访问：`Unit<2>`→`x,y`；`Unit<3>`→`x,y,z`；`Unit<N>`,`N>3`→`x,y,z` 映射第 0/1/2，其余用索引；`Unit<1>`→无具名。实现用 `enable_if` 约束的方法、**不做偏特化**（保住单一类型 + 聚合布局 + trivially copyable）。
- `data()`：已指定类型返回 `Scalar*`；未指定类型**不提供**（编译期不可调用）。

**12.2 构造**
- `Unit<N,S>` **无默认构造**，只有逐分量构造 / 从数组 / 从指针。
- `Unit<N,Unspecified<S>>` **有默认构造**＝整份无值。
- `specify(...)`：一次填满 N 个值，未指定→已指定，**零拷贝**（布局相同，只换类型）。
- `set_all`：参数类型与 `Scalar` 一致，默认参数为哨兵 `Ellipsis`，**只填直接一层**。
- 后果：「类型已指定但值不确定」这一灰色地带被彻底消除。

**12.3 布局**
- **无填充**：`static_assert(sizeof(Unit<N,S>) == N*sizeof(S))` 卡死。
- **不加 `alignas`**：自然对齐；「每元素 16 字节对齐」与「零填充」数学上不可兼得。需要逐元素 16 字节对齐就选 `N=4`（`Unit<4,f32>` 恰 16），或在缓冲区层面整体对齐。
- **必须 trivially copyable**——这是能当裸缓冲用的前提。

**12.4 数据源接管**
- **编译期卡死**：元素类型必须是 `Scalar`、长度必须恰好 N，`static_assert` 拒绝。
- **运行期不检查**对齐与连续性，直接强转接管那段内存；调用方保证合法。
- 来源不标准（类型或长度对不上）时**走显式 `own(src, Copy)` 拷一份**；这是显式入口，不属「隐式拷贝」（§15、§23.6）。

---

## 13. `Unspecified` 标记（整份无值） `现行`

- 可包任意 `T`（标量、`Unit` 均可）；唯一语义「这里面没有值」；**零内存**（布局与 `T` 相同，只换类型）；**整份粒度**——`Unit` 原子，不存在「只有 R 有值」。
- **运算禁令**：参与运算在入口第一道 `static_assert(!contains_unspecified_v<...>)` 就炸；用户再包一层照样炸。
- 状态在类型上，所以 `Unit<3,u8>::data()` 必然可用；`Unit<3,Unspecified<u8>>` **没有 `data()`**，连调用机会都没有。
- **不引入运行期错误码**：错误码是给运行期才发现的问题用的。
- 转换：`Unit<3,Unspecified<u8>>` --specify--> `Unit<3,u8>`，生成新类型的值（布局同，零拷贝），旧态不留痕。
- **与逐格缺失的分工**：`Unspecified` 只表达整块无值；「某几格没数」是逐格缺失，`Unit` 原子 + `DataArray` 同构两条一起使它**无法用类型表达**，承载改在系列层（§31.7）。三条弯路（`masked_array` / 存储位图 / 哨兵 `NaN`）见 §31.4。

---

## 14. 所有权三档 `现行`

**原则：所有权档位必须由入口函数名显式表达，永不允许隐式共享或隐式拷贝。**

| 入口 | 语义 | 谁保证寿命 | 开销 |
|---|---|---|---|
| `borrow(ptr, shape, stride)` | 借裸指针，不持有 | 调用方 | 零 |
| `share(buffer)` | `shared_ptr` 引用计数 | 库 | 原子计数 + 16 字节头 |
| `own(src, Copy/Take)` | 拥有，库分配或接管 | 库 | 一次搬运或零拷贝 |

- `own` 的布尔用具名常量：`inline constexpr bool Copy=true, Take=false;` 调用必须写 `own(src, Copy)` / `own(src, Take)`，**杜绝 `own(src, true)`**。`Take`＝接管源内存（move），源随即失效。
- `share` 用 `shared_ptr<Buffer>` 管整块内存，**绝不用 `shared_ptr<Unit>`**；视图用 **aliasing 构造**指向偏移，共享同一控制块（等价 NumPy `.base`）。16 字节头只挂 `DataArray`，**绝不进 `Unit`**。缓冲不得反向持有 `DataArray`。用 `make_shared`（一次分配）。
- 与 NumPy 对照：NumPy 是「默认 view + flag 判定 + 不标准时 ufunc 内部临时 copy + `.base` 吊住内存」；我们把那些隐式行为**显式化成三个函数名**。

---

## 15. 视图 vs 拷贝 `已更正`

> 早期写「来源不标准 → 规范化拷贝」，与 §23.6、§30.4「库不产生任何隐式拷贝」冲突，**已作废**。

1. **默认不拷贝**：跨步输入由 stride 内核直接算（§30.2 入口一次分支 + 双内核），不对齐也不自动重排。
2. **拷贝只发生在两个显式入口**：`clone()`（§22）、`as_contiguous()` / `as_row_major()`（§30.4、§34.3）。
3. **要不要拷由调用方判断**：要读多次且跨步明显拖慢，自己调一次 `as_contiguous()`；库不替他决定。
4. 显式拷贝的附带好处：免疫源数据被改、免疫生命周期问题。

---

## 16. `Unit` 相等与哈希 `现行`

**16.1 `operator==`**
- 逐分量精确比较，嵌套**递归逐层**。浮点按标准语义：`-0.0 == 0.0` 为真，`NaN` 与任何值（含自己）不等。
- 整数可整块比加速；浮点**不可按字节整块比**（字节语义与 `==` 冲突）。

**16.2 `approx_equal`**
- **两参数版本禁用**（无该重载），必须显式带容差：`approx_equal(a,b,DefaultTolerance<S>{})` 或 `Tolerance<S>{abs,rel}`。
- 默认容差按 `Scalar`：`u8→0`（即精确）、`f32→1e-6`、`f64→1e-12`。
- 目的：每处容差比较在代码上都看得出。
- 容差相等**不具传递性** → 不可用作排序键、`map`/`set`、去重、分组。

**16.3 `hash`**
- 对所有 `Scalar` 提供（含浮点），但 **`==` 从不经过 `hash`**。
- 只用单向蕴含「hash 不同 ⇒ 必不等」；**不用**「hash 相同 ⇒ 相等」。
  - **整数 `Unit`**：先比 hash，不同即不等；相同再逐分量。`Unit<3,u8>` 的 24 位天然完美散列，等价一次整块比较。
  - **浮点 `Unit`**：跳过 hash，直接逐分量比（因为 `-0.0/+0.0` 值等位异、`NaN` 位同值不等，单向蕴含在浮点上不成立）。
- 浮点 hash 仅用于散列/粗筛，**不得**用于依赖 hash+eq 契约的容器去重。

---

## 17. `Unit` 运算符策略 `现行`

- `Unit` 是**值类型**（地位等同 `int/float`），自带运算符，不必绕到外部 math 层。
- **自动通分，小转大、整转浮**；结果是公共类型，**绝不原地改写类型**；`N` 不同不做隐式广播（见 §24.8）。
  - `Unit<3,u8> + Unit<3,u8>` → `Unit<3,u8>`（同类型走 Wrap，§18.1）
  - `Unit<3,u8> + Unit<3,f32>` → `Unit<3,f32>`
  - `Unit<3,f32> + Unit<3,f64>` → `Unit<3,f64>`

---

## 18. 二元通分规则表 `现行`

**18.1 同类型窄整数：双层策略**
- `operator+` 等语法糖默认 **Wrap**（保持类型、回绕，同 NumPy）。
- 底层 `add` 提供 **Promote** 切换。两种传参都给：

```cpp
add<Promote>(a, b);      // 编译期固定策略，零开销
add(a, b, Promote{});    // 运行时切换，便于整条管线开关
```

- 策略标签定义（全库唯一定义处）：`struct Wrap{}; struct Promote{}; struct Checked{};`

**18.2 整数 × 整数：位宽规则**

> 所需位宽 = `max(位宽A, 位宽B) + (符号混合 ? 1 : 0)`，取能容纳的最小标准类型。

| A | B | 结果 |
|---|---|---|
| `u8` | `i8` | `i16` |
| `u8` | `u32` | `u32` |
| `u32` | `i32` | `i64` |
| `i16` | `i16` | `i16` |

- **不用 C++ 内置整型提升**：`u32 + i32 → u32` 会把负数当巨正数，**静默算错比报错更糟**。

**18.3 整数 × 浮点：2^53 分档**
- **档一（安全，自动通分）**：`u8/u16/u32/i8/i16/i32` 与 `f32/f64` 混合，自动通分到浮点（全部取值能被 `f64` 53 位尾数无损表示）。
- **档二（不安全，编译期拒绝）**：`i64/u64` 与浮点混合**直接编译报错**，要算必须显式转换。
- 理由：零运行时开销；保住最常用通路（`u8` 颜色 × `f32` 权重、`i32` 坐标 + `f32` 偏移）；只拒唯一会静默出错的组合。

**18.4 超过 64 位**
- 所需位宽 > 64 且 `__SIZEOF_INT128__` 存在 → 提升到 `i128`；不支持（MSVC）→ **编译期拒绝并提示「此平台需显式拼 `Wide`」**。
- `Wide<N>` 等高精度类型**不参与自动通分**，须显式转换。

---

## 19. 浮点互转与 NaN/inf `现行`

**19.1 窄化必须显式**（`f64→f32` 总是有损）
- `static_cast<f32>(x)`：标准写法，零成本无检查。
- `to<To>(x)`：库统一入口，逐分量处理 `Unit`，便于集中加检查。`Unit` 版：`to<Unit<3,f32>>(u)`。

**19.2 检查三态**

```cpp
enum class Convert { Exact, Lossy, Overflow };
is_lossless<To>(x);   // Exact 无损 / Lossy 丢精度不溢出 / Overflow 超范围（浮点变 inf、整数被钳）
```

**19.3 NaN/inf：默认 IEEE 传播，`Checked` 切换严格**
- 默认：`inf+1=inf`、`NaN+任何=NaN`，零检查零开销。
- `Checked`：一出现 `inf`/`NaN` 当场拦截。
- `a+b` 默认传播 ｜ `add<Checked>(a,b)` 模板版 ｜ `add(a,b,Checked{})` 对象版（与 `Promote` 完全同构）。

**19.4 错误返回复用库内 `expected`**
- 不新造错误结构；`Checked` 命中返回 `expected`，不中断执行。不用 `std::expected`（C++23）。

**19.5 谓词（只判断不拦截）**
- `is_finite(u)` / `is_nan(u)` / `is_inf(u)`；需三分类用 `classify` → `Finite`/`Inf`/`NaN`。

---

## 20. `saturate_cast` 规范 `现行`

```cpp
saturate_cast<To>(v);            // 默认宽松：饱和钳位，必定给值
saturate_cast<To, Checked>(v);   // 严格：非法输入返回 expected
saturate_cast<To>(v, Checked{}); // 对象版
```

| 输入 | 默认 | `Checked` |
|---|---|---|
| 有限值在范围内 | 成功，原值 | 成功 |
| 有限值越界 | 成功，钳到 `max`/`min` | 成功（钳位是本职，不算错误） |
| `inf` | 成功，按方向钳到 `max`/`min` | **失败**，返回 `expected` |
| `NaN` | **失败**，返回 `expected` | **失败**，返回 `expected` |

- 规则一句话：**能钳就钳，不能钳就报错。** `NaN` 不是数，任何模式都失败。
- 先例（备查）：饱和派＝Rust `as`、Wasm `trunc_sat`、GPU unorm（`NaN→0`）；报错派＝IEEE invalid、Python `int(inf)`、Rust `TryFrom`、Wasm `trunc` trap；反面教材＝NumPy `astype` 对 `inf` 产垃圾值 + warning。本库取**混合**：`inf` 走饱和（有方向），`NaN` 走报错（无方向）。

---

## 21. 标量白名单与错误策略 `现行`

**21.1 白名单十种**：`u8/u16/u32/u64/i8/i16/i32/i64/f32/f64`。
理由：`Promote` 必须有更宽落点（`u32+i32→i64`）；缺 `i64/u64` 这套机制就残废。

**21.2 进白名单 ≠ 全能自动混合**：获得算子、`hash`、`==`、`saturate_cast`、整数间通分、`to<>`、`is_lossless`、序列化；但 **§18.3 的 2^53 规则照样生效**，`i64/u64` 与浮点混合仍编译期拒绝。

**21.3 扩展类型**：`Wide<N>` / `Decimal<scale>` / `DoubleDouble` / `DigitStr<N>` 都是固定宽度 POD，可进 `Unit`，属**补充层**（核心层走硬件快路径，扩展层走软件实现）。每个类型须自成 8 项能力（算子/hash/==/通分/saturate_cast/to/is_lossless/序列化），逐个评估，不一次性全做。

**21.4 错误策略**：调试版与发布版**行为完全一致——只返回 `expected`，不加 `assert`**。理由：`expected` 已显式暴露失败路径，再断言等于不信任调用方。

---

## 22. 拷贝语义 · 形状 · 广播 `现行`

**22.1 拷贝构造默认 COW**

```cpp
DataArray b = a;      // 共享，计数 +1，零成本
auto c = clone(a);    // 立即深拷贝
auto d = share(a);    // 强制共享，不做 COW 保护
```

- 写入口只给 `mutable_data()` / `write()`，返回指针前完成 detach；**`data()` 只读**，永不露裸可写指针。
- **detach 用克隆，不用夺权**：夺权会打断其他持有者，须配 epoch 才不崩，成本高于一次克隆。

**22.2 COW 两个坑**
1. **计数检查只在取可写视图时做一次**，绝不在元素循环里查（每元素一次原子读会毁掉热路径与向量化）。
2. **取可写视图即作废此前所有指针与迭代器**（写入文档契约；克隆会使老 buffer 换地址）。

**22.3 形状表示**

```cpp
template <size_t Rank> struct Shape { size_t ext[Rank]; };   // Shape<2> = 16 字节，可进寄存器
```

- **不用 `std::vector`**（一次堆分配 + 多层间接，形状开销比数据还大）。
- 传递：`DataArray(shared_ptr<Buffer>, Shape<Rank> shape, Shape<Rank> stride, size_t offset)`。

**22.4 静态/动态分层**
- 底层动态：`DataArray<T>` + `Shape<Rank>` 成员。
- 静态薄壳：`FixedArray<T,W,H> : DataArray<T>`，编译期常量喂构造，常量折叠（stride 成即数、shape 比较消失）。**不是第二套实现**。

**22.5 广播＝stride 0 视图**（不复制数据）

```
(80,25) stride=(25,1)
( 1,25) stride=( 0,1)   ← 第一维步长 0，访问任何行都是同一行
```

- 零拷贝零复制，读多一层地址乘法。
- **广播结果只读**：写 stride 0 会重复覆盖同一块；要写必须 `clone()`。

**22.6 广播的分层规则**
- 编译期形状：自动按 NumPy 规则（尾部对齐、尺寸 1 可广播），错误在编译期。
- 运行期形状：不一致**直接报错**，想广播须显式 `broadcast_to<80,25>(b)`，把意图写进代码。
- 标量广播：任何情况都自动。
- 目的：避免 NumPy 式「隐式广播 → 静默错算」。

---

## 23. 结构变换 API `现行`

**23.1 capacity 与 shape 分离**
- `capacity`＝缓冲实际容量（不变）；`shape`＝当前视图覆盖范围（任意 reshape）；`stride`＝下标→元素步长。
- **reshape 只校验「元素总数 ≤ capacity」**，超出返 `expected`。允许「少」（随时 reshape 回来，数据不丢），禁止「多」。
- 不要求严格相等：视图体系（切片、stride 0、窗口）本来就需要容量与范围分离。

**23.2 `reshape`**：只改 shape/stride，零拷贝；总数 > capacity → `expected`。

**23.3 `transpose`**：任意维度置换，运行期与编译期双给；只重排 stride，零拷贝。

```cpp
a.transpose({2,0,1});      // 运行期序列
transpose<2,0,1>(a);       // 编译期序列，薄壳零开销
```

**23.4 `squeeze` / `expand_dims`**：均做 `reshape` 薄封装；**只对 `size==1` 的维度操作**，想挤非 1 维（`(5,3,25)→(5,25)`）必须报错拒绝。

**23.5 读写权限三分**

| 操作 | 语义 | 写的时候 |
|---|---|---|
| `slice`/`reshape`/`transpose`/`squeeze`/`expand_dims` | 视图，同一份数据 | **写穿原数组**，无 COW，别名效应写进文档 |
| `DataArray b = a;` | 拷贝构造 | **COW**，共享则克隆，b 改不影响 a |
| `clone(a)` | 明确深拷贝 | 完全独立 |
| 广播（stride 0） | 多对一映射 | **绝对只读** |

- 判据：**映射一对一 → 可写；多对一 → 只读。**
- 已废弃方案：曾想「变换结果一律只读、要写必须 clone」，因不符直觉而放弃，只保留广播的只读限制。

**23.6 无隐式拷贝**：唯二分配新内存的地方＝**运算结果** 与 **显式 `clone`**；其余要么视图、要么借用。调用点看不出来＝等于没有。

---

## 24. 迭代器 · 分配器 · 越界 · 特殊数组 · 批量运算 `已更正`

**24.1 迭代器**
- 两种类型、各一份实现：`contig_iterator`（`++` 即地址 +1）与 `strided_iterator`（`++` 加 stride，解引用一次乘加）。
- **选择发生在调用处**，由 §30.2 那一次入口判断选出；**不存在 `is_contiguous_v<View>` 这类连续性类型属性**（早期写法已废，连续性在运行期判）。
- 三者内联后都退化为最优循环；三种入口全给：元素迭代 / `rows()` / `flatten()`。

**24.2 分配器**：`DataArray<T, Alloc = DefaultAlloc>`；`DefaultAlloc` 用对齐分配保证 **32 字节对齐**；可替换。

**24.3 越界**
- `at(i)` **永远检查**，越界返 `expected`（不用异常）。
- `operator[]` 默认不查（零开销，同 `vector`）；宏 **`TECHART_BOUNDS_CHECK`** 打开时 `[]` 也查。
- 检查只发生在「下标→地址」这一层（`[]`/`at`、多维索引、`slice` 参数、`reshape` 总数、迭代器解引用可选）。
- **一旦 `data()`/`mutable_data()` 交出裸指针，后续无法检查。**

**24.4 零大小数组合法**：`(0,25)`、`(5,0)`、`(0,0)` 都允许（总数 ≤ capacity）；空视图参与运算结果自然为空，不特判；之后可 reshape 回非空，数据没丢。

**24.5 0 维不支持**：至少 1 维，`Shape<0>` 编译期拒绝。理由：标量已由 `Unit<1,S>` 覆盖；0 维会让 transpose/squeeze/rows/广播/迭代器处处特判。

**24.6 批量运算三入口**（同一份实现）：`a+b` ｜ `add<Promote>(a,b)` ｜ `Add{...}(a,b)`。

**24.7 原地运算**

```cpp
a += b;                // 等价 add_into(a,a,b)
add_into(dst, a, b);
```

- **完全别名**（`a += a`）安全（每元素只读自己）。
- **部分重叠**（`dst=a.slice(1,n)`、`src=a.slice(0,n-1)`）**必须报错**（会覆盖未读数据）。
- **目标为 stride 0 多对一视图 → 拒绝**。
- 别名检测只做一次（比 `ptr+offset` 与 stride 得到的区间），不在循环里做。

**24.8 分量级广播**：规则一条——**有一边是 `Unit<1>` 就广播，否则 `N` 必须相等**。`U3*U1` ✅、`U3*U3` ✅、`U2*U3` ❌ 编译期报错。**不做笛卡尔积枚举**；需外积/补齐用显式 `outer(a,b)` / `pad<N>(v)`，绝不隐式猜。

**24.9 运算输出类型**
- 新建结果永远是通分后公共类型，**不允许指定**。
- 原地写回 `add_into<To>(dst,a,b)` **允许指定目标类型**，一步完成「算+收窄+写回」。
- `add` 后接 `to<>` 语义等价但开销不等价：前者产生公共类型的完整临时（两遍遍历、两块内存），后者一遍遍历零临时。

**24.10 归约**
- 两种输出都给：`sum(a)` 全归约返 `Unit`；`sum(a, axis)` 轴归约返数组。
- **嵌套 `Unit` 编译期拒绝**（只有扁平 `Unit<N,Scalar>` 可归约；用户用 `inner_count_v`/`inner_type_t` 自己逐层处理）。不采用 `sum<level>`：要新造层级语义，成本高、易与 `rank` 混淆。
- **累加器自动提升**：整数用 `i64`/`u64`，`f32` 用 `f64`（避免 `u8` 求和回绕）。
- 另给 `sum_as<To>(a)` 供需要特定结果类型时用。

---

## 25. 批量运算的数值异常传播 `已更正`

**25.1 错误对象只带错误码，不带位置**：`expected<T,E>` 的 `E` 只是错误码（`NaN` 出现 / `inf` 出现 / 溢出 / 除零）；下标与坐标是运行时数据，两者不同层。

**25.2 定位是另一组函数**

```cpp
enum class InvalidKind { NaN, Inf, Both };
first_invalid(a, InvalidKind::NaN);   // expected<size_t>
scan_invalid(a,  InvalidKind::NaN);   // 全部非法下标，或仅计数
```

- 只在需要定位时单独调用，不让每次运算背记录开销；无非法元素返 `expected` 空分支。
- 命名：早期 `Mask::NaN` 易与 §31 的 `Bitset` 混淆，**已改 `InvalidKind`**。

**25.3 两种遍历策略**

| 策略 | 行为 | 结果数组 |
|---|---|---|
| `Checked` | 遇首个非法立即返回 | **部分未计算**，其余保持未写入 |
| `CheckedFull` | 跑完整批再统一报错 | **完整** |

- `Checked`＝快路径（只想尽快知道有没有炸）；`CheckedFull`＝调试路径（要看全貌）。两者返回同一种 `expected`，只是填充程度不同；**文档必须写明 `Checked` 结果部分有效**。

---

## 26. 序列化 `现行`

**26.1 两个入口**

```cpp
save(a);        // 自描述：magic + 版本 + 布局
load<T>(path);  // 读自描述
raw(a);         // 裸数据，无头，读的人自己负责
```

**26.2 字段用语义枚举**

```cpp
enum class Field { Magic, Version, TypeId, Shape, Stride, Offset, Data };  // 7 个
```

**26.3 布局表 = `Field` 序列**
- 用户传入一串 `Field`（list/vector/array/DataArray 都收），表示字段在文件中的先后顺序。库给默认，想改自己改。

```cpp
save(a);                                                   // 默认 [Magic,Version,TypeId,Shape,Data]
save(a, {Field::Magic, Field::Version, Field::TypeId,
         Field::Shape, Field::Stride, Field::Offset, Field::Data});
```

- **硬约束：`Data` 必须最后**（唯一长度不定的字段），其余任意排。
- **`stride`/`offset` 不设独立开关**：写进布局表就存，不写就不存（默认不写，写入时自动连续化）。

**26.4 `layout_id`：32 位 nibble 编码（可逆，不是哈希）**
- `Field` 是库定死的 7 个值、位置只需 0..7，整个布局可**完全编码**进 `uint32_t`，无碰撞。

```
每 Field 占一 nibble，值 = 该字段在文件中的位置，0xF = 不写

[31:28] nibble7 保留（扩展）
[27:24] nibble6 Data
[23:20] nibble5 Offset
[19:16] nibble4 Stride
[15:12] nibble3 Shape
[11:8]  nibble2 TypeId
[7:4]   nibble1 Version
[3:0]   nibble0 Magic
```

- 默认布局 → **`layout_id = 0x04FF3210`**。
- 编码/解码纯位运算，**可逆、无碰撞、人能读**。
- 选 32 位而非 16 位：7×4=28 位，16 位装不下任意排列；nibble7 留给未来新字段（校验和、时间戳），格式不用改。16 位两个退让方案已否决（纯 bitmask 不能换序；factoradic 省 2 字节但要引入编解码算法）。

**26.5 布局不写进文件，只写 `layout_id`**
- 头里 4 字节，读取方自己算 id 比对：

```
layout mismatch: file 0x04FF3210, local 0x04003210
```

- **不匹配直接报错**，绝不猜、绝不静默读成错位垃圾。成本 4 字节换「读不懂就立刻失败」。

**26.6 谁改布局谁负责，但跨程序必须能被发现**
- 库不校验语义兼容、不自动迁移。但「自己承担」只在同一代码库成立；跨程序读、文件分发、长期存档、库升级、第三方工具读这五类场景，读写双方不是同一个人。`layout_id` 不承担兼容，只承担**「发现不一致」**。

**26.7 字节序：强制小端**
- 写一律转小端，读时转回本机序。x86/ARM（含 M1）本身小端，转换编译期消除。大端（s390x 类）多一次转换换全平台可读。
- 否决「本机序」（大端机器上不报错、只输出反向数据＝静默错算）；否决「头里记字节序」（既强制小端该字段就多余，还要防标志位本身是反的）。

---

## 27. 与绘图管线衔接 `现行`

**27.1 边界只交付 span，不交付 `DataArray`**——渲染层只需 6 个量：

```
base_ptr   数据起始地址         elem_size  单元素字节数（u8=1 / f64=8 / Unit<3,u8>=3）
scalar     分量类型             unit_n     一元素几个分量（1=裸标量）
width,height 真实网格尺寸        row_stride 两行间字节距离
```

`capacity`、`offset`、allocator、COW 计数、所有权**一律不过界**（渲染层知道只会出错，比如以为自己能改缓冲）。

**27.2 两个 view 类型（不用 bool 参数）**——只读/可写是**类型属性**（同 §23.5「一对一可写、多对一只读」）。

```cpp
enum class ScalarCode : uint8_t { U8,U16,U32,U64,I8,I16,I32,I64,F32,F64 };

struct ConstArrayView {
    const void* ptr = nullptr;
    size_t      elem_size = 0;    // unit_n × sizeof(scalar)
    ScalarCode  scalar = ScalarCode::U8;
    uint8_t     unit_n = 1;
    size_t      width = 0, height = 0;
    ptrdiff_t   row_stride = 0;   // 字节
    bool contiguous() const { return row_stride == (ptrdiff_t)(width * elem_size); }
};
struct ArrayView { void* ptr; /* 其余同上 */ };
```

- **`elem_size` 与 `unit_n` 分开存**：算 colormap 要知道分量类型，也要知道一元素几个分量，合并成「像素字节数」就丢信息。
- **不搞 `ElemKind::RGB8` 扁平枚举**（10×N 会枚举爆炸）；用 `(scalar,unit_n)` 二元组，新增长度零成本。
- 两者都 **POD、trivially copyable、≤64 字节**，可跨动态库、能塞 C 接口。
- `row_stride` 用**字节**：连续与跨步统一，渲染层不做乘法。

**27.3 产出方式继承既有写权限规则**

```cpp
ConstArrayView      v  = arr.as_view();           // 永远成功
expected<ArrayView> mv = arr.as_mutable_view();   // 可能失败
```

失败原因全部来自已定规则（不是新决策）：stride 0 → 拒绝（§23）；COW 未独占 → 先 detach 再交可写指针（§22.1）；交出 `ArrayView` 即作废旧指针（§22.2）；可写 view 写穿原数组、不产生 COW、不产生副本。

**27.4 双入口：一份实现，两种检查时机**

```cpp
expected<void> render(ConstArrayView v);                  // ① 擦除版：动态/脚本/跨模块
template<typename T> expected<void> render(const DataArray<T>& a) {  // ② 模板薄壳
    static_assert(is_renderable_v<T>, "render 仅接受 u8/f32/f64 标量，或 Unit<3,u8>/Unit<4,u8> 像素");
    return render(a.as_view());
}
```

- `is_renderable_v<T>` 是渲染层声明的编译期白名单：不支持组合**永远进不来**，不会「能编译、运行期才报码」。
- 内部只在入口分派一次，之后零分支：

```cpp
switch (v.scalar) { case U8: → dispatch_unit(type_identity<uint8_t>); case F32: …; case F64: …;
                    default: return unexpected(ErrorCode::UnsupportedScalar); }
switch (v.unit_n) { case 1/3/4: → render_impl<S,N>; default: return unexpected(ErrorCode::UnsupportedUnitN); }
```

- 两层 switch 都在最外层各一次；`render_impl<S,N>` 内是纯模板，热循环零 `kind` 判断。**「移到运行期」不等于变慢，只等于错误晚发现——而这点由双入口补掉。**

**27.5 生命周期**：view 是**借用**，不延长源数组寿命，只在调用期间有效；**禁止存进成员变量**，要留存就 `clone()`。此条写进头文件注释，不靠口头约定。

**27.6 尺寸契约：交接归 view，转换归管线**
- `width/height` 如实报真实网格，**view 不做尺寸适配**（数据 1920×1080、终端 80×25，view 仍报 1920×1080）。
- **重采样属于渲染管线**；Data 层最多提供 `sample_nearest` / `sample_linear` 原语，选哪种由管线定。
- 理由：尺寸适配策略（最近邻/双线性/字符密度校正）是渲染语义，塞进 Data 层它就变成绘图库了。

**27.7 三类消费场景**

| 场景 | 格式一致？ | 走法 |
|---|---|---|
| TUI 热力图 | 否：f64→ANSI 色块 | view → colormap → 光栅化（转换在管线） |
| GUI 贴 RGB 位图 | 是：`Unit<3,u8>` 行主序即 RGBRGB… | view 直接吃，零拷贝 |
| 导出 PNG | 否：f64→编码器 | 转换 |
| 实时曲线重绘 | 是：同一块 f64 反复喂 | view + 原地更新，零分配 |

- 附带红利：`DataArray<Unit<3,u8>>` 行主序天然是 **interleaved** `RGBRGB…`，与终端及多数图像 API 一致（选 `Unit` 而非 planar 的意外收益）。

---

## 28. `constexpr` 范围 `现行`

**28.1 这是物理限制**：C++20 P0784 transient allocation——常量求值结束时，期间分配的内存必须已释放。故任何自己持有堆内存的类型**无法定义成全局 `constexpr`**。

| 类型 | 常量求值中可用 | 全局 `constexpr` |
|---|---|---|
| `int` / `T[N]` / `std::array` | ✅ | ✅ |
| `std::vector` / `std::string` / `unique_ptr` | ✅ C++20 | ❌ |

```cpp
constexpr int sum3() { std::vector<int> tmp{1,2,3}; ... }   // ✅ 临时容器，结束前销毁
constexpr std::vector<int> v = {1,2,3};                     // ❌ 永远做不到
```

**28.2 本库分档**

| 类型 | 常量求值 | 全局 `constexpr` |
|---|---|---|
| `Unit<N,S>` | ✅ | ✅ |
| `DataArray` 静态版（`FixedArray` 薄壳，容量在对象内） | ✅ | ✅ |
| `DataArray` 动态版（堆 + allocator） | ✅ 临时容器 | ❌ 不可能 |

- `Unit` 全量 `constexpr`（构造/`[]`/`x,y,z`/`==`/`set_all`/逐分量算术）：无堆无指针、成员全字面类型，能进 `static_assert`，也能 `constexpr Unit<3,f64> kColor{...}`。
- 动态版只承诺「可在 `constexpr` 函数中当临时容器」，求值结束前销毁；**不假装能全局 `constexpr`**，边界写进文档。

**28.3 不做**：不自造 `consteval` 专用堆把动态结果转静态数组（需整套类型体系，成本远超收益，违反零依赖单一实现）。

---

## 29. 模板报错与静态断言 `现行`

**29.1 分层：concept 管门，`static_assert` 管诊断**
- 纯 `static_assert` 的问题：同一约束在每个算子各写一遍，改一片、文案漂。
- 纯 concept 的问题：只说 `constraints not satisfied`，**不指出哪一条**。

```
concept              → 外层签名门：不满足就不进候选，SFINAE 友好
trait + static_assert → 内层诊断：进来后哪条不合法，文案精确可行动
```

**29.2 约束抽成具名 trait，断言从 trait 派生**

```cpp
template<typename A, typename B> concept SameScalar = is_same_scalar_v<A,B>;

template<SameScalar A, SameScalar B>
Unit<...> operator+(const A& a, const B& b) {
    static_assert(n_of_v<A> == n_of_v<B>,
        "Unit 加法要求两边分量数相同；需要广播请显式使用 broadcast()");
}
```

- 约束集中一处，改一处全局生效；报错指向**语义名字**而非内部第 137 行的 `enable_if`。

**29.3 文案规范**：一句话说清哪条不满足 → 紧跟实际值（`N=2 vs N=3`）→ 给出出路（`broadcast()`/`to<>()`/`as_contiguous()`/`saturate_cast<>()`）→ 全库风格统一（中文、句式一致、无 `error:` 前缀）。

**29.4 禁止**：公开 API 签名上出现裸 `enable_if`（只能 concept）｜「invalid」类无信息断言 ｜ 一个 `static_assert(false)` 兜底所有情况。

---

## 30. 性能取舍：连续性与跨步 `现行`

**30.1 不设人工白名单**：指名单位（"高性能算子只收连续"）会漏、会漂，判断标准只存在人脑子里。

**30.2 一个入口、一次分支、两个内核**

```cpp
if (all_contiguous(a...)) return run_contig<Op>(a...);   // 裸指针内核，可向量化
else                      return run_strided<Op>(a...);  // stride 内核（§24.1 的迭代器）
```

- 连续性判断**只在入口一次**，不在元素循环里。**零拷贝、零报错、任何布局都能算，用户无感。**

**30.3 慢路径是默认，热点用 `<Fast>`**
- `add(a,b)`：任意 stride，正确性优先，零拷贝，可能慢。
- `add<Fast>(a,b)`：要求连续，不满足**返回错误**（文案：`"跨步输入，请显式调用 as_contiguous()"`），**一个字节都不拷**。
- `<Fast>` 是**校验**不是拷贝；是用户主动的承诺，不是库替他决定。

**30.4 拷贝永远显式**：`as_contiguous()` 是全库唯一产生连续副本的入口；`add<Fast>(a.as_contiguous(), b)` 成本写在同一行。守住 §15。

**30.5 不把连续性塞进类型**：`ContiguousView`/`StridedView` 类型化会与已有 Const/Mutable 组成 4 种 view，每个签名写两遍、链式调用一路变形——**成本落在全库每个签名，收益只是一次分支**。

**30.6 不加 `AutoContig` 标签**

| | 加标签 | 写 `as_contiguous()` |
|---|---|---|
| 用户成本 | 少写一行 | 一行，二十来字符 |
| 库成本 | 一个标签 + 每个签名都要接住 | 零 |
| 文档成本 | 要解释三种策略与「这次到底拷没拷」 | 零 |
| 可预测性 | 同一调用有时 3ms 有时 40ms | 成本在调用处 |
| 语义负担 | 「不满足就报错」与「不满足就悄悄拷」两种哲学混层 | 无 |

**结论：机制永远只有两个——`<Fast>` 校验、`as_contiguous` 建立。策略标签只留 `Fast`。** 调用方只有三种做法：

| # | 做法 | 拷贝？ | 失败时 |
|---|---|---|---|
| 1 | 默认路径 | 无 | 不失败，按 stride 算，慢 |
| 2 | `<Fast>` | 无 | 报错，提示去 `as_contiguous()` |
| 3 | 手动 `as_contiguous()` | 显式一次 | 不失败 |

**30.7 代价参考（写进文档，不写进代码）**

| 算子类别 | 跨步代价 | 建议 |
|---|---|---|
| 逐元素算术 `+ - * /` | 高（向量化失效 3~5×） | 热点用 `add<Fast>` |
| 归约 `sum`/`mean` | 高 | 同上 |
| 切片/转置/reshape | 零（不碰数据） | 无需处理 |
| 打印/序列化/交渲染层 | 低（一次遍历） | 无需处理 |

这是给人的建议，不是代码白名单。

---

## 31. 缺失数据：不做掩码数组 `现行`

**31.1 已被定死的原则**：一个 `Unit`/标量**只能整体有值或整体无值**，无中间态。`Unit<3,Unspecified<u8>>`＝三个分量全无值；不存在「只有 R 没有 G」。「`int` 拆两份存」等于 `optional<int>`——1 字节行为立刻 2 字节起，且破坏原子性，**已排除**。

**31.2 信息论结论：逐格缺失无法用类型表达**。N 个格子的「有/无」是 N 比特额外信息，只能落在三处：

| 落点 | 例子 | 问题 |
|---|---|---|
| 值里（哨兵） | `NaN` | 整数无空位；与「`NaN`＝数值异常」撞车 |
| 类型里 | `Unspecified` | **做不到**：DataArray 同构，类型一统一就是全有或全无 |
| 旁边 | 位图/名单 | 多一块数据 + 要定义传播规则 |

`DataArray` 同构 + `Unit` 原子，两条一起封死「类型里」这条路。

**31.3 结论：逐格缺失不支持，整块缺失照旧**
- 整块没数 → `Unit<N,Unspecified<S>>`（零内存，参与运算编译期爆炸）。
- 断点/中间缺一段 → **分段**（切成多个完整连续区间，系列持区间列表），零新机制。

**31.4 三条被否决的方案**

| 方案 | 参照 | 否决理由 |
|---|---|---|
| A 哨兵 `NaN` | NumPy 主流 / pandas 老体系 | 整数无空位；与「`NaN`＝异常」混为一谈；一次污染整条链 |
| B 公开掩码对象（`mask` 同形自动传播） | NumPy `masked_array` | 官方自己承认不如 `NaN` 体系、建议浮点优先 `NaN`；会与既有 `Unspecified`、`NaN` 两套语义打架 |
| D 存储层位图 + `NullableArray` | pandas 2.0 Arrow（validity bitmap） | 表达力最全（1 bit/元素），但多一个类型，运算/序列化/渲染 view 全要多走可选路径 |

**31.5 为什么「pandas 用位图」不能照抄**：它成功的前提是**掩码永远不外露**（用户只见 `pd.NA` 哨兵，从不出现会传播的 mask 对象）。而我们 `Unit` 原子、`DataArray` 同构，一旦引入 `NullableArray`，可选性会沿 `operator[]`/`as_view()`/`add()`/`save()` 渗到所有签名。

**31.6 责任归属**：缺失是**数据的出身信息**，不是缓冲区属性。Data 层永不知「为什么空」。将来要「省内存地表达整数缺失」，那是 **Ingest 层**职责（导入时升格浮点+`NaN`，或自维护 side-table）。

**31.7 逐格缺失的承载：系列层**

```cpp
struct Segment { DataArray<T> data; Bitset valid; };  // valid 空 = 全有效（零成本特例）
struct Series  { std::vector<Segment> segs; };        // 通常 1 段，有断点才多段
```

| 缺失形态 | 表达 | 额外开销 |
|---|---|---|
| 全有效（最常见） | 1 段 + 空位图 | 0 字节 |
| 大段空洞（7~12 点断了） | 多段，断处切开 | 断点处约 16 字节元数据 |
| 稀疏散点（1000 点缺 30） | 1 段 + 位图 | 1000 点共 125 字节 |

四条硬约束：
1. **整数也能缺失**（靠位图而非 `NaN`，`u8`/`i32` 一个字节不多占）
2. **`Unit` 原子性不动**（位图在系列层，`DataArray` 永不知「我里面有一格是空的」）
3. **缺失不进运算层（关键）**：进任何运算前必须先「解决」缺失，三选一
4. **绘图抬笔**：折线遇段边界或无效位即断开，属显示语义，归轴层

```cpp
series.compact();        // 物理剔除无效点
series.interpolate();    // 线性插值补全
series.to_float_nan();   // 升格浮点 + NaN，给需要 IEEE 语义的下游
```

解决完就是普通 `DataArray`，运算层完全不知有缺失——**「掩码怎么跟着加法传播」这个问题根本不存在**。这正是 NumPy `masked_array` 栽跟头的根源：它让 mask 随运算传播；本库让缺失在入口就被解决。

| 方案 | 区间空洞 | 稀疏散点 | 全有效 | 复杂度 |
|---|---|---|---|---|
| 纯分段 run-list | ✅ 极省 | ❌ 碎成 31 段 | 0 | 低 |
| 纯位图 | ⚠️ 仍 1bit/点 | ✅ | 空特例归零 | 中 |
| **段 + 段内位图** | ✅ | ✅ | 0 | 中 |
| Ingest 一次性决定 | ✅ | ✅ | 0 | 最低，但决策过早 |

最后一种把「显示决策」提前到导入时刻（同一份数据要画断线又画插值就得导两遍），故采用**段 + 段内位图**。

---

## 32. 时间类型 `现行`

> 底层只认整数，上层只认语义。**时间绝不进 `DataArray`**，缓冲区永远只存 `int64_t`；单位、纪元、格式化全由元数据与边界工具承担。守住了两件事：白名单不扩（仍 10 个原生标量）、模板不爆（不给「时间」开专属算子表）。

- 为什么 `time_point` 不能当元素类型：它是**仿射点**（两点相加无意义），而批量算子是逐元素对称的。`duration` 是向量、勉强能当标量，但同样要扩白名单，收益为零——内存里就是 `i64`。

**32.2 三件套**

```cpp
enum class TimeUnit : uint8_t { Seconds, Milliseconds, Microseconds, Nanoseconds };
struct Time      { int64_t v; TimeUnit u; };     // 边界与标签层
struct TimeRange { Time begin, end; };           // 轴层；end 含否由 span_half_open 明确
```

**32.3 单位换算：整数倍率，禁止 double 倍率**

```cpp
constexpr int64_t unit_scale_ns(TimeUnit);      // 1e9 / 1e6 / 1e3 / 1
constexpr const char* unit_suffix(TimeUnit);    // "s"/"ms"/"us"/"ns"
TimeUnit parse_unit(std::string_view);          // "ms" / "毫秒"
TimeUnit best_unit_for_range(int64_t span_ns);  // 按跨度自动选单位，防溢出
```

- **明确否决** `double scale_to_seconds = 0.001`：同一事实的第二份表示，`unit` 一改就漂；且 `0.001` 非精确二进制小数，累乘会偏。

**32.4 转换 API 四类（全部显式）**

**① 精确整数换算（可能溢出 → `expected`）**

```cpp
expected<int64_t> to_ns/to_us/to_ms/to_s(Time);
expected<Time>    cast_to(Time, TimeUnit);   // 向上精确；向下截断需 checked
```

**② 有损/浮点（只能相对，绝不绝对）**

```cpp
double seconds_rel(Time t, Time ref);   // (t.v-ref.v)*ns_to_sec：只转偏移
```

**绝对时间戳绝不转 `double`**：`i64` 纳秒约 1.6e18，`double` 尾数 53 位 → 精度只剩约 256 ns。要转只转「距参考点的偏移」，误差只落在跨度上。

**③ `chrono` 互转（双向、四单位、显式）**

```cpp
Time from_chrono(std::chrono::time_point<std::chrono::system_clock, std::chrono::nanoseconds>);
auto to_chrono(Time) -> std::chrono::time_point<std::chrono::system_clock, std::chrono::nanoseconds>;
Time from_duration(std::chrono::nanoseconds);
```

一律经 `duration_cast` 显式指定目标单位。**不禁止 `auto`**：`duration_cast` 本身是编译期整数换算，精度损失不来自它。

**④ 外部表示**

```cpp
Time from_unix_s / from_unix_ms (TimeUnit out, int64_t v);
Time from_f64_seconds(TimeUnit out, double sec, Time ref);  // 需 ref，防精度陷阱
Time from_struct_tm(const std::tm&, TimeUnit out);
expected<Time> parse_iso8601(std::string_view);
```

**32.5 溢出与范围**
- `2^63 ns ≈ 292 年`，自 1970 起约到 **公元 2262 年**；微秒可到约公元 29 万年；毫秒更大。
- **不做静默降级**：`to_*` / `checked_cast` 一律返 `expected`，越界返错误码。`best_unit_for_range()` 让跨度过大时自动选更粗单位。
- 文档明写：纳秒精度仅至 2262 年，超出用微秒或毫秒。

**32.6 格式化：自己实现，不依赖 `std::format`**

```cpp
std::string iso8601(Time);                        // 2026-12-07T15:30:00Z
std::string iso8601(Time, int frac_digits);       // 0..9 位
std::string format(Time, std::string_view pattern);  // YYYY MM DD HH MM SS fff Z
std::string label_for_span(Time begin, Time end, TimeUnit tick_unit);
```

- 用 **Hinnant `days_from_civil` / `civil_from_days`**：纯整数、无查表、覆盖公元前后的 proleptic Gregorian。
- 不用 `std::format`：模板实例化成本高、依赖 tzdb、libstdc++ 支持晚。
- `label_for_span` 按跨度选形态：跨年→只显示年；跨月→年月；跨日→月日；当天→时分；分钟级→时分秒。

**32.7 解析**

```cpp
expected<Time> parse_iso8601(std::string_view);        // 支持 Z 与 ±HH:MM
expected<Time> parse_iso8601_date(std::string_view);
expected<std::pair<int64_t,TimeUnit>> parse_quantity(std::string_view);  // "15ms" / "3s"
```

失败返错误码，**不返「1970 年」这类魔法值**。时区偏移解析时**立即折算 UTC**，之后全程只存 UTC。

**32.8 刻度生成（时间轴专用，不套数值刻度）**

```cpp
struct Tick { Time t; std::string label; };
std::vector<Tick> nice_ticks(Time begin, Time end, size_t max_ticks);
```

时间刻度用**人类习惯步长**，不是数值的 10^n：

| 跨度 | 步长候选 |
|---|---|
| < 1 分 | 1/2/5/10/15/30 s |
| < 1 时 | 1/2/5/10/15/30 min |
| < 1 日 | 1/2/3/6/12 h |
| < 1 月 | 1/2/7/14/28 d |
| < 1 年 | 1/2/3/6 月 |
| ≥ 1 年 | 1/2/5/10 年 |

这是时间轴与数值轴最本质的区别；拿 10^n 画时间轴会得到「3.7 天」「11.6 小时」。

**32.9 单调性与校验（版本号自动失效）**

```cpp
enum class Monotonic { Ascending, Descending, Constant, Unordered };
Monotonic    monotonic_of(const DataArray<int64_t>&);
expected<void> validate_time_axis(const DataArray<int64_t>&, const TimeAxis&);
```

**否决**「`is_sorted` + 手动 `invalidate_sorted()`」：用户忘调就拿过期缓存、画出次序错误的轴且不报错——本库最忌的静默错误。改为**版本号**：每个写入口 `++epoch`，`TimeAxis` 缓存记 `cached_epoch`，不一致就重扫。用户什么都不用记（与「写穿视图即作废旧指针」同一哲学）。

**32.10 明确不做**：tzdata / 夏令时 / 闰秒（只支持 UTC 与固定分钟偏移）｜ 非公历体系（农历、希伯来、佛历）｜ 本地化月名与数字格式 ｜ 完整 `std::chrono::time_zone` 集成。

**32.11 边界**

```
Ingest   字符串/时间戳 ──parse_iso8601/from_unix──▶ Time ──折算 UTC 单一单位──▶
Data     DataArray<int64_t>   ← 只认整数，不知道这是时间
轴层     ──携带 TimeAxis{unit, epoch}──▶ 减参考点 → 转 double 偏移 → nice_ticks → 标签
```

三句硬边界：`DataArray` 永远只存 `int64_t` 永不改类型 ｜ 浮点只出现在相对偏移，绝不处理绝对时间戳 ｜ 单位/纪元/格式化只在 `Time`/`TimeAxis`/轴层，绝不进缓冲区。

---

## 33. Ingest → Data 的接缝 `现行`

**33.1 三层职责**

```
IO 层 L01    流、字节块、滑窗、分块读、缓冲池、解码；适配内存/文件/Socket
             不关心字节拼起来是表还是一首诗
Ingest L02   CSV/JSON 词法状态机、跨 chunk 引号与换行、类型推断、攒行 → RawTable
             「长度」在此被锚定
Data 层 L04  只接定长：reserve(n) → set(i,v) / 整块拷
             不 I/O、不解析、不推断、不扩容
```

**核心质变链**：未知（流）→ 已知（表）→ 强类型连续（数组）。
增长策略属 IO/Ingest，**不属 Data 层**。**Data 层不提供 `push_back`**（动态增长与「向量化要求内存绝对连续」直接冲突）；`reserve(count)` 一次到位，然后 `set(i,v)` 或整块 `memcpy`。

**33.2 契约**

| 项 | 约定 |
|---|---|
| 元素类型 | 由 Ingest 声明或推断，Data 层**不猜** |
| 长度 | ＝RawTable 行数，永远已知 |
| 分配 | `reserve(n)` 一次，零重分配 |
| 填充 | `set(i,v)` 或整块拷 |
| 零拷贝 | 该列本身已是数值列（JSON number/二进制列）→ `own(Take)` 直接接管，不再解析 |
| 空/坏格 | 严格模式报错；容错产出「等长数组 + 无效位」 |

**33.3 严格 vs 容错（关键：容错不跳行）**

```cpp
expected<DataArray<T>> column_as(const RawTable&, size_t col);              // 严格（默认）

struct ColumnResult {
    DataArray<T> values;           // 与源行**等长**，坏格留占位
    Bitset       valid;            // 坏格为 0
    std::vector<size_t> bad_rows;  // 便于排查
};
expected<ColumnResult> column_as(const RawTable&, size_t col, Lenient);     // 容错（显式）
```

**否决「跳过坏行」**：会让「数据行」与「源文件行」不再一一对应，错位静默存在，后续每处引用都对不上，是最典型的埋雷。正确做法是**等长数组 + 无效位**：行号天然对齐、无需映射表、正好复用 §31.7 的同一套结构、要丢时再 `compact()`、画断线直接交渲染层抬笔。

**33.4 严格模式的错误信息**

```cpp
struct ColumnParseError {
    size_t row;              // 首个坏行
    size_t col;
    std::string excerpt;     // 原文片段，截断 40 字符防日志爆炸
    ErrorCode code;          // NotANumber / OutOfRange / Empty / EncodingError
};
```

一行定位 + 一句原因 + 一段原文，才叫可行动的错误。不做「已解析 N 行」这类无用计数。

**33.5 边界情形**

| 情形 | 严格 | 容错 |
|---|---|---|
| 单坏格 | 整列失败 | 该格无效位 0，其余正常 |
| **整列全坏** | 失败 | **仍报错**（全坏＝列选错或类型声明错，不是脏数据） |
| 列不存在/越界 | 失败 | 失败（无对应行号） |
| 空表（0 行） | 返零大小数组（合法） | 同左 |
| 数字越界 | `OutOfRange` | 该格无效位 0 |

---

## 34. 与 Math 层线性代数对接 `现行`

**34.1 完整 N 维 stride 元组**

```cpp
template<typename T, size_t MaxRank = 8>
struct NDView {
    T*        ptr;
    uint8_t   rank;
    size_t    ext[MaxRank];        // 各维长度
    ptrdiff_t stride[MaxRank];     // 各维步长，**元素为单位**
    const T& at(std::array<size_t,MaxRank>) const;   // offset = Σ idx[d]*stride[d]
    bool is_contiguous() const;                      // 行主序紧排
};
```

- **stride 以元素为单位**：`T` 已知，算字节只乘 `sizeof(T)`；索引零乘法、可折叠。
- **`MaxRank`=8**：不堆分配、保 POD、可跨动态库；超限编译期或运行期报错，绝不悄悄截断。
- stride 0＝该维广播（同 §22.5）；ext 0＝空数组（同 **§24.4**）。
- 转置＝交换两维的 ext 与 stride，不搬数据。

**34.2 两套 view 分工（绝不混用）**

| | 渲染层 `ArrayView` | Math 层 `NDView<T>` |
|---|---|---|
| 类型 | 类型擦除（运行期 `ScalarCode`） | 模板（编译期 `T`） |
| 维度 | 2D | N 维（rank ≤ 8） |
| stride 单位 | **字节** | **元素** |
| 理由 | 跨动态库、接脚本，必须运行期 | 极致性能，必须模板内联 |

**统一规则：有类型 → 元素单位；无类型 → 字节单位。** 两套 view 的单位写在头文件顶部。Math 层不做类型擦除：擦除层的索引无法内联/向量化，而 `gemm` 全靠这个。

**34.3 矩阵乘对接**

```cpp
bool is_row_major_contiguous() / is_col_major_contiguous() const;
NDView<T> as_row_major() const;   // 不连续则返新数组的视图（显式成本）
size_t    alignment() const;      // 供 Math 层选 SIMD 路径
```

- **ABI 边界只走 `NDView`**，不把 `DataArray` 传进 Math 层。
- 别名检查复用 §24.7：C 与 A/B 区间重叠即报错，不做元素级检测。
- 不连续时由调用方显式 `as_row_major()`；Math 层不隐式拷贝。

**34.4 张量收缩**：收缩前用 stride 元组做逻辑重排（换 ext/stride 顺序），零搬运；收缩拆成「batch 维」与「内积维」交 `gemm`；多轴归约与收缩共用同一套轴原语（`permute`/`reshape`/`collapse`）。

**34.5 边界三条**：Math 层**不认缺失**（进运算前先 `compact()`/`interpolate()`，§31.7）｜ **不认单位与时间**（`i64` 就是数，§32）｜ **不做 I/O、解析、类型推断**（只吃 `NDView<T>`）。

---

## 35. 一致性复查记录 `备查`（2026-12-07）

| # | 位置 | 矛盾内容 | 处理 |
|---|---|---|---|
| 1 | §7 | 标题「已作废、四工具都不提供」vs §7.1「全部保留」 | 保留四工具，删横幅 |
| 2 | §3.4 vs §21.1 | 白名单三项 vs 十种 | §3.4 改为指向 §21.1 |
| 3 | §15 vs §23.6/30.4 | 「不标准就规范化拷贝」vs「零隐式拷贝」 | 重写 §15 |
| 4 | §24.1 vs §30.5 | `is_contiguous_v<View>` 编译期分派 vs 连续性不入类型 | §24.1 改两种迭代器 + 入口运行期判 |
| 5 | §13.4 vs §31 | 「掩码已否决」无出口 vs 系列层方案 | §13.4 指向 §31 |

**四处过时**：§4.2 通分表 → 注明由 §18 取代 ｜ §5 `saturate_cast` 早期描述 → §5 归并、指向 §20 ｜ §11 九条空待办 → 改闭环清单 ｜ §23 后残留的 `v2.1` 版本行 → 删除。

**命名统一**：`Mask::NaN` → `InvalidKind::NaN`（原 `Mask` 与 §31 `Bitset` 中文都叫「掩码」）。**`CheckedFull` 确认保留原名**（对照 `Checked`＝遇首个即返 / `CheckedFull`＝跑完再报）。

**§35.5 曾列的清单外话题，全部已收口**：HarfBuzz 字形形状→§37.10 ｜ `CellBuffer`→§37.2（`DataArray<Cell>` 就是它）｜ 4D 投影→§37.11（非 Data 层职责）｜ `RawTable` 内部→§36。

---

## 36. `RawTable` 接口审查要点 `备查`

**确认正确**：按行追加、内部转置成列式（CSV 天然按行给，逼调用方逐列喂等于强迫他先缓冲一遍）｜ `rows_` 与每列长度相等是核心不变量 ｜ `aligned()` 公开诊断入口。

**七条问题（可当同类容器的通用检查表）**

| # | 问题 | 性质 |
|---|---|---|
| 1 | `std::vector<RawColumn>& columns()` 交出可变句柄，外部可破坏 `rows_==列长` 且无入口修复 | 必改 |
| 2 | `rows_` 与列长是两份真相，可能分叉 | 必改：只留一份，`rows()` 由列长推出 |
| 3 | `[[nodiscard]] bool` 只说失败不说原因 | 必改：`expected<void,E>` |
| 4 | `set_columns` 返 `void`，表非空时无法拒绝 | 必改 |
| 5 | `initializer_list` 重载允许 `{"a", std::to_string(n)}` 悬垂 `string_view`，能编译、结果随机 | 必改：删掉或只留 `span` 版 |
| 6 | 注释称「只用标准库」，实际 include 两个 termchart 头 | 必改 |
| 7 | 逐格 `std::string` → 100 万行 × 20 列 = 2000 万次小分配 | 结构级：改「连续 arena + (offset,len,valid)」 |

**两条全库通用规则**：① **不变量由类维护，就绝不可交出破坏不变量的可写句柄**（呼应 §22.1、§23.5）② **同一文件内「没有/找不到」只允许一种表示法**（不能 `column()` 用 `nullptr`、`column_index()` 用 `-1`）。

**与 Data 层同源**：arena + (offset,len) 与 `DataArray` 的 `offset+stride` 是同一思想——**描述与数据分离，数据连续、下标靠算**。

---

## 37. 全库通用 Data 层 `现行`

**37.1 声明**：只要有了 Data 层，整个库所有批量数据都跑在它上面，**不存在第二套缓冲区**。不是「Data 层服务图表」，而是「Data 层是全库内存基元」：数值、像素、终端 cell、字形位置、矩阵、原始表列，全是 `DataArray<T>` 的实例。

**37.2 为什么可行**：`DataArray<T>` 对 `T` 的要求从来不是「必须 `Unit`」，而是「任意 trivially copyable」——

| 类别 | `T` | 享受 |
|---|---|---|
| **可算数据** | `Unit<N,S>` | 容器 + 视图 + 全套批量算子 + 归约 |
| **不可算数据** | 任意 POD struct（`Cell`/`Glyph`/`Vertex`） | 只有容器、视图、索引、迭代 |

同一份容器，两种用途。**不需要为 cell 另写 `CellBuffer` 类——`DataArray<Cell>` 就是它。**

**37.3 元素契约（进 Data 层的唯一门槛，缺一即编译期拒绝）**
1. **trivially copyable**（可 memcpy、可整块视图化）
2. **无填充**（`sizeof(T)` ＝各成员之和，`static_assert` 卡死）
3. **定宽**（不含变长成员：不能有 `std::string`/`vector`/任何堆引用）
4. **平凡析构**

这条把「某类型能不能进 Data 层」变成**可判定问题**。过不了的（`std::string` 网格、多态节点树）必须在更上层自己管，不许硬塞。

**37.4 算子按 concept 分层**（否则全库被算术绑架）

```cpp
template<typename T> concept ArithmeticElement = /* Scalar，或 Unit<N,Scalar> */;
template<ArithmeticElement T> DataArray<...> operator+(const DataArray<T>&, const DataArray<T>&);
```

- `Cell` 不满足 → `operator+` **根本不会被实例化**，也不在重载决议里干扰。
- 全库共用一份容器代码，算子按 `T` 能力自动裁剪（§29「concept 管门」的实际收益）。配套 trait：`serializable_v<T>` / `hashable_v<T>` / `arithmetic_v<T>` 同样裁剪。

**37.5 依赖方向铁律**

```
L04 Data 层  ←── 被所有上层依赖，且永不 include 上层任何头
   ▲ 单向
L05 / L11 / L18 / Math / Ingest ──→ 只 include Data 层
```

全库通用化后 Data 层成了最底层；一旦它认识 `Cell`、字形、时间，依赖成环，编译期与概念全塌。**§10、§31、§32、§34 那些「Data 层不认识 X」的边界不是变松，而是变得不可协商。**

**37.6 各层用什么 `T`**

| 用途 | `T` | 算子 |
|---|---|---|
| 采样/波形/单值 | `Unit<1,f64>` | ✅ |
| 坐标/点 | `Unit<2,f64>` | ✅ |
| RGB / RGBA | `Unit<3,u8>` / `Unit<4,u8>` | ✅ |
| 矩阵/张量 | `Unit<1,f64>` + `NDView` | ✅ |
| 终端 cell | `struct Cell`（4×`u32`，见 §37.8.1） | ❌ |
| 字形位置/尺寸 | `Unit<2,f32>` 或 `Unit<4,f32>` | ✅ |
| 顶点（GUI） | `Unit<2,f32>` 位置、`Unit<2,f32>` UV，分数组 | ✅ |

`Cell` 不是 `Unit`，因为分量类型不同（`char32_t` + 两色 + 属性位）；硬塞进 `Unit<4,u32>` 会浪费 3 倍空间并丢掉类型含义——这正是「`T` 不必是 `Unit`」存在的理由。

**37.7 副作用：全库统一 row-major**。终端 cell 网格 `(rows,cols)` ↔ 图像 `(h,w)` ↔ 矩阵 `(m,n)` 是同一件事；转置/切片/广播语义各层一致；跨层传递只需一个 view。

**37.8 AoS 与 SoA：默认 AoS，显式拆 SoA**

```cpp
DataArray<Cell>                     // AoS：一个元素＝一个 Cell
DataArray<char32_t> chars; DataArray<Color> fg, bg; DataArray<u8> attr;  // SoA：一字段一块，形状共享
```

**判据一句话：整格一起用 → AoS；只碰一个字段且要连续 → 显式拆 SoA。**

- `Unit<3,u8>` 的 R 通道本来就等于一个**步长 3 的 `u8` 视图**，零拷贝就能「当 SoA 读」；既如此，就不该把「拆四块」当默认（那让每个消费方都要处理「四块怎么保持形状一致」）。
- 只在**热路径上单字段运算被跨步明显拖慢**时才显式拆，成本写在调用处（同 §30.4）。

**37.8.1 连带修正：`Cell` 必须重排以满足无填充契约**

```cpp
struct Cell { char32_t ch; Color fg, bg; uint8_t attr; };  // 4+4+4+1=13 → 对齐补到 16，夹 3 字节填充
```

13 字节会被补到 16，违反 §37.3 第 2 条。必须显式排成 **4 × `u32`**：

```cpp
struct Cell { uint32_t ch; uint32_t fg; uint32_t bg; uint32_t attr; };
static_assert(sizeof(Cell) == 16);
```

- 与 `Unit<4,u32>` 字节布局一致，可**显式**转换（提供转换函数，**不做 reinterpret**，遵守 §16「同 sizeof ≠ 可互释」）。
- 于是终端整屏＝`DataArray<Cell>`，一次 `memcpy` 就能整屏翻页、比较、序列化。

**37.9 与光栅化层的边界（该层已存在）**：数值→`Cell` 的映射、重采样、折线抬笔、断线处理**全归光栅化层**；Data 层只交 `ConstArrayView`/`NDView<T>` 加两个采样原语（`sample_nearest`/`sample_linear`）；光栅化层吃 view、吐 `DataArray<Cell>`。**Data 层永不认识 `Cell`、永不认识「格」**——它只知道「一块连续内存 + 六个描述量」。

**37.10 元素形状由使用者决定**：`T` 长什么样是**调用方定的，Data 层不投票**。HarfBuzz 字形位置用一组 `Unit<2,f32>`、打包成 `Unit<4,f32>`、或一个大 POD 结构——**都合法**。唯一硬约束来自「想算」：元素要是 `Unit` 才能整段过矩阵乘做批量仿射。判据：**容器管布局与搬运，使用者管语义与形状**；库一旦为某业务规定元素形状，就退化成业务库。

**37.11 清单外话题收口**

| 话题 | 结论 | 归属 |
|---|---|---|
| 光栅化：数值→`Cell` | 该层早已存在，边界固定 | 非 Data 层 |
| HarfBuzz 字形位置形状 | 由使用者决定，库只接 trivially copyable `T` | 非 Data 层 |
| 4D 投影/旋转走哪条链 | 与 Data 层无关：边界止于「`(N,4)` 连续内存 + 说得清的 shape/stride」 | 非 Data 层 |

---

## 38. v5.0 精简终审记录（2026-12-08）

**材料处理**：论证压成一句判据（每条决策保留可重推的理由）；§5/§9/§11 归并为「结论 + 指路」；§35/§36 压成表。**所有命名、数值、签名、错误码、拒绝项、硬约束一条未删。**

**修掉的 12 处硬伤**

| # | 位置 | 问题 | 处理 |
|---|---|---|---|
| 1 | 目录 | 只列到第 35 章，缺 36/37 | 补齐 |
| 2 | §37.8.1 之后 | **整段 AoS/SoA 重复贴了两遍**（残留残块） | 删除重复 |
| 3 | §12.4 vs §15/23.6 | 「不标准来源走 copy 规范化」＝隐式拷贝 | 改为显式 `own(src, Copy)` |
| 4 | §34.1 | 「与第 17 章零大小数组一致」→ 应为 §24.4 | 改引用 |
| 5 | §34.5 | 「第 28 项」→ 应为 §31.7 | 改引用 |
| 6 | §24.1 / §30.2 | 「第 14 章那套 stride 迭代器」→ 自引应为 §24.1 | 改引用 |
| 7 | §18.1 / §19.3 | `Wrap`/`Promote`/`Checked` 定义出现两次 | 定义收在 §18.1，§19 只引用 |
| 8 | §3.1 | `f` 前缀标为「float」，与 `f64=double` 字面冲突 | 改为「浮点」 |
| 9 | §32.5 | 括号内两个数字并排，易读成矛盾 | 改写为「292 年，自 1970 起约到 2262 年」 |
| 10 | §35.5 | 四条清单外话题未标收口状态 | 逐条标注去处 |
| 11 | §31.7 前 | 多余 `---` 打断章内层级 | 删除 |
| 12 | §37.6 | 顶点一行括号说明重复 | 清理为「位置、UV 分数组」 |

**结论**：31 项清单 + 3 项衍生话题全部收口，无未闭环设计题。本文档仍为**阶段性快照**，代码以本文件为准。

---

*文档版本：v5.0（2026-12-08）— 精简重排版，与 v4.7 信息等价。前版备份 `.bak_v47.md`；v3.2 备份 `.bak_v32.md`。*

> （注：部分内容由豆包 AI 生成）