// capability_probe.hpp —— 侧探：宽度以**实测**为准（规格 1.5.8）
//
// 规范表（text_shaping/cluster_width.hpp 的规则 1–6）是"应该多宽"，而终端实际
// 给多宽才决定排版会不会错位。已有能力查询（`term/capability_query.hpp`）问的是
// "支持哪些特性"，**没有**回答"这个 emoji 到底占几格"，所以这里补一条独立通路：
//
//   把探针簇摆在已知列 → 写出去 → CPR（ESC[6n）读回光标列 → 差值即格宽。
//
// 三条工程约束：
//   * 本头无 I/O 副作用：序列生成 / 应答解析 / 列差换算都是纯函数，单测可确定性
//     覆盖（含畸形应答）；真正读写由 `ProbeIo` 注入，默认实现摸 stdin/stdout，
//     测试用内存假 IO。
//   * 结果**带作用域**：键 =（终端名, TERM_PROGRAM, 字体族, 字号）。换字体/换字号
//     必须重新探测——同一终端不同字体下 emoji 宽度可以不同。
//   * 探测不到就返回 0（未知），**不猜**：调用方按"规范表兜底"处理，而不是拿一个
//     编造的宽度当真值（规格 6.29 的 fail-loud 取向）。
#ifndef TERMCHART_TERM_CAPABILITY_PROBE_HPP
#define TERMCHART_TERM_CAPABILITY_PROBE_HPP

#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "termchart/export.hpp"

namespace termchart::term {

// 一个探针簇：名字用于缓存键（ASCII，稳定），码点是实际写出去的内容。
struct ProbeCluster {
    std::string_view name;
    std::span<const char32_t> codepoints;
};

// 内置探针集（1.5.7 表里的七类）：ascii / cjk / emoji-zwj / flag / vs16 /
// skin-tone / combining。返回静态存储，生命周期到进程结束。
[[nodiscard]] TERMCHART_API std::span<const ProbeCluster> probe_clusters() noexcept;

// 探测结果的作用域。字体族为空表示"未知/终端默认字体"。
struct ProbeKey {
    std::string terminal;     // $TERM
    std::string program;      // $TERM_PROGRAM（Windows Terminal / VSCode / iTerm...）
    std::string font_family;  // 配置里的字体族名
    int font_px = 0;          // 字号；0 = 未知

    [[nodiscard]] bool operator==(const ProbeKey& other) const noexcept = default;
};

// 键的稳定编码（公开 static：诊断与测试要能独立算）。
[[nodiscard]] TERMCHART_API std::string encode_probe_key(const ProbeKey& key);

// 光标位置应答（CPR）：ESC [ row ; col R。
struct CursorPosition {
    std::uint16_t row = 0;
    std::uint16_t col = 0;
};

// ---- 纯函数部分 ---------------------------------------------------------

// 生成探测序列：每个簇前先 CHA 回到 start_column，再写簇内容，最后发 CPR 查询。
// start_column 用 1 基列号（CPR 的 col 也是 1 基），要求 >= 1。
[[nodiscard]] TERMCHART_API std::string probe_sequence(std::span<const ProbeCluster> clusters,
                                                       std::uint16_t start_column = 1);

// 解析字节流里**所有** CPR 应答，按出现顺序返回；畸形片段（缺 ESC/'['/';'/'R'、
// 数字溢出、col == 0）被跳过而不是污染结果。
[[nodiscard]] TERMCHART_API std::vector<CursorPosition> parse_position_reports(
    std::string_view bytes) noexcept;

// 列差 → 格宽。0 / 1 / 2 可信；> 2 也接受（某些终端给 emoji 4 格，实测才算数）；
// 倒退或超范围返回 0（未知），由调用方回退到规范表。
[[nodiscard]] TERMCHART_API std::uint8_t width_from_columns(std::uint16_t start_column,
                                                            std::uint16_t reported_column) noexcept;

// ---- I/O 注入 -----------------------------------------------------------

// 极简 I/O 抽象：写成返回实际写入字节数，读返回实际读到字节数（0 = 超时/EOF）。
// 用函数指针而非虚基类，是为了让"真实 tty / 内存缓冲 / 伪终端"三种实现零成本互换。
struct ProbeIo {
    void* ctx = nullptr;
    std::size_t (*write)(void* ctx, const char* data, std::size_t size) = nullptr;
    std::size_t (*read)(void* ctx, char* buffer, std::size_t capacity, int timeout_ms) = nullptr;

    [[nodiscard]] bool valid() const noexcept { return write != nullptr && read != nullptr; }
};

// 真实 stdio 实现（Windows 走控制台 API，POSIX 走 poll+read）。
// 非交互环境（管道/重定向/CI）下应返回 valid() == false 的 IO，调用方据此跳过探测。
[[nodiscard]] TERMCHART_API ProbeIo make_stdio_probe_io();

// 跑一次完整探测：写序列 → 收集应答直到拿到 clusters.size() 个 CPR 或超时。
// 返回与 clusters 等长的格宽表（0 = 未测到）。不做任何缓存。
[[nodiscard]] TERMCHART_API std::vector<std::uint8_t> run_probe(
    const ProbeIo& io, std::span<const ProbeCluster> clusters, std::uint16_t start_column = 1,
    int per_cluster_timeout_ms = 200);

// ---- 实测缓存 -----------------------------------------------------------

// 按 (键, 簇名) 记住实测宽度。进程内单例由调用方持有（不做全局静态单例：
// 多终端/多字体并存的宿主需要各自的作用域）。
class TERMCHART_API WidthProbeCache {
public:
    // 未探测过返回 0。
    [[nodiscard]] std::uint8_t lookup(const ProbeKey& key, std::string_view cluster_name) const;
    void remember(const ProbeKey& key, std::string_view cluster_name, std::uint8_t cell_width);
    void remember_all(const ProbeKey& key, std::span<const ProbeCluster> clusters,
                      std::span<const std::uint8_t> widths);
    [[nodiscard]] bool has(const ProbeKey& key) const;
    void clear() noexcept;
    [[nodiscard]] std::size_t size() const noexcept;

private:
    std::map<std::string, std::unordered_map<std::string, std::uint8_t>> entries_;
};

}  // namespace termchart::term

#endif  // TERMCHART_TERM_CAPABILITY_PROBE_HPP
