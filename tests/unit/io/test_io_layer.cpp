// io 层：流契约、增量 CSV、JSON token、二进制读取、文本解码、缓冲池。
//
// 测试口径（与实现约定对齐）：
//   * 跨块是一条独立的正确性维度——凡是「按块喂」的组件，都必须有「整块 vs 逐字节」
//     结果一致的用例，否则跨块状态漏掉一个字段也测不出来；
//   * mmap 与分块是同一文件的两种读法，结果必须逐字节一致；
//   * 零拷贝是契约的一部分：合法 UTF-8 解码后视图必须仍指向原缓冲。
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "termchart/io/binary_reader.hpp"
#include "termchart/io/buffer_pool.hpp"
#include "termchart/io/char_predicate.hpp"
#include "termchart/ingest/parsers/csv_lexer.hpp"
#include "termchart/io/file_stream.hpp"
#include "termchart/ingest/parsers/json_lexer.hpp"
#include "termchart/io/line_reader.hpp"
#include "termchart/io/memory_stream.hpp"
#include "termchart/io/stdin_stream.hpp"
#include "termchart/io/text_decode.hpp"

using namespace termchart;
using namespace termchart::io;
using namespace termchart::ingest;

namespace {

struct FieldLog {
    std::vector<std::string> texts;
    std::vector<std::size_t> rows;
    std::vector<std::size_t> columns;
    std::vector<bool> quoted;
};

FieldLog lex_in_chunks(std::string_view data, std::size_t chunk,
                       CsvLexerOptions options = {}) {
    FieldLog log;
    CsvLexer lexer(options);
    const auto collect = [&log](const CsvField& field) {
        log.texts.emplace_back(field.text);
        log.rows.push_back(field.row);
        log.columns.push_back(field.column);
        log.quoted.push_back(field.quoted);
    };
    for (std::size_t pos = 0; pos < data.size(); pos += chunk) {
        const std::size_t n = std::min(chunk, data.size() - pos);
        REQUIRE(lexer.feed(data.substr(pos, n), collect) == ErrorCode::Ok);
    }
    REQUIRE(lexer.finish(collect) == ErrorCode::Ok);
    return log;
}

std::string temp_path(const char* name) {
    return (std::filesystem::temp_directory_path() / name).string();
}

bool write_file(const std::string& path, std::string_view data) {
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (file == nullptr) return false;
    const std::size_t written = std::fwrite(data.data(), 1, data.size(), file);
    std::fclose(file);
    return written == data.size();
}

}  // namespace

TEST_CASE("io: MemoryStream 按块交出视图并在 move 后保持有效") {
    MemoryStream stream(std::string("0123456789"), 4);
    Chunk chunk;
    REQUIRE(stream.read_chunk(chunk));
    CHECK(chunk == "0123");
    CHECK(stream.remaining() == 6);

    MemoryStream moved(std::move(stream));
    REQUIRE(moved.read_chunk(chunk));
    CHECK(chunk == "4567");
    REQUIRE(moved.read_chunk(chunk));
    CHECK(chunk == "89");
    CHECK_FALSE(moved.read_chunk(chunk));
    CHECK(moved.eof());

    moved.rewind();
    std::string all;
    CHECK(read_all(moved, all) == 10);
    CHECK(all == "0123456789");
}

TEST_CASE("io: FileStream mmap 与分块两条路径逐字节一致") {
    const std::string path = temp_path("termchart_io_stream.dat");
    std::string payload;
    for (int i = 0; i < 5000; ++i) payload.push_back(static_cast<char>('a' + (i % 26)));
    REQUIRE(write_file(path, payload));

    auto mapped = FileStream::open(path, 128, true);
    REQUIRE(mapped.has_value());
    CHECK(mapped->is_mapped());
    CHECK(mapped->size() == payload.size());
    CHECK(mapped->whole().size() == payload.size());

    auto buffered = FileStream::open(path, 128, false);
    REQUIRE(buffered.has_value());
    CHECK_FALSE(buffered->is_mapped());

    std::string from_map;
    std::string from_buf;
    Chunk chunk;
    while (mapped->read_chunk(chunk)) from_map.append(chunk.data(), chunk.size());
    while (buffered->read_chunk(chunk)) from_buf.append(chunk.data(), chunk.size());
    CHECK(from_map == payload);
    CHECK(from_buf == payload);
    CHECK(mapped->eof());

    // Windows 上映射/句柄未释放时删不掉文件，先关再删。
    mapped->close();
    buffered->close();
    std::filesystem::remove(path);
}

