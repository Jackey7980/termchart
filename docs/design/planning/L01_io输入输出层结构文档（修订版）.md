# L01_io 输入输出层结构文档（修订版）

> 本版基于评审意见（3 条架构冲突 + 3 条落地贴士）对初版做修订。修订范围仅限被点名的部分，其余结构、注释、防雷标记、联动约定全部沿用初版，不做删减。

## 1. 层定位

L01_io 是最底层的**字节与词法层**：

- 输出内容为 token / 原始单元格文本，**专供 L02_ingest 消费**。
- 不解析表结构、不构建对象树、不做数值运算，只负责把字节安全地变成文本与 token。
- **编译标准定死 C++20，零第三方依赖**（修订说明：不得使用 C++23 的 `std::expected`）。

## 2. 链路位置

```text
stream（字节 Chunk） → csv_lexer / json_lexer（词法状态机，自己处理换行）→ L02_ingest → L04_data::frame → DataArray → L03_math
```

修订后的关键点：**CSV 不再经过 `line_reader` 按行切分**，`line_reader` 只在无引号语义的纯行文本场景使用（详见第 4 节、5.1 小节）。

## 3. 三条修订一览

| # | 冲突 | 原设计 | 修订后 |
| --- | --- | --- | --- |
| 1 | `line_reader` 与 `csv_lexer` 换行打架 | `line_reader` 按 `\n` / `\r\n` 切行，喂给 `csv_lexer` | CSV 禁止走按行切分；`csv_lexer` 直接吃 stream 吐出的 Chunk，换行由词法状态机自己处理；`line_reader` 用途收窄 |
| 2 | `std::expected` 与 C++20 版本撕裂 | `io_error.hpp` 建议用 `std::expected<T, IOError>`（C++23） | 手写极简 `Result<T, E>`（或 `std::variant` 包一层），作为**整个 22 层 DAG 全局唯一**的错误返回类型 |
| 3 | mmap 与 buffer_pool 相互重复 | 既设计 mmap 零拷贝，又设计 buffer_pool 分配数据块 | mmap 模式直接返回指向映射区的 `std::span<const char>`，不经 pool；pool 只服务流式网络读取、内存流、非 mmap 兜底模式 |

---

## 4. 目录树（修订后）

```text
L01_io/
├── io.hpp                       # 【总对外入口】统一头文件，使用者只需要 include 这个，导出全部公开 API
│                                # 【联动约定】本层为底层字节与词法层，输出 token / 原始单元格文本，专供 L02_ingest 消费
│                                # ⚠️【架构防雷】L01_io 只依赖 C++ 标准库，不依赖 L02_ingest、L03_math、L04_data
│                                # 【修订·冲突 2】全层返回统一 Result<T, E>，禁止出现第二种错误类型
│
├── stream/
│   ├── stream_base.hpp          # 流抽象基础契约：统一读、分块、判断 EOF，不写虚函数重载惩罚，优先用概念约束
│   │                            # ⚠️【架构防雷】如果用 CRTP (奇异递归模板) 或 concept 组合，返回的数据块（Chunk）建议用 std::string_view 或 std::span<const std::byte>。必须死守生命周期，严禁让 view 指针悬垂到已被释放的临时缓冲区。
│   │                            # 【修订·冲突 1】Chunk 边界不等于行边界：同一行、同一 token 可跨两个 Chunk，词法状态机必须能跨块续接
│   ├── file_stream.hpp          # 本地文件流：打开、分块读取、二进制/文本模式
│   ├── file_stream.cpp          # ⚠️【架构防雷】应对 GB 级超大 CSV/JSON 时，标准流 std::ifstream 可能会爆内存。强烈建议在底层封装 POSIX 的 mmap (Linux/Mac) 或 CreateFileMapping (Windows) 做内存映射读取，实现真正的零拷贝。
│   │                            # 【修订·冲突 3】mmap 模式下直接返回 std::span<const char> 指向映射区，不申请任何额外缓冲，不经过 buffer_pool
│   ├── memory_stream.hpp       # 内存缓冲区流：std::span / std::vector 包装，适合内置数据、测试数据
│   ├── memory_stream.cpp
│   ├── stdin_stream.hpp        # 标准输入流，用于终端管道输入 (如 cat data.csv | ./chart)
│   └── stdin_stream.cpp
│
├── text/
│   ├── text_decode.hpp         # 文本解码：UTF-8、ASCII 校验，拒绝非法字节序列
│   │                            # ⚠️【架构防雷】不做 Unicode 高级排版，只保证字节转文本，文字处理交给上层。
│   │                            # ⚠️【架构防雷】真实数据中常有乱码，遇到非法的 UTF-8 字节序列时，建议替换为 U+FFFD ()，并抛出警告，而不是直接崩溃（除非开启了严格模式）。
│   │                            # 【修订·贴士 2】合法 UTF-8 时直接返回 std::string_view，零拷贝；仅非法序列才在外部缓冲区做替换
│   ├── text_decode.cpp
│   ├── line_reader.hpp         # 按行读取，支持换行符 \n / \r\n / \r
│   │                            # 【修订·冲突 1】用途收窄：只服务无引号语义的纯行文本（日志、纯文本行扫描），严禁作为 csv_lexer 的前置喂料器
│   │                            # ⚠️【架构防雷】跨平台文件常常混用 CRLF 和 LF。状态机必须把 \r 和 \n 都吃掉，避免读出来的字符串尾部多出 \r，导致后面的数字解析 (atof/stod) 彻底失败。
│   └── line_reader.cpp
│
├── lexer/
│   ├── csv_lexer.hpp           # CSV 词法分析器：分割单元格、处理引号、转义逗号、换行内嵌单元格
│   │                            # 【修订·冲突 1】输入改为 stream 的 Chunk（字节块），不再接收“已按行切好的行”
│   │                            # 【修订·冲突 1】词法状态机自行处理 \n / \r\n / \r，并把引号开合状态与未完成 token 跨 Chunk 保留
│   │                            # 【联动约定】输出单元格字符串列表，直接被 L02_ingest::csv_adapter 接收
│   │                            # ⚠️【架构防雷】CSV 的“双引号转义”（如 "A""B" 代表 A"B）和“单元格内换行”是最大的坑。词法状态机必须严格遵循 RFC 4180 标准，否则一旦逗号被包在引号里被切断，整个数据列的偏移就全乱了。
│   ├── csv_lexer.cpp
│   ├── json_lexer.hpp          # JSON token 分词器：输出 token 类型、token 文本，供 L02_ingest::json_adapter 使用
│   │                            # ⚠️【架构防雷】只分词，不构建对象树，构建结构化表交给 ingest。
│   │                            # ⚠️【架构防雷】JSON 支持无限嵌套（如 [[[[[1]]]]]），虽然这里只做 lexer 不建树，但如果遇到畸形超长嵌套，状态机的栈深度一定要做限制，防止被恶意或错误数据打爆调用栈。
│   └── json_lexer.cpp
│
├── binary/
│   ├── binary_reader.hpp       # 二进制原始读取：定长读取、大小端转换，供 parquet、自定义二进制数据源适配器使用
│   │                            # ⚠️【架构防雷】大端 (Big-Endian) 和小端 (Little-Endian) 的转换极其容易写反，建议直接用 C++20 的 <bit> 头文件里的 std::byteswap，或者写死条件编译，千万别手搓位运算，极易翻车。
│   └── binary_reader.cpp
│
├── error/
│   ├── result.hpp              # 【修订·冲突 2】全局唯一错误返回类型 Result<T, E>，C++20 可用
│   │                            # 首选落 L00_core/result.hpp；若 L00 尚未建立，先置于本层，待 L00 落地时整体上移
│   │                            # ⚠️【架构防雷】整个 22 层 DAG 只允许这一种错误返回类型，禁止 L01 吐一种、L04 吐另一种
│   │                            # 【修订·贴士 1】第一版可退化为 bool + 输出参数（bool read(char* buf, size_t& out_len)），先跑通再泛化，别一上来把模板元编程拉满
│   ├── result.cpp
│   ├── io_error.hpp            # 统一 IO 异常 / 错误码：文件不存在、权限、解码失败、流已结束
│   │                            # ⚠️【架构防雷】底层 IO 属于高频调用路径，绝对不要用 C++ 的 try-catch 异常机制来传递“文件没找到”或“读到末尾”这种普通逻辑，会严重拖慢性能。建议返回 std::expected<T, IOError> (C++23) 或自定义 Result 类型。
│   │                            # 【修订·冲突 2】std::expected 属 C++23，本项目定死 C++20，此路不通；统一改用 error/result.hpp 的 Result<T, IOError>
│   └── io_error.cpp
│
└── utils/
    ├── buffer_pool.hpp         # 可复用缓冲区池，减少频繁 new/delete
    │                            # ⚠️【架构防雷】如果这个 IO 库是给多线程用的（比如后台读数据，主线程画图），这个 Pool 必须是线程安全的，建议用 thread_local 实现无锁隔离，千万别用一个全局的 std::mutex 锁住所有读取操作。
    │                            # 【修订·冲突 3】作用域收窄：只服务流式网络读取、内存流、非 mmap 兜底模式；mmap 模式一律绕过 Pool
    ├── buffer_pool.cpp
    └── char_predicate.hpp     # 字符辅助：空白判断、数字判断，lexer 内部辅助，不对外暴露
                                 # ⚠️【架构防雷】千万别用 std::isdigit 或 std::isspace，这些标准库函数受 locale 影响极大（在特殊语言环境下会把其他字符当成数字）。直接写死 unsigned char 的范围判断，比如 (c >= '0' && c <= '9')。
                                 # 【修订·贴士 3】保持纯 C 风格范围判断，编译器可将其向量化为 SIMD 指令
```

---

## 5. 三条修订的落地细则

### 5.1 冲突 1：换行归属，CSV 不吃按行切片

**问题**：CSV 允许单元格内含换行（被双引号包裹，如 `"张三\n男"`）。若先按 `\n` 切行，一个单元格会被切成两段残缺数据，后面的列偏移全部错位。

**两个方案，选前者**：

| 方案 | 做法 | 判定 |
| --- | --- | --- |
| A：`csv_lexer` 直接吃 Chunk | 换行、引号开合全在词法状态机内处理 | **采用**。分层干净，L01 不需要懂 CSV 业务 |
| B：`line_reader` 带“是否在引号内”的上下文状态 | 行读取器要感知 CSV 语义 | 否决。等于让 L01 知道 CSV 的业务规则，违反分层原则 |

**连带约束**：

- Chunk 是**字节块边界，不是行边界**。一行、一个 token 都可能横跨两个 Chunk。
- 状态机必须跨 Chunk 保留三样东西：引号开合状态、未完成 token 的暂存、上一块末尾的 `\r`（等下一块首字节判断是否 `\r\n`）。
- `line_reader` 保留但用途收窄：只用于无引号语义的纯行文本（日志、纯文本扫描），**不得**作为 CSV / JSON 的前置喂料器。

### 5.2 冲突 2：C++20 下自建 `Result<T, E>`

**问题**：`std::expected` 是 C++23。项目定死 C++20 + 零第三方依赖，直接用不了。

**定死**：

- 手写极简 `Result<T, E>`，或用 `std::variant<T, E>` 包一层。
- 落点：首选 `L00_core/result.hpp`；若 L00 还没建，先放 `L01/error/result.hpp`，L00 落地时整体上移，**不要在两层各留一份**。
- **全 DAG 唯一**：L01、L02、L04 …… 全部用同一个 `Result`，禁止各层自造错误类型。否则上层错误处理会被撕裂。
- 起步策略：第一版允许退化为 `bool read(char* buf, size_t& out_len)` 这种 bool + 输出参数形式，先把 IO 跑通；`Result` 泛化放到第二版，不要一上来就模板元编程拉满。

`Result` 需要的最小能力：

| 能力 | 说明 |
| --- | --- |
| 构造成功 / 失败 | `ok(value)` / `err(error)` |
| 状态查询 | `has_value()` |
| 取值 | `value()` / `error()` |
| 链式传播 | `and_then` / `map` 之类的最少一层，避免每层手写 if 判断 |

### 5.3 冲突 3：mmap 与 buffer_pool 互斥

**问题**：mmap 后整个文件已在进程虚拟地址空间，返回的 span 直接指向映射区。此时再用 buffer_pool 分配内存装数据块，纯属多此一举，还多一次拷贝。

**定死两条路径，互斥**：

| 模式 | 读取路径 | 缓冲来源 |
| --- | --- | --- |
| mmap 模式（默认大文件） | 直接返回 `std::span<const char>` 指向映射区 | 无额外分配，不走 pool |
| 流式模式（网络流、内存流、非 mmap 兜底） | 从 `buffer_pool` 借块填充 | pool 复用 |

```text
file_stream
  ├── mmap 可用 → span 直指映射区（零拷贝，pool 旁路）
  └── mmap 不可用（管道、特殊文件、平台限制）→ buffer_pool 借块 → 分块读取
```

---

## 6. 三条落地贴士（已写入对应文件注释）

| # | 贴士 | 落点 |
| --- | --- | --- |
| 1 | 极简优先：第一版直接 `bool read(char* buf, size_t& out_len)`，先跑通再上 `Result` 泛型 | `error/result.hpp` |
| 2 | `text_decode` 零拷贝：合法 UTF-8 直接返回 `std::string_view`，不往 `std::string` 里再拷一遍；非法序列才在外部缓冲区替换 U+FFFD | `text/text_decode.hpp` |
| 3 | `char_predicate` 保持纯 C 风格：`(c >= '0' && c <= '9')`，安全且可被编译器向量化为 SIMD | `utils/char_predicate.hpp` |

---

## 7. 模块明细（修订后）

### 7.1 总入口

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `io.hpp` | 统一头文件，导出全部公开 API | 只依赖 C++ 标准库，不依赖 L02_ingest、L03_math、L04_data；输出 token / 原始单元格文本，专供 L02_ingest 消费；全层返回统一 `Result<T, E>` |

### 7.2 stream/ — 流抽象与三种流来源

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `stream_base.hpp` | 流抽象基础契约：统一读、分块、判断 EOF，不写虚函数重载惩罚，优先用概念约束 | Chunk 用 `std::string_view` / `std::span<const std::byte>`；死守生命周期，严禁 view 悬垂到已释放临时缓冲区；Chunk 边界不等于行边界，词法状态机必须能跨块续接 |
| `file_stream.hpp` | 本地文件流：打开、分块读取、二进制/文本模式 | — |
| `file_stream.cpp` | 配套实现 | 大文件封装 `mmap` / `CreateFileMapping` 做内存映射；mmap 模式直接返回指向映射区的 `std::span<const char>`，零拷贝、不申请额外缓冲、不经 pool |
| `memory_stream.hpp` | 内存缓冲区流：`std::span` / `std::vector` 包装，适合内置数据、测试数据 | — |
| `memory_stream.cpp` | 配套实现 | — |
| `stdin_stream.hpp` | 标准输入流，用于终端管道输入（如 `cat data.csv \| ./chart`） | — |
| `stdin_stream.cpp` | 配套实现 | — |

### 7.3 text/ — 文本解码与按行读取

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `text_decode.hpp` | UTF-8、ASCII 校验，拒绝非法字节序列 | 只做字节转文本，不做 Unicode 高级排版；非法 UTF-8 替换为 U+FFFD 并警告，不崩溃（严格模式除外）；合法 UTF-8 直接返回 `std::string_view`，零拷贝 |
| `text_decode.cpp` | 配套实现 | — |
| `line_reader.hpp` | 按行读取，支持 `\n` / `\r\n` / `\r` | **用途收窄**：只服务无引号语义的纯行文本，严禁作为 csv_lexer 前置；状态机必须把 `\r` 和 `\n` 都吃掉，避免行尾残留 `\r` 导致 atof/stod 解析失败 |
| `line_reader.cpp` | 配套实现 | — |

