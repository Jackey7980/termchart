// test_capability_probe.cpp —— 侧探（S1.8）
//
// 探针的价值全在"能不能从 CPK 应答里可靠地读出格宽"。因此这里的断言都围绕
// **畸形输入**：缺 ESC / 缺分号 / 行列号非法 / 完全不回话 / 写不出去。
// 真实 tty 只在交互环境才有，所以 I/O 走注入，测的是同一份被测代码。
#include <doctest.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "termchart/term/capability_probe.hpp"

using namespace termchart::term;

namespace {

struct FakeTty {
    std::string written;
    std::string reply;
    std::size_t read_pos = 0;
    bool fail_write = false;
};

std::size_t fake_write(void* ctx, const char* data, std::size_t size) {
    auto* tty = static_cast<FakeTty*>(ctx);
    if (tty->fail_write) {
        return 0;
    }
    tty->written.append(data, size);
    return size;
}

std::size_t fake_read(void* ctx, char* buffer, std::size_t capacity, int /*timeout_ms*/) {
    auto* tty = static_cast<FakeTty*>(ctx);
    if (tty->read_pos >= tty->reply.size()) {
        return 0;
    }
    const std::size_t remaining = tty->reply.size() - tty->read_pos;
    const std::size_t count = remaining < capacity ? remaining : capacity;
    std::memcpy(buffer, tty->reply.data() + tty->read_pos, count);
    tty->read_pos += count;
    return count;
}

ProbeIo io_for(FakeTty& tty) {
    return ProbeIo{&tty, &fake_write, &fake_read};
}

std::string cpr(int row, int col) {
    return "\x1b[" + std::to_string(row) + ";" + std::to_string(col) + "R";
}

}  // namespace

TEST_CASE("term/capability_probe: 内置探针集覆盖 1.5.7 的七类") {
    const std::span<const ProbeCluster> probes = probe_clusters();
    REQUIRE(probes.size() == 7);
    const char* expected[] = {"ascii", "cjk", "emoji-zwj", "flag", "vs16", "skin-tone", "combining"};
    for (std::size_t i = 0; i < probes.size(); ++i) {
        CHECK(probes[i].name == expected[i]);
        CHECK_FALSE(probes[i].codepoints.empty());
    }
    // 静态存储：重复取到的是同一份地址，调用方不必持有所有权。
    CHECK(probe_clusters().data() == probes.data());
}

TEST_CASE("term/capability_probe: 探测序列=CHA+簇内容+CPR") {
    const std::span<const ProbeCluster> probes = probe_clusters();
    const std::string seq = probe_sequence(probes.subspan(0, 1), 5);
    // 先 CHA 到 5 列，再写 'A'，最后发 CPR 查询。
    CHECK(seq == "\x1b[5GA\x1b[6n");

    // CJK 必须按 UTF-8 写出去（中 = E4 B8 AD），否则终端收到的不是同一个字。
    const std::string cjk = probe_sequence(probes.subspan(1, 1));
    CHECK(cjk == "\x1b[1G\xE4\xB8\xAD\x1b[6n");

    // 每个簇各带一个 CPR：7 个簇就是 7 次查询。
    const std::string all = probe_sequence(probes);
    std::size_t queries = 0;
    for (std::size_t pos = all.find("\x1b[6n"); pos != std::string::npos;
         pos = all.find("\x1b[6n", pos + 1)) {
        ++queries;
    }
    CHECK(queries == probes.size());

    // start_column = 0 被夹到 1（0 列非法）。
    CHECK(probe_sequence(probes.subspan(0, 1), 0) == "\x1b[1GA\x1b[6n");
}

TEST_CASE("term/capability_probe: CPR 解析容忍噪声、拒绝畸形") {
    std::vector<CursorPosition> none = parse_position_reports("hello world");
    CHECK(none.empty());
    CHECK(parse_position_reports("").empty());

    const auto one = parse_position_reports("\x1b[12;5R");
    REQUIRE(one.size() == 1);
    CHECK(one[0].row == 12);
    CHECK(one[0].col == 5);

    // 前后有杂音也要正确抽出（终端可能回显/夹带别的序列）。
    const auto noisy = parse_position_reports(std::string("abc") + cpr(1, 2) + "xyz" + cpr(3, 4));
    REQUIRE(noisy.size() == 2);
    CHECK(noisy[0].col == 2);
    CHECK(noisy[1].col == 4);

    // 畸形：缺 ESC、缺 '['、缺分号、缺 R、行列号为 0 —— 一律跳过而不是产出假坐标。
    CHECK(parse_position_reports("12;5R").empty());
    // 相邻字面量断开十六进制转义：直接写 "\x1b12..." 会把 1b1 当成一个转义，clang 报错。
    CHECK(parse_position_reports("\x1b" "12;5R").empty());
    CHECK(parse_position_reports("\x1b[12R").empty());
    CHECK(parse_position_reports("\x1b[12;5").empty());
    CHECK(parse_position_reports("\x1b[0;5R").empty());
    CHECK(parse_position_reports("\x1b[12;0R").empty());
    // 数字溢出同样跳过（防止把 999999 截断成合法值）。
    CHECK(parse_position_reports("\x1b[99999999;5R").empty());
}

TEST_CASE("term/capability_probe: 列差换格宽，退化情形返回未知") {
    CHECK(width_from_columns(1, 2) == 1);
    CHECK(width_from_columns(1, 3) == 2);
    CHECK(width_from_columns(4, 4) == 0);   // 零宽簇
    CHECK(width_from_columns(4, 1) == 0);   // 光标倒退：不可信
    CHECK(width_from_columns(1, 60) == 0);  // 差太远：多半是应答错配/折行
    CHECK(width_from_columns(0, 5) == 0);   // 起点非法
}

TEST_CASE("term/capability_probe: 完整探测按应答顺序回填格宽") {
    FakeTty tty;
    // 七类探针的"真值"：A=1, 中=2, ZWJ=2, 旗标=2, ❤️=2, 肤色=2, é=1
    const std::vector<std::uint8_t> truth{1, 2, 2, 2, 2, 2, 1};
    std::uint16_t col = 1;
    for (std::uint8_t w : truth) {
        col = static_cast<std::uint16_t>(col + w);
        tty.reply += cpr(1, col);
        col = 1;
    }

    const std::vector<std::uint8_t> measured = run_probe(io_for(tty), probe_clusters(), 1, 10);
    REQUIRE(measured.size() == truth.size());
    for (std::size_t i = 0; i < truth.size(); ++i) {
        CHECK(measured[i] == truth[i]);
    }
    // 探测序列真的写出去了（EPC 之前先 CHA 到 1 列）。
    CHECK(tty.written.rfind("\x1b[1G", 0) == 0);
}

TEST_CASE("term/capability_probe: 无应答 / 写失败 / 无效 IO 都退化成 0") {
    // 1) 终端不支持 CPR：一次都不回 → 全部未知，但不阻塞（read 立刻返回 0）。
    FakeTty silent;
    const std::vector<std::uint8_t> none = run_probe(io_for(silent), probe_clusters(), 1, 0);
    REQUIRE(none.size() == probe_clusters().size());
    for (std::uint8_t w : none) {
        CHECK(w == 0);
    }

    // 2) 写失败：不进入读循环。
    FakeTty broken;
    broken.fail_write = true;
    const std::vector<std::uint8_t> failed = run_probe(io_for(broken), probe_clusters());
    for (std::uint8_t w : failed) {
        CHECK(w == 0);
    }

    // 3) 非交互环境（重定向）：IO 无效，直接返回空结论，不抛不崩。
    CHECK(run_probe(ProbeIo{}, probe_clusters()).size() == probe_clusters().size());

    // 4) 空探针集不产生任何动作。
    CHECK(run_probe(io_for(silent), std::span<const ProbeCluster>()).empty());
}

TEST_CASE("term/capability_probe: 应答数量少于探针数时只回填测到的部分") {
    FakeTty tty;
    // 只回了两个：A 写到列 2（宽 1），中 写到列 3（宽 2）。
    tty.reply = cpr(1, 2) + cpr(1, 3);
    const std::vector<std::uint8_t> measured = run_probe(io_for(tty), probe_clusters(), 1, 5);
    REQUIRE(measured.size() == probe_clusters().size());
    CHECK(measured[0] == 1);
    CHECK(measured[1] == 2);
    for (std::size_t i = 2; i < measured.size(); ++i) {
        CHECK(measured[i] == 0);
    }
}

TEST_CASE("term/capability_probe: 实测缓存按（终端,程序,字体,字号）隔离") {
    WidthProbeCache cache;
    ProbeKey key;
    key.terminal = "xterm-256color";
    key.program = "WindowsTerminal";
    key.font_family = "Cascadia Mono";
    key.font_px = 14;

    CHECK_FALSE(cache.has(key));
    CHECK(cache.lookup(key, "cjk") == 0);
    CHECK(cache.size() == 0);

    cache.remember(key, "cjk", 1);
    CHECK(cache.has(key));
    CHECK(cache.lookup(key, "cjk") == 1);
    CHECK(cache.lookup(key, "emoji-zwj") == 0);
    CHECK(cache.size() == 1);

    // 换字号必须重新探测：同一终端不同字号下 emoji 宽度可以不同。
    ProbeKey bigger = key;
    bigger.font_px = 20;
    CHECK_FALSE(cache.has(bigger));
    CHECK(cache.lookup(bigger, "cjk") == 0);

    // 换字体同理。
    ProbeKey other_font = key;
    other_font.font_family = "Consolas";
    CHECK(cache.lookup(other_font, "cjk") == 0);

    // 批量回填与单条口径一致。
    const std::vector<std::uint8_t> widths{1, 2, 2};
    cache.remember_all(bigger, probe_clusters().subspan(0, widths.size()), widths);
    CHECK(cache.lookup(bigger, "ascii") == 1);
    CHECK(cache.lookup(bigger, "cjk") == 2);
    CHECK(cache.lookup(bigger, "emoji-zwj") == 2);
    CHECK(cache.size() == 2);

    cache.clear();
    CHECK_FALSE(cache.has(key));
    CHECK(cache.size() == 0);
}

TEST_CASE("term/capability_probe: 缓存键编码互不碰撞") {
    ProbeKey a;
    a.terminal = "x";
    a.program = "y";
    a.font_family = "z";
    a.font_px = 12;

    ProbeKey b = a;
    b.font_px = 13;
    CHECK(encode_probe_key(a) != encode_probe_key(b));

    // 分隔符防止字段拼接产生同一个键（"ab"+"c" 与 "a"+"bc"）。
    ProbeKey c;
    c.terminal = "ab";
    c.program = "c";
    ProbeKey d;
    d.terminal = "a";
    d.program = "bc";
    CHECK(encode_probe_key(c) != encode_probe_key(d));
}