TEST_CASE("io: FileStream 对空文件与不存在路径的处理") {
    const std::string path = temp_path("termchart_io_empty.dat");
    REQUIRE(write_file(path, ""));

    // 空文件 mmap 失败（映射 0 字节无意义）→ 走分块兜底，仍算打开成功。
    auto stream = FileStream::open(path, 64, true);
    REQUIRE(stream.has_value());
    CHECK_FALSE(stream->is_mapped());
    Chunk chunk;
    CHECK_FALSE(stream->read_chunk(chunk));
    CHECK(stream->eof());

    const std::string missing = temp_path("termchart_io_missing_dir/missing.dat");
    CHECK_FALSE(FileStream::open(missing, 64, true).has_value());
    stream->close();
    std::filesystem::remove(path);
}

TEST_CASE("io: StdinStream 从注入的 FILE* 分块读取") {
    std::FILE* file = std::tmpfile();
    REQUIRE(file != nullptr);
    const char payload[] = "hello stdin";
    REQUIRE(std::fwrite(payload, 1, sizeof(payload) - 1, file) == sizeof(payload) - 1);
    std::rewind(file);

    StdinStream stream(file, 4);
    std::string all;
    CHECK(read_all(stream, all) == 11);
    CHECK(all == "hello stdin");
    CHECK(stream.eof());
    std::fclose(file);
}

TEST_CASE("io: decode_text 合法输入零拷贝、非法输入替换并计数") {
    std::string scratch;
    const std::string_view ascii = "abc123";
    auto plain = decode_text(ascii, scratch);
    REQUIRE(plain.has_value());
    CHECK_FALSE(plain->replaced);
    CHECK(plain->text.data() == ascii.data());  // 零拷贝

    const std::string utf8 = "\xE4\xBD\xA0\xE5\xA5\xBD";  // 你好
    auto chinese = decode_text(utf8, scratch);
    REQUIRE(chinese.has_value());
    CHECK_FALSE(chinese->replaced);
    CHECK(chinese->text == utf8);

    const std::string broken = "ok\xFF\xFEz";  // 两个孤立非法字节
    auto replaced = decode_text(broken, scratch, DecodeMode::Replace);
    REQUIRE(replaced.has_value());
    CHECK(replaced->replaced);
    CHECK(replaced->replaced_count == 2);
    CHECK(replaced->text.find('\xEF') != std::string_view::npos);  // U+FFFD 首字节

    auto strict = decode_text(broken, scratch, DecodeMode::Strict);
    CHECK_FALSE(strict.has_value());
    CHECK(strict.error() == ErrorCode::MalformedUtf8);
}

TEST_CASE("io: CsvLexer 整块与逐字节喂料结果一致") {
    const std::string data = "name,age\n\"张,三\",30\n";
    const FieldLog whole = lex_in_chunks(data, data.size());
    const FieldLog bytewise = lex_in_chunks(data, 1);
    CHECK(whole.texts == bytewise.texts);
    CHECK(whole.rows == bytewise.rows);
    CHECK(whole.columns == bytewise.columns);
    CHECK(whole.quoted == bytewise.quoted);

    REQUIRE(whole.texts.size() == 4);
    CHECK(whole.texts[0] == "name");
    CHECK(whole.texts[1] == "age");
    CHECK(whole.texts[2] == "张,三");  // 引号内的逗号不是分隔符
    CHECK(whole.texts[3] == "30");
    CHECK(whole.rows[3] == 2);
}

TEST_CASE("io: CsvLexer 引号内换行与双引号转义跨块保持") {
    const std::string data = "a,\"line1\nline2\",b\nc,\"say \"\"hi\"\"\",d";
    for (const std::size_t chunk : {std::size_t{1}, std::size_t{3}, data.size()}) {
        const FieldLog log = lex_in_chunks(data, chunk);
        REQUIRE(log.texts.size() == 6);
        CHECK(log.texts[0] == "a");
        CHECK(log.texts[1] == "line1\nline2");
        CHECK(log.texts[2] == "b");
        CHECK(log.texts[3] == "c");
        CHECK(log.texts[4] == "say \"hi\"");
        CHECK(log.texts[5] == "d");
        CHECK(log.quoted[1]);
        CHECK(log.quoted[5] == false);
    }
}

TEST_CASE("io: CsvLexer 兼容 CRLF 与单独 CR，末行无换行也交得出") {
    for (const std::string& data : {std::string("x,y\r\n1,2\r\n"), std::string("x,y\r1,2\r")}) {
        for (const std::size_t chunk : {std::size_t{1}, std::size_t{2}, data.size()}) {
            const FieldLog log = lex_in_chunks(data, chunk);
            REQUIRE(log.texts.size() == 4);
            CHECK(log.texts[0] == "x");
            CHECK(log.texts[3] == "2");
            CHECK(log.rows[2] == 2);
        }
    }
}

TEST_CASE("io: CsvLexer 空行策略与未闭合引号报错") {
    const std::string data = "a\n\nb\n";
    const FieldLog skipped = lex_in_chunks(data, 64);
    CHECK(skipped.texts.size() == 2);
    CHECK(skipped.rows[1] == 2);

    CsvLexerOptions keep_empty;
    keep_empty.skip_empty_lines = false;
    const FieldLog kept = lex_in_chunks(data, 64, keep_empty);
    CHECK(kept.texts.size() == 3);

    CsvLexer lexer;
    REQUIRE(lexer.feed("\"unterminated", [](const CsvField&) {}) == ErrorCode::Ok);
    CHECK(lexer.finish([](const CsvField&) {}) == ErrorCode::ParseError);
}

TEST_CASE("io: JsonLexer 分词、深度限制与字符串反转义") {
    const std::string json = R"({"a":[1,2.5e3,true,null],"b":"x"})";
    JsonLexer lexer(json);
    std::vector<JsonTokenType> types;
    std::vector<std::string> texts;
    while (true) {
        auto token = lexer.next();
        REQUIRE(token.has_value());
        if (token->type == JsonTokenType::End) break;
        types.push_back(token->type);
        texts.emplace_back(token->text);
    }
    // {"a":[1,2.5e3,true,null],"b":"x"} 去掉 End 后共 17 个 token：
    // { "a" : [ 1 , 2.5e3 , true , null ] , "b" : "x" }
    REQUIRE(types.size() == 17);
    CHECK(types[0] == JsonTokenType::LBrace);
    CHECK(texts[1] == "\"a\"");
    CHECK(types[2] == JsonTokenType::Colon);
    CHECK(types[3] == JsonTokenType::LBracket);
    CHECK(texts[4] == "1");
    CHECK(types[5] == JsonTokenType::Comma);
    CHECK(texts[6] == "2.5e3");
    CHECK(types[8] == JsonTokenType::True);
    CHECK(types[10] == JsonTokenType::Null);
    CHECK(types[11] == JsonTokenType::RBracket);
    CHECK(types.back() == JsonTokenType::RBrace);
    CHECK(lexer.depth() == 0);

    JsonLexerOptions shallow;
    shallow.max_depth = 2;
    JsonLexer deep("[[[1]]]", shallow);
    auto first = deep.next();
    REQUIRE(first.has_value());
    auto second = deep.next();
    REQUIRE(second.has_value());
    auto third = deep.next();
    CHECK_FALSE(third.has_value());
    CHECK(third.error() == ErrorCode::OutOfRange);

    JsonLexer unterminated("\"abc");
    auto bad = unterminated.next();
    CHECK_FALSE(bad.has_value());
    CHECK(bad.error() == ErrorCode::ParseError);

    auto plain = unescape_json_string(R"("a\"b\\c\n")");
    REQUIRE(plain.has_value());
    CHECK(*plain == "a\"b\\c\n");

    auto cjk = unescape_json_string(R"("\u4f60\u597d")");
    REQUIRE(cjk.has_value());
    CHECK(*cjk == "\xE4\xBD\xA0\xE5\xA5\xBD");

    auto emoji = unescape_json_string(R"("\ud83d\ude00")");
    REQUIRE(emoji.has_value());
    CHECK(emoji->size() == 4);  // U+1F600 的 UTF-8 是 4 字节

    CHECK_FALSE(unescape_json_string(R"("\ud83d")").has_value());  // 孤立高代理
}

TEST_CASE("io: BinaryReader 字节序、浮点位重解释与越界") {
    // 按读取顺序排布：u16(0x0201) | u32(0x04030201) | f32(2.5)
    const std::byte little[] = {std::byte{0x01}, std::byte{0x02},
                                std::byte{0x01}, std::byte{0x02}, std::byte{0x03},
                                std::byte{0x04},
                                std::byte{0x00}, std::byte{0x00}, std::byte{0x20},
                                std::byte{0x40}};
    const std::byte be_bytes[] = {std::byte{0x01}, std::byte{0x02}, std::byte{0x03},
                                  std::byte{0x04}};

    BinaryReader le(std::span<const std::byte>(little, sizeof(little)), Endian::Little);
    auto u16 = le.read_u16();
    REQUIRE(u16.has_value());
    CHECK(*u16 == 0x0201);
    auto u32 = le.read_u32();
    REQUIRE(u32.has_value());
    CHECK(*u32 == 0x04030201);
    auto f = le.read_f32();
    REQUIRE(f.has_value());
    CHECK(*f == doctest::Approx(2.5f));
    CHECK(le.eof());
    CHECK_FALSE(le.read_u8().has_value());
    CHECK(le.read_u8().error() == ErrorCode::OutOfRange);

    BinaryReader be(std::span<const std::byte>(be_bytes, sizeof(be_bytes)), Endian::Big);
    auto big = be.read_u32();
    REQUIRE(big.has_value());
    CHECK(*big == 0x01020304);

    BinaryReader view(std::span<const std::byte>(little, sizeof(little)));
    auto bytes = view.read_bytes(3);
    REQUIRE(bytes.has_value());
    CHECK(bytes->size() == 3);
    CHECK(view.position() == 3);
    CHECK_FALSE(view.skip(100));  // 越界 skip 钳到末尾并报 false
    CHECK(view.eof());            // 钳位后已在末尾

    CHECK(byte_swap(std::uint16_t{0x1234}) == 0x3412);
    CHECK(byte_swap(std::uint32_t{0x11223344}) == 0x44332211);
}

TEST_CASE("io: LineReader 认 LF / CRLF / 单独 CR，且不残留行尾符") {
    // 单独 \r（旧 Mac）是真实数据里的常客：不认它整段文件会被读成一行。
    const std::string mixed = "a\rb\r\nc\nd\r\n";
    LineReader reader = LineReader::from_string(mixed);
    std::vector<std::string> lines;
    std::string_view line;
    while (reader.next(line)) lines.emplace_back(line);
    REQUIRE(lines.size() == 4);
    CHECK(lines[0] == "a");
    CHECK(lines[1] == "b");
    CHECK(lines[2] == "c");
    CHECK(lines[3] == "d");

    // 文件路径走分块缓冲，行尾口径必须与内存源一致。
    const std::string path = temp_path("termchart_io_lines.txt");
    REQUIRE(write_file(path, mixed));
    auto opened = LineReader::open(path);
    REQUIRE(opened.has_value());
    std::vector<std::string> from_file;
    while (opened->next(line)) from_file.emplace_back(line);
    CHECK(from_file == lines);
    opened->close();  // 先关再删（Windows 上句柄未释放删不掉）
    std::filesystem::remove(path);
}

TEST_CASE("io: LineReader 超长行跨缓冲续接且不截断") {
    std::string long_line(200u * 1024u, 'x');  // 远超 64KB 单块
    const std::string payload = long_line + "\r\n" + "tail";
    const std::string path = temp_path("termchart_io_longline.txt");
    REQUIRE(write_file(path, payload));

    auto opened = LineReader::open(path);
    REQUIRE(opened.has_value());
    std::string_view line;
    REQUIRE(opened->next(line));
    CHECK(line.size() == long_line.size());
    CHECK(line == long_line);
    REQUIRE(opened->next(line));
    CHECK(line == "tail");
    CHECK_FALSE(opened->next(line));
    opened->close();
    std::filesystem::remove(path);
}

TEST_CASE("io: lex_csv_stream 把字节流直接接到词法器") {
    const std::string data = "name,age\r\n\"张,三\",30\r\n";
    MemoryStream stream(data, 3);  // 故意小分块，逼出跨块状态
    FieldLog log;
    CsvLexer lexer;
    const Status st = lex_csv_stream(stream, lexer, [&log](const CsvField& field) {
        log.texts.emplace_back(field.text);
        log.rows.push_back(field.row);
    });
    REQUIRE(st == ErrorCode::Ok);
    REQUIRE(log.texts.size() == 4);
    CHECK(log.texts[0] == "name");
    CHECK(log.texts[2] == "张,三");
    CHECK(log.texts[3] == "30");
    CHECK(lexer.rows() == 2);
}

TEST_CASE("io: BufferPool 借还复用且 Lease 可移动") {
    BufferPool pool;
    pool.set_max_idle(2);

    auto first = pool.borrow(1024);
    REQUIRE(first.valid());
    CHECK(first.capacity() >= 1024);
    CHECK(pool.idle_slots() == 0);

    {
        BufferPool::Lease moved(std::move(first));
        CHECK(moved.valid());
        CHECK_FALSE(first.valid());  // 移动后源 Lease 不再持有块
        CHECK(moved.bytes().size() >= 1024);
    }
    CHECK(pool.idle_slots() == 1);

    auto again = pool.borrow(512);
    REQUIRE(again.valid());
    CHECK(pool.idle_slots() == 0);  // 复用了刚归还的块

    auto extra = pool.borrow(1);
    REQUIRE(extra.valid());
    extra.release();
    again.release();
    CHECK(pool.idle_slots() == 2);

    // 超出上限的归还不入池（直接释放），空闲数封顶。
    auto overflow = pool.borrow(1);
    overflow.release();
    CHECK(pool.idle_slots() == 2);
}

TEST_CASE("io: char_predicate 覆盖 ASCII 边界且不受 locale 影响") {
    CHECK(is_digit('0'));
    CHECK(is_digit('9'));
    CHECK_FALSE(is_digit('/'));
    CHECK(is_alpha('A'));
    CHECK(is_alnum('z'));
    CHECK_FALSE(is_alnum('_'));
    CHECK(is_space('\t'));
    CHECK(is_space('\r'));
    CHECK_FALSE(is_space('\0'));
    CHECK(is_hex_digit('F'));
    CHECK(hex_value('f') == 15);
    CHECK(to_lower('Q') == 'q');
    CHECK(equals_ignore_case("Content-Type", "content-type", 12));
}

namespace {

// 只实现 read_chunk 的"裸流"：不提供 eof()/kind() 也必须满足 ByteStream。
struct BareStream {
    std::string_view remaining;
    bool read_chunk(Chunk& out) {
        if (remaining.empty()) return false;
        out = remaining.substr(0, 2);
        remaining.remove_prefix(out.size());
        return true;
    }
};

static_assert(ByteStream<BareStream>);
static_assert(ByteStream<MemoryStream>);
static_assert(ByteStream<FileStream>);
static_assert(!ByteStream<int>);

}  // namespace

TEST_CASE("io: ByteStream 只要求 read_chunk，eof/kind 是可选元数据") {
    BareStream bare{"abcdef"};
    std::string all;
    CHECK(read_all(bare, all) == 6);
    CHECK(all == "abcdef");
    CHECK(stream_kind(bare) == StreamKind::Memory);  // 没有 kind() → 安全默认值
    CHECK_FALSE(stream_eof(bare));                   // 没有 eof() → 以 read_chunk 为准

    MemoryStream mem(std::string("xy"), 8);
    CHECK(stream_kind(mem) == StreamKind::Memory);
    CHECK(stream_eof(mem) == mem.eof());

    // 回调式流：接任意拉块源（网络/压缩流）而不改概念。
    CallbackStream cb([pos = std::size_t{0}, data = std::string("a,b\nc,d")](
                          Chunk& out) mutable {
        if (pos >= data.size()) return false;
        out = std::string_view(data).substr(pos, 1);
        ++pos;
        return true;
    });
    CsvLexer lexer;
    std::vector<std::string> fields;
    CHECK(lex_csv_stream(cb, lexer, [&fields](const CsvField& field) {
              fields.emplace_back(field.text);
          }) == ErrorCode::Ok);
    CHECK(fields == std::vector<std::string>{"a", "b", "c", "d"});
    CHECK(stream_eof(cb));  // 回调返回 false 后置位
}

TEST_CASE("io: FileStream 分块路径 eof() 与 read_chunk 同步") {
    const std::string path = temp_path("termchart_io_eof.txt");
    REQUIRE(write_file(path, "0123456789"));
    auto stream = FileStream::open(path, 4, false);
    REQUIRE(stream.has_value());

    std::string all;
    Chunk chunk;
    while (stream->read_chunk(chunk)) all.append(chunk);
    CHECK(all == "0123456789");
    // 旧实现里 feof() 仅在越过末尾后才置位：刚读完最后一块时 eof() 仍是 false。
    CHECK(stream->eof());
    CHECK_FALSE(stream->read_chunk(chunk));
    stream->close();
    std::filesystem::remove(path);
}

TEST_CASE("io: text_decode 严格模式、U+FFFD 替换与别名安全") {
    const std::string good = "A\xE4\xBD\xA0";  // A你
    std::string scratch = "garbage";
    auto ok = decode_text(good, scratch);
    REQUIRE(ok.has_value());
    CHECK(ok->text == good);
    CHECK(ok->text.data() == good.data());  // 合法路径零拷贝
    CHECK(ok->replaced_count == 0);

    const std::string bad("A\xE2" "B");  // 截断的 3 字节序列后跟合法 ASCII
    auto strict = decode_text(bad, scratch, DecodeMode::Strict);
    CHECK_FALSE(strict.has_value());
    CHECK(strict.error() == ErrorCode::MalformedUtf8);

    auto fixed = decode_text(bad, scratch);
    REQUIRE(fixed.has_value());
    CHECK(fixed->text == "A\xEF\xBF\xBD" "B");
    CHECK(fixed->replaced_count == 1);  // 一个非法序列 = 一个 U+FFFD，B 不能被吞
    CHECK(fixed->text.data() == scratch.data());

    // 别名：bytes 与 scratch 是同一个 string，不能返回悬垂视图。
    std::string alias("A\xE2" "B");
    auto aliased = decode_text(alias, alias);
    REQUIRE(aliased.has_value());
    CHECK(aliased->text == "A\xEF\xBF\xBD" "B");
    CHECK(aliased->text.data() == alias.data());

    std::string valid_alias("\xE4\xBD\xA0");
    auto valid = decode_text(valid_alias, valid_alias);
    REQUIRE(valid.has_value());
    CHECK(valid->text == valid_alias);
    CHECK(valid->text.data() == valid_alias.data());
}

TEST_CASE("io: LineReader CRLF 恰好落在 64KB 缓冲边界") {
    const std::string path = temp_path("termchart_io_cr_boundary.txt");
    const std::string first(65535, 'x');  // 再加 '\r' 正好填满第一块
    REQUIRE(write_file(path, first + "\r\n" + "tail"));

    auto opened = LineReader::open(path);
    REQUIRE(opened.has_value());
    std::string_view line;
    REQUIRE(opened->next(line));
    CHECK(line == first);
    REQUIRE(opened->next(line));
    CHECK(line == "tail");  // 跨块 '\n' 必须被吞掉，不能读成空行
    CHECK_FALSE(opened->next(line));
    opened->close();
    std::filesystem::remove(path);
}
