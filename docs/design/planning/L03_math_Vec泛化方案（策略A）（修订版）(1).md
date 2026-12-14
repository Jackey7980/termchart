# L03_math Vec 泛化方案（策略 A）（修订版）

> 本方案对应《L03_math 数学库层结构文档（修订版）》5.2「隐患二：数学库的类型缺失」，为 `vec` / `matrix` / `geom` 的标量类型泛化给出落地选择。采用策略 A：单一模板 `Unit<Dim, Scalar>` + 主力组合 `extern template` 预实例化。
>
> **命名约定（本轮修订）**：模板主体正式命名为 `Unit<Dim, Scalar>`。图形领域习惯用 `Vec`，因此对外保留 `Vec` 作为 `Unit` 的别名（`using Vec = Unit`），图形代码照常写 `Vec<2, float>`，二者是同一类型。
>
> **修订说明**：本版在原文基础上补入三个落地暗坑的修正（详见第 9 节）：
> 1. **暗坑一**：`v.x` / `v.y` 命名成员访问——用偏特化 + 匿名 union 落地，`Dim=2` 不多占 `z`、`w` 内存；
> 2. **暗坑二**：构造函数与算术运算符——默认构造零初始化、带参构造、向量加减与数乘严格区分、点乘独立成 `dot()`、头文件函数全部 `constexpr` / `inline` 防重复定义；
> 3. **暗坑三**：跨平台 ABI 兼容性——`extern template` 压进 `.cpp` 后跨编译器二进制布局可能不一致，源码分发无碍，发二进制包需改 header-only 或显式 `alignas`。
>
> 原文内容全量保留；修正点就地更新，三个暗坑在第 9 节集中展开。

---

## 1. 核心思想

只用单一模板 `Unit<Dim, Scalar>`，不额外定义 `Vec2f`、`Vec3d` 这类 `using` 别名，减少多余概念；对外统一函数名，编译期确定维度与浮点类型，没有运行时分支；用 `extern template` 给高频主力组合做预实例化加速，不禁止用户使用其他组合，冷门组合交给编译器隐式实例化，由用户自行承担编译开销。

> **命名约定**：模板主体叫 `Unit<Dim, Scalar>`。图形领域沿用 `Vec` 叫法，通过别名 `using Vec = Unit;` 保留，图形代码写 `Vec<2, float>` 与写 `Unit<2, float>` 是同一类型（见第 2 节）。

---

## 2. Unit 结构体定义

原文简版骨架（仅数组 + 下标访问）：

```cpp
template<size_t Dim, typename Scalar>
struct Unit {
    Scalar data[Dim];

    Scalar& operator[](size_t i) { return data[i]; }
    const Scalar& operator[](size_t i) const { return data[i]; }
};
```

- 不强制静态断言锁死维度、标量类型（策略 A：开放）；
- 用户直接写 `Unit<2, float>`、`Unit<3, double>`，不需要别名。

**图形领域别名**：图形学习惯叫 `Vec`，因此在头文件里给一个别名，图形代码继续用 `Vec`：

```cpp
template<size_t Dim, typename Scalar>
using Vec = Unit<Dim, Scalar>;   // 图形领域用 Vec，即 Unit 的别名
```

> **修订（暗坑一、暗坑二落地）**：简版骨架只是最小示意。实际敲代码时，结构体必须补全构造函数、零初始化、算术运算符与命名成员访问，且头文件内函数全部 `constexpr` / `inline`。完整骨架见第 9.1、9.2 节。简版骨架保留在此，仅作方案最初的概念示意，不作为最终代码。

---

## 3. 通用数学函数示例（distance）

只写一份模板实现，一份代码适配全部合法维度 + 标量：

```cpp
template<size_t Dim, typename Scalar>
Scalar distance(const Unit<Dim, Scalar>& a, const Unit<Dim, Scalar>& b)
{
    Scalar sum{};
    for (size_t i = 0; i < Dim; ++i)
    {
        Scalar delta = a[i] - b[i];
        sum += delta * delta;
    }
    return std::sqrt(sum);
}
```

调用统一名字 `distance(a, b)`，编译器自动匹配类型。

---

## 4. 头文件：extern template 声明（主力 4 组）