### 7.4 lexer/ — 词法分析

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `csv_lexer.hpp` | CSV 词法分析器：分割单元格、处理引号、转义逗号、换行内嵌单元格 | 输入改为 stream 的 Chunk，不接收切好的行；换行与引号开合全部在状态机内处理，跨 Chunk 保留引号状态、未完成 token、末尾 `\r`；严格遵循 RFC 4180；输出单元格字符串列表供 `L02_ingest::csv_adapter` |
| `csv_lexer.cpp` | 配套实现 | — |
| `json_lexer.hpp` | JSON token 分词器：输出 token 类型与 token 文本 | 只分词不建树；状态机栈深度必须设限，防畸形超长嵌套打爆调用栈；供 `L02_ingest::json_adapter` 使用 |
| `json_lexer.cpp` | 配套实现 | — |

### 7.5 binary/ — 二进制原始读取

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `binary_reader.hpp` | 定长读取、大小端转换，供 parquet、自定义二进制数据源适配器使用 | 大小端用 C++20 `<bit>` 的 `std::byteswap` 或写死条件编译，禁止手搓位运算 |
| `binary_reader.cpp` | 配套实现 | — |

### 7.6 error/ — 统一错误

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `result.hpp` | **【新增】** 全局唯一 `Result<T, E>`，C++20 可用；首选落 L00_core，否则暂置本层待上移 | 全 DAG 只允许这一种错误返回类型；第一版可退化为 bool + 输出参数，先跑通再泛化 |
| `result.cpp` | 配套实现 | — |
| `io_error.hpp` | 统一 IO 错误码：文件不存在、权限、解码失败、流已结束 | 高频路径禁用 try-catch 传递普通逻辑；C++20 下不得使用 `std::expected`，统一用 `Result<T, IOError>` |
| `io_error.cpp` | 配套实现 | — |

### 7.7 utils/ — 内部工具

| 文件 | 职责 | 约束 |
| --- | --- | --- |
| `buffer_pool.hpp` | 可复用缓冲区池，减少频繁 new/delete | 多线程下必须线程安全，`thread_local` 无锁隔离，禁止全局 `std::mutex`；**作用域收窄**：只服务流式网络读取、内存流、非 mmap 兜底，mmap 模式绕过 |
| `buffer_pool.cpp` | 配套实现 | — |
| `char_predicate.hpp` | 字符辅助：空白判断、数字判断，lexer 内部辅助，不对外暴露 | 禁用 `std::isdigit` / `std::isspace`（受 locale 影响），写死 `unsigned char` 范围判断，可被向量化为 SIMD |

---

## 8. 子模块职责一览（修订后）

| 子模块 | 职责 | 输出物 | 修订点 |
| --- | --- | --- | --- |
| `stream/` | 统一流契约 + 文件/内存/标准输入三种来源 | 字节块 Chunk | mmap 模式旁路 pool |
| `text/` | 字节 → 文本解码、纯文本按行切分 | 文本行 / `string_view` | `line_reader` 不再服务 CSV |
| `lexer/` | CSV / JSON 词法分析 | 单元格字符串列表、token | `csv_lexer` 直吃 Chunk |
| `binary/` | 定长读取、大小端转换 | 原始数值 | — |
| `error/` | 统一 `Result` + 错误码 | `Result<T, E>` | 弃 `std::expected` |
| `utils/` | 缓冲区复用、字符判定 | 内部辅助 | pool 作用域收窄 |

---

## 9. 架构防雷与联动约定汇总（修订后）

| 位置 | 类型 | 内容 |
| --- | --- | --- |
| `io.hpp` | 防雷 | 只依赖 C++ 标准库，不依赖 L02_ingest、L03_math、L04_data |
| `io.hpp` | 联动 | 输出 token / 原始单元格文本，专供 L02_ingest 消费 |
| `io.hpp` | 防雷 | 全层返回统一 `Result<T, E>`，禁止第二种错误类型 |
| `stream/stream_base.hpp` | 防雷 | Chunk 用 `string_view` / `span<const std::byte>`；严禁 view 悬垂到已释放临时缓冲区 |
| `stream/stream_base.hpp` | 防雷 | Chunk 边界 ≠ 行边界，词法状态机必须跨块续接 |
| `stream/file_stream.cpp` | 防雷 | 大文件用 `mmap` / `CreateFileMapping`，mmap 模式直接返回映射区 span，零拷贝 |
| `text/text_decode.hpp` | 防雷 | 只做字节转文本；非法 UTF-8 替换 U+FFFD 并警告，不崩溃 |
| `text/text_decode.hpp` | 防雷 | 合法 UTF-8 返回 `string_view`，零拷贝，不二次拷贝进 `std::string` |
| `text/line_reader.hpp` | 防雷 | 用途收窄：严禁作为 csv_lexer 前置，避免切断引号内换行 |
| `text/line_reader.hpp` | 防雷 | 状态机吃掉 `\r` 和 `\n`，避免行尾残留 `\r` 导致 atof/stod 失败 |
| `lexer/csv_lexer.hpp` | 防雷 | 直吃 Chunk；严格遵循 RFC 4180，处理 `"A""B"` 转义与单元格内换行 |
| `lexer/csv_lexer.hpp` | 防雷 | 跨 Chunk 保留引号状态、未完成 token、末尾 `\r` |
| `lexer/csv_lexer.hpp` | 联动 | 输出单元格字符串列表，被 `L02_ingest::csv_adapter` 接收 |
| `lexer/json_lexer.hpp` | 防雷 | 只分词不建树；栈深度设限，防畸形嵌套 |
| `lexer/json_lexer.hpp` | 联动 | 输出 token 类型与文本，供 `L02_ingest::json_adapter` |
| `binary/binary_reader.hpp` | 防雷 | 大小端用 `std::byteswap` 或条件编译，禁止手搓位运算 |
| `error/result.hpp` | 防雷 | C++20 自建 `Result`，全 DAG 唯一错误类型，禁止各层自造 |
| `error/result.hpp` | 防雷 | 第一版可退化 bool + 输出参数，先跑通再泛化 |
| `error/io_error.hpp` | 防雷 | 高频路径禁用 try-catch；C++20 下不得用 `std::expected` |
| `utils/buffer_pool.hpp` | 防雷 | 多线程用 `thread_local` 无锁隔离，禁全局 mutex |
| `utils/buffer_pool.hpp` | 防雷 | 仅服务流式/内存流/非 mmap 兜底，mmap 模式绕过 |
| `utils/char_predicate.hpp` | 防雷 | 禁 `std::isdigit` / `std::isspace`，写死 `unsigned char` 范围判断 |

---

## 10. 关键设计取舍（修订后）

1. **分层止步点**：L01_io 只到 token / 原始单元格文本，不构建任何结构化对象；结构与类型判定全部留给 L02_ingest。
2. **换行归属**：换行属于词法状态机，不属于行读取器。CSV 的引号内换行必须在 lexer 内部消化，这是本层唯一的正确切分点。
3. **依赖方向**：仅依赖 C++ 标准库，是整条链路唯一的叶子层，可独立编译、独立单测。
4. **错误模型**：全 DAG 单一 `Result` 类型；起步用 bool + 输出参数，稳定后再上泛型。
5. **性能路径**：大文件 mmap 零拷贝直出 span；流式模式走 buffer_pool 复用；高频路径用 `Result` 代替异常。
6. **鲁棒性优先级**：乱码、混用换行符、CSV 引号转义、畸形 JSON 嵌套、大小端写反、locale 敏感字符判定——六类真实数据坑均在头文件注释处就地设防。

---

## 11. 待定项

- `Result` 的最终落点（`L00_core/result.hpp` 或 `L01/error/result.hpp`）取决于 L00_core 是否已建立；方案确定前不在两层重复实现。
- 其余结构项仍以初版为准，未做改动。
> （注：部分内容由豆包 AI 生成）