# IO 层：字节 → 文本/token

本文是 IO 层（L2）的**结构落点表**：把结构文档里的每个结构点对到本仓库的真实文件，
并写明为什么有的点"看起来缺、其实在别处"。**判断完成度以本表的文件为准，不以设计文档的
理想目录树为准。**

## 1. 职责边界

IO 层只做三件事：

1. **产出字节**：把内存、文件（含 mmap）、stdin 统一成 `Chunk = std::string_view` 块；
2. **判编码**：UTF-8 合法性判定与非法字节替换（`REPLACE` 失败替换 / `STRICT` 报错）；
3. **切 token**：CSV 字段、JSON token、定长二进制。

它**不做**业务语义：不认列名、不认数值、不建树、不猜类型。数值清洗在 `data/`（`scalar_parse`
/ `dataframe`），建树在 `io/json.hpp` 的整段解析器与各 DSL，画图在 `chart/` 及以上。

## 2. 结构点 → 真实文件

| 结构点（文档口径） | 本仓库落点 | 备注 |
| --- | --- | --- |
| `stream/stream_base.hpp` | `include/termchart/io/stream_base.hpp` | `Chunk`、`kDefaultChunkSize`(64KB)、`StreamKind`、`ByteStream` concept、`stream_kind()`/`stream_eof()` 可选属性探测、`CallbackStream` 拉块适配器、`read_all`。**纯头**（已登记 `cmake/header_only.txt`） |
| `stream/file_stream.*` | `io/file_stream.hpp` + `src/io/file_stream.cpp` | mmap 零拷贝（Win32 `CreateFileMappingW` / POSIX `mmap`）与分块 `fread` 两条路径；空文件/无权限自动退回分块；`release()` 幂等 |
| `stream/memory_stream.*` | `io/memory_stream.hpp` + `.cpp` | 两种所有权：view（不拥有）与 `std::string`（拥有，move 后 `rebind()` 自愈） |
| `stream/stdin_stream.*` | `io/stdin_stream.hpp` + `.cpp` | 可注入 `FILE*`（测试不用真 pipe）；短读不当 EOF，只以 0 字节收尾 |
| `text/text_decode.*` | `io/text_decode.hpp` + `.cpp` | `DecodeMode{Replace,Strict}`、`DecodedText{text,replaced,replaced_count}`；合法时**零拷贝**指向入参；非法序列按 maximal subpart 换成 U+FFFD（`Strict` 返回 `MalformedUtf8`）；`bytes` 与 `scratch` 即使指向同一个 `std::string` 也不产生悬垂视图 |
| `text/line_reader.*` | `io/line_reader.hpp` + `.cpp` | 64KB 分块、超长行 compact+翻倍；行尾 `\n` / `\r\n` / 单独 `\r` 全认。**用途收窄**：只服务无引号语义的纯行文本，不做 CSV/JSON 的前置切行 |
| `lexer/csv_lexer.*` | `io/csv_lexer.hpp` + `.cpp` | 增量状态机（`Begin/Unquoted/Quoted/QuoteInQuoted/AfterQuoted`），跨块保留引号开合、`""` 转义、块尾 `\r`；`lex_csv_stream` 是 stream → lexer 的一行式接线 |
| `lexer/json_lexer.*` | `io/json_lexer.hpp` + `.cpp` | **只分词不建树**；不支持跨 Chunk、注释、尾逗号、单引号；`max_depth` 防打爆调用栈；`unescape_json_string` 处理 `\uXXXX` 与代理对 |
| `binary/binary_reader.*` | `io/binary_reader.hpp`（**纯头，无 .cpp**） | `Endian{Little,Big}`、`byte_swap`(u16/u32/u64)、定长读取 + `f32/f64` 位重解释，越界 `OutOfRange` |
| `utils/buffer_pool.*` | `io/buffer_pool.hpp` + `.cpp` | function-local `thread_local`，`Lease` 持有 `unique_ptr<vector<char>>` 所有权（避免池内索引失效），`max_idle` 上限 |
| `utils/char_predicate.hpp` | `io/char_predicate.hpp`（纯头） | 全 `constexpr`、locale 无关、只覆盖 ASCII |
| `error/result.hpp`、`error/io_error.hpp` | **`core/expected.hpp`**（L0） | `Result<T> = Expected<T, ErrorCode>`、`Status = ErrorCode`、`ErrorCode` 枚举。文档自己写明"首选落 L00_core，不在两层各留一份"，因此 IO 层**刻意不建第二份** |

其它既有面：`io/csv.hpp`（整段严格数值 CSV）、`io/json.hpp`（整段 JSON 树）、
`io/diagnostic.hpp`（行列诊断）保持原样，属于"整段解析"路线，与增量词法并存而非互斥。

## 3. 为什么不照抄文档的子目录

文档给的是 `stream/ text/ lexer/ binary/ error/ utils/` 六层子目录。本仓库模块 = `include/termchart/`
下的一级目录，且约定 `include/termchart/**` 与 `src/**` **严格同路径同名**；`io/` 内部平铺
（`csv` / `json` / `csv_lexer` / `line_reader` / `file_stream` …）已经把"这是哪一段"表达清楚，
再加一层子目录只增加 include 路径长度，不增加约束力。`binary_reader` 走纯头而非 `binary_reader.cpp`
也是同一取向：它全是小函数，放进 `.cpp` 只会给每字节读取多一次调用开销。

`gui` 的层级隔离在这里同样成立：IO 层不许 include 任何 `chart/`、`render/`、`gui/` 的东西，
只依赖 `core/expected.hpp`、`util/`、`export.hpp`——这条由 `tools/check_layers.py` 强制。

## 4. 分级错误策略

| 情形 | 结果 |
| --- | --- |
| 文件/流打不开、短读后仍无数据 | `ErrorCode::IoError` |
| UTF-8 非法且 `DecodeMode::Strict` | `ErrorCode::MalformedUtf8` |
| CSV 引号未闭合、JSON 字面量/转义非法 | `ErrorCode::ParseError` |
| JSON/CSV 嵌套或单字段超过上限 | `ErrorCode::OutOfRange` |
| 声明式"我还不支持这个编码" | `ErrorCode::Unsupported` |

不抛异常，全部走 `Result` / `Status`。**不做静默降级**：`Strict` 模式下绝不偷偷替换字节，
`ParseError` 也绝不返回半截数据（`CsvLexer::finish` 在引号未闭合时只报错，不交出残缺字段）。

## 5. 契约与坑

1. **`Chunk` 只在下次 `read_chunk` 前有效**。跨块保留必须拷贝进内部缓冲（`CsvLexer` 就是这么做的）。
2. **mmap 路径不经 `buffer_pool`**：映射出来的内存归内核，池化无意义；`whole()` 只对 mmap 有意义。
3. **`LineReader` 不能给 CSV/JSON 当前置喂料器**：引号内换行会被切坏。要认引号就用 `CsvLexer`。
4. **单独 `\r` 必须切行**：旧 Mac 文件不认 `\r` 会把整段读成一行，或者把 `\r` 留在行尾让
   `from_chars` 解析失败——两种都表现为"数据读不进来"，极难定位。
5. **JSON 词法不跨块**：`JsonLexer` 持有整段 `string_view`；要读大 JSON 请走 `io/json.hpp` 的整段
   解析或先 `read_all` 到一个缓冲。它是刻意取舍（增量 JSON 词法对上游没收益）。
6. **C++20 没有 `std::byteswap`**（那是 C++23），`byte_swap` 按字节移位组装；浮点走 `memcpy`
   位重解释，不用 union 类型双关（UB）。
7. **`ByteStream` 只要求 `read_chunk(Chunk&) -> bool`**。`eof()`/`kind()` 是可选元数据：
   `stream_eof()`/`stream_kind()` 探测到了就用，没有就用安全默认值；**结束的唯一权威信号
   是 `read_chunk` 返回 false**。要接任意拉块源（socket/gzip/自定义容器），用 `CallbackStream`
   包一个 lambda，不用写一个满足满契约的流类。
8. **`FileStream::eof()` 不能只看 `feof()`**：`feof()` 在 `fread` 越过末尾之后才置位，刚读完
   最后一块时它还是 false；已知文件大小时按 `pos_ >= size_` 精确判定。Windows 上 `long` 是
   32 位，`ftell` 对 >2GB 文件会溢出，必须走 `_fseeki64`/`_ftelli64`（POSIX 走 `fseeko`）。
9. **UTF-8 截断序列不能吞掉后面的合法字符**：`\xE2A` 里 `A` 不是续字节，`decode` 必须停在它
   之前（`consumed == 1`），否则 `sanitize`/`decode_text` 会把 `A` 一起替换成 U+FFFD。
   `E0 80` / `ED A0` / `F0 80` / `F4 90` 这类非法第二字节同理。
10. **`decode_text(bytes, scratch)` 的 `bytes` 与 `scratch` 可以是同一个串**：内部检测别名并
    先复制，输出的视图始终落回调用方持有的 `scratch`，绝不返回指向局部副本的悬垂视图。