告诉其他翻译单元：这 4 个实例不要自己生成，去链接外部已经建好的版本：

```cpp
extern template struct Unit<2, float>;
extern template struct Unit<2, double>;
extern template struct Unit<3, float>;
extern template struct Unit<3, double>;

extern template float distance<2, float>(const Unit<2, float>&, const Unit<2, float>&);
extern template double distance<2, double>(const Unit<2, double>&, const Unit<2, double>&);
extern template float distance<3, float>(const Unit<3, float>&, const Unit<3, float>&);
extern template double distance<3, double>(const Unit<3, double>&, const Unit<3, double>&);
```

---

## 5. 源文件：集中显式实例化

在 `.cpp` 里一次性生成这 4 组，作为库预编译好的版本，优化编译速度：

```cpp
template struct Unit<2, float>;
template struct Unit<2, double>;
template struct Unit<3, float>;
template struct Unit<3, double>;

template float distance<2, float>(const Unit<2, float>&, const Unit<2, float>&);
template double distance<2, double>(const Unit<2, double>&, const Unit<2, double>&);
template float distance<3, float>(const Unit<3, float>&, const Unit<3, float>&);
template double distance<3, double>(const Unit<3, double>&, const Unit<3, double>&);
```

---

## 6. 行为规则（策略 A 重点）

1. **4 个主推组合**：`Unit<2, float>`、`Unit<2, double>`、`Unit<3, float>`、`Unit<3, double>`：走预实例化，编译快，是库优先测试、保障的路径。
2. **其他组合**（`Unit<4, float>`、`Unit<2, long double>` 等）：没有 `extern template` 声明，C++ 变回普通隐式实例化，照常可以编译运行；代价是触发模板实例化，编译时间可能变长，文档提前告知用户这个取舍。
3. 全程没有运行时判断、没有多层转发、没有一堆独立结构体、没有后缀函数表，架构扁平。
4. 后续新增别的几何函数（`lerp`、`dot`、`cross` 等），沿用这套一模一样的模式：单模板函数 + 主力几组 `extern` 声明 + `.cpp` 集中实例化。
5. **（修订新增）运算符归属**：向量加减、数乘、点乘的写法与防重复定义规则见第 9.2 节；新增几何函数时同样遵守。
6. **（命名修订）**：模板主体为 `Unit`；图形领域通过 `using Vec = Unit;` 别名继续使用 `Vec`，别名不参与实例化、不产生新类型。

---

## 7. 配套文档说明文案（可直接写进 README）

Termchart 的向量采用 `Unit<Dim, Scalar>`，不提供按维度/类型堆叠的别名封装。库预先实例化 `Unit<2, float>`、`Unit<2, double>`、`Unit<3, float>`、`Unit<3, double>` 以加快编译。其余维度或标量类型可以正常使用，但会触发即时模板实例化，可能增加编译耗时。图形领域可通过别名 `using Vec = Unit;` 继续使用 `Vec<Dim, Scalar>` 写法。

---

## 8. 与 L03 修订版的对应关系

| 修订版条目 | 本方案落点 |
| --- | --- |
| 5.2 隐患二：`vec` / `matrix` / `geom` 若全部写死 `float`，未来需要 `double`（高精度统计）或 `int`（网格索引计算）时就得全部重写；原标注「待定，等待补充方案」 | 本方案以策略 A 给出 `Unit<Dim, Scalar>` 开放模板 + 主力 4 组 `extern template` 预实例化，解决标量类型写死问题 |
| 3.3 `vec/`：`vec2.hpp` / `vec3.hpp` / `vec4.hpp` 分文件 | 策略 A 不按维度拆独立结构体，改为单一 `Unit<Dim, Scalar>` 模板；图形领域以 `Vec` 别名引用；原 `vec2/3/4.hpp` 的分文件组织需按本方案重估（待后续材料确认） |
| 6. 落地黄金法则：纯头文件 + `inline`，仅查表/缓存类保留 `.cpp` | 本方案的主力 4 组显式实例化落在 `.cpp`，属于「需要预实例化加速的少数 `.cpp`」，与该法则不冲突 |

---

## 9. 落地暗坑修正（修订新增）

本节集中记录敲代码前必须避开的三个 C++ 底层暗坑，以及本方案对应的修正做法。

### 9.1 暗坑一：`v.x` 和 `v.y` 怎么访问？

方案最初只写了 `Scalar data[Dim]` 和 `operator[]`，但图形学和数学库的习惯写法是 `v.x`、`v.y`，甚至 `v.rgb`。

**禁止用宏**。C++20 用匿名 union 优雅实现。朴素写法如下：

```cpp
template<size_t Dim, typename Scalar>
struct Unit {
    union {
        Scalar data[Dim];
        struct { Scalar x, y, z, w; }; // 方便图形学直接访问
    };
    // ...
};
```

**注意**：如果 `Dim=2`，多出来的 `z`、`w` 会占用额外内存。所以更严谨的做法是用模板偏特化：主模板只保留 `data[Dim]` 数组；`Unit<2, Scalar>` 偏特化只提供 `x, y`；`Unit<3, Scalar>` 偏特化只提供 `x, y, z`。命名成员与数组通过匿名 union 共用内存，不额外占内存。

落地骨架（与代码一致）：

```cpp
// 主模板：Dim 任意，只有 data[Dim] + operator[]，不提供命名成员
template <std::size_t Dim, typename Scalar>
struct alignas(alignof(Scalar) * (Dim < 4 ? Dim : 4)) Unit {
    Scalar data[Dim]{};  // {} 零初始化
    constexpr Scalar& operator[](std::size_t i) noexcept { return data[i]; }
    constexpr const Scalar& operator[](std::size_t i) const noexcept { return data[i]; }
    // ...算术运算符见 9.2...
};

// 偏特化：Dim=2，x、y 与 data[0]/data[1] 共用内存，不多占 z、w
template <typename Scalar>
struct alignas(alignof(Scalar) * 2) Unit<2, Scalar> {
    union {
        Scalar data[2]{};
        struct { Scalar x, y; };
    };
    constexpr Scalar& operator[](std::size_t i) noexcept { return data[i]; }
    constexpr const Scalar& operator[](std::size_t i) const noexcept { return data[i]; }
};

// 偏特化：Dim=3，x、y、z
template <typename Scalar>
struct alignas(alignof(Scalar) * 4) Unit<3, Scalar> {
    union {
        Scalar data[3]{};
        struct { Scalar x, y, z; };
    };
    constexpr Scalar& operator[](std::size_t i) noexcept { return data[i]; }
    constexpr const Scalar& operator[](std::size_t i) const noexcept { return data[i]; }
};

// 图形领域别名：Vec 即 Unit
template <std::size_t Dim, typename Scalar>
using Vec = Unit<Dim, Scalar>;
```

第一版也可以先用数组访问，以后再加偏特化命名成员；但一旦要提供 `x/y/z`，优先走偏特化，不要在主模板里塞 `x,y,z,w` 导致低维向量多占内存。

### 9.2 暗坑二：算术运算符和构造函数

方案最初只写了 `operator[]`，实际写代码时必须配齐：

- **默认构造必须零初始化**，否则会有随机垃圾数据：`Scalar data[Dim]{};` 或 `constexpr Unit() = default;` 配合成员零初始化。
- **带参数的构造函数**：支持 `Unit(1.0f, 2.0f)` 这类写法。
- **`operator+`、`operator-`**：向量 ± 向量，逐元素运算。
- **`operator*`**：数乘（向量 × 标量）；**点乘必须与数乘严格区分**，点乘返回标量，独立成成员函数 `dot()`，不要也用 `operator*` 表达。
- **头文件里写这些函数，一定要全部加 `inline` 或 `constexpr`**，否则链接器报 multiple definition。

落地骨架：

```cpp
// 默认构造：零初始化
constexpr Unit() = default;

// 带参构造：Unit(1.0f, 2.0f)
template <typename... Args,
          typename = std::enable_if_t<sizeof...(Args) == Dim>>
constexpr Unit(Args... args) : data{static_cast<Scalar>(args)...} {}

// 向量 + 向量 / 向量 - 向量（逐元素）
constexpr Unit operator+(const Unit& rhs) const { /* 逐元素相加 */ }
constexpr Unit operator-(const Unit& rhs) const { /* 逐元素相减 */ }

// 数乘（向量 * 标量），与点乘区分
constexpr Unit operator*(Scalar s) const { /* 逐元素乘标量 */ }
constexpr Unit operator/(Scalar s) const { /* 逐元素除标量 */ }

// 复合赋值
constexpr Unit& operator+=(const Unit& rhs);
constexpr Unit& operator-=(const Unit& rhs);
constexpr Unit& operator*=(Scalar s);

// 点乘：返回标量，独立成 dot()，不用 operator*
constexpr Scalar dot(const Unit& rhs) const {
    Scalar acc{0};
    for (std::size_t i = 0; i < Dim; ++i) acc += data[i] * rhs.data[i];
    return acc;
}
```

配套的 `length()`（`std::sqrt(dot(*this))`）、`normalized()`（零向量保护：长度为 0 时返回零向量）、`cross()`（仅 `Dim=3` 偏特化提供）按同一风格补齐。

### 9.3 暗坑三：跨平台 ABI 兼容性（如果要出动态库）

用 `extern template` 把实例化压到了 `.cpp` 里。这意味着：

- **自己玩、源码分发**：没问题，编译器各自处理，不存在跨二进制 ABI 问题。
- **未来跨平台发二进制包**：如果在 Windows 用 MSVC 编译出 `.dll`，再在 Linux 用 GCC 编译调用，虽然代码一样，但底层结构体的内存对齐（内存 Padding）可能不同，导致二进制不兼容。

**建议**：

1. 自己玩或源码分发：维持现状，`extern template` 预实例化照用。
2. 未来要跨平台发二进制包：这层 `Unit` 最好全部改成 header-only（纯头文件），不要 `.cpp`；或者强加 `alignas` 保证内存布局一致。
3. 当前落地版已对主模板与各偏特化显式 `alignas`，为将来跨平台二进制分发预留一致性：

```cpp
template <std::size_t Dim, typename Scalar>
struct alignas(alignof(Scalar) * (Dim < 4 ? Dim : 4)) Unit { /* ... */ };
template <typename Scalar>
struct alignas(alignof(Scalar) * 2) Unit<2, Scalar> { /* ... */ };
template <typename Scalar>
struct alignas(alignof(Scalar) * 4) Unit<3, Scalar> { /* ... */ };
```

---

## 10. 待定项

- ~~后续可加可选的 `.x` `.y` `.z` 成员访问，同样保持这套架构不变（材料原文，未落地）。~~ **已落地**：见 9.1，偏特化 + 匿名 union，`Dim=2` 不多占 `z`、`w`。
- `matrix/`、`geom/` 是否沿用同一套 `Dim / Scalar` 模板 + `extern template` 模式，待补充材料。
- 原 `vec2.hpp / vec3.hpp / vec4.hpp` 分文件组织与单一模板的取舍，待后续确认。
- **（修订新增）** 若未来进入跨平台二进制分发阶段，`Unit` 是否切回 header-only，或继续依赖显式 `alignas` 固定布局，待分发需求出现时再定（见 9.3）。
- **（命名修订）** `Vec` 别名的作用域（是否只在图形子命名空间暴露）、以及 `matrix/`、`geom/` 是否也提供同义别名，待后续确认。

---

## 附：代码落地与本方案的偏差记录（待架构确认）

以下为当前代码落地版与本方案原文的两处差异，记录在案，不擅自改动原文决策，待架构确认：

1. **便利别名**：原文第 1 节明确「不额外定义 `Vec2f`、`Vec3d` 这类 `using` 别名」，当前 `vec.hpp` 额外提供了 `Vec2f / Vec2d / Vec3f / Vec3d` 别名。是否保留别名，待确认。（注：本轮已确定模板主体改名 `Unit`、图形领域以 `using Vec = Unit;` 别名保留 `Vec` 叫法；按维度/类型堆叠的 `Vec2f` 等短别名是否另留，仍待确认。）
2. **distance 函数**：本方案第 3、4、5 节给出了 `distance` 的模板实现与 `extern template` 声明/实例化，当前代码落地版尚未实现 `distance`，先落了 `dot` / `length` / `normalized` / `cross`；后续按第 6 节规则补齐时，沿用同一套单模板 + `extern template` 模式。

> （注：部分内容由豆包 AI 生成）

> （注：部分内容由豆包 AI 生成）