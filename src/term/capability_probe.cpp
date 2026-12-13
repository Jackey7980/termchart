// capability_probe.cpp —— 侧探的纯函数部分与实测缓存
#include "termchart/term/capability_probe.hpp"

#include <array>
#include <cstdlib>

#include "termchart/util/utf8.hpp"

namespace termchart::term {
namespace {

// 1.5.7 表的七类探针。码点写在静态数组里，probe_clusters() 只返回 span。
constexpr char32_t kAscii[] = {U'A'};
constexpr char32_t kCjk[] = {U'\u4E2D'};                                   // 中
constexpr char32_t kEmojiZwj[] = {0x1F468u, 0x200Du, 0x1F469u, 0x200Du, 0x1F467u};  // 👨‍👩‍👧
constexpr char32_t kFlag[] = {0x1F1E8u, 0x1F1F3u};                         // 🇨🇳
constexpr char32_t kVs16[] = {0x2764u, 0xFE0Fu};                           // ❤️
constexpr char32_t kSkinTone[] = {0x1F44Du, 0x1F3FDu};                     // 👍🏽
constexpr char32_t kCombining[] = {U'e', 0x0301u};                         // é (分解形式)

constexpr ProbeCluster kProbes[] = {
    {"ascii", std::span<const char32_t>(kAscii)},
    {"cjk", std::span<const char32_t>(kCjk)},
    {"emoji-zwj", std::span<const char32_t>(kEmojiZwj)},
    {"flag", std::span<const char32_t>(kFlag)},
    {"vs16", std::span<const char32_t>(kVs16)},
    {"skin-tone", std::span<const char32_t>(kSkinTone)},
    {"combining", std::span<const char32_t>(kCombining)},
};

bool is_digit(char c) noexcept { return c >= '0' && c <= '9'; }

// CSV 参数解析：从 pos 起读无符号整数，返回是否成功并推进 pos。
bool read_uint(std::string_view text, std::size_t& pos, std::uint32_t& value) noexcept {
    std::size_t digits = 0;
    std::uint32_t acc = 0;
    while (pos < text.size() && is_digit(text[pos])) {
        if (acc > 6553u) {  // 65535 上限，再乘就溢出
            return false;
        }
        acc = acc * 10u + static_cast<std::uint32_t>(text[pos] - '0');
        ++pos;
        ++digits;
    }
    if (digits == 0 || acc > 65535u) {
        return false;
    }
    value = acc;
    return true;
}

}  // namespace

std::span<const ProbeCluster> probe_clusters() noexcept { return std::span<const ProbeCluster>(kProbes); }

std::string encode_probe_key(const ProbeKey& key) {
    std::string out;
    out.reserve(key.terminal.size() + key.program.size() + key.font_family.size() + 16);
    out += key.terminal;
    out += '\x1f';
    out += key.program;
    out += '\x1f';
    out += key.font_family;
    out += '\x1f';
    out += std::to_string(key.font_px);
    return out;
}

std::string probe_sequence(std::span<const ProbeCluster> clusters, std::uint16_t start_column) {
    if (start_column == 0) {
        start_column = 1;
    }
    std::string out;
    out.reserve(clusters.size() * 32);
    for (const ProbeCluster& cluster : clusters) {
        // CHA：把光标放到已知列，这样"写完之后的光标列"只受簇宽影响。
        out += "\x1b[";
        out += std::to_string(start_column);
        out += 'G';
        for (char32_t cp : cluster.codepoints) {
            char buffer[4] = {};
            const std::size_t n = util::encode(cp, buffer);
            out.append(buffer, n);
        }
        // CPR：终端回 ESC [ row ; col R。
        out += "\x1b[6n";
    }
    return out;
}

std::vector<CursorPosition> parse_position_reports(std::string_view bytes) noexcept {
    std::vector<CursorPosition> out;
    std::size_t i = 0;
    while (i < bytes.size()) {
        if (bytes[i] != '\x1b') {
            ++i;
            continue;
        }
        std::size_t pos = i + 1;
        if (pos >= bytes.size() || bytes[pos] != '[') {
            ++i;
            continue;
        }
        ++pos;
        std::uint32_t row = 0;
        if (!read_uint(bytes, pos, row) || pos >= bytes.size() || bytes[pos] != ';') {
            ++i;
            continue;
        }
        ++pos;
        std::uint32_t col = 0;
        if (!read_uint(bytes, pos, col) || pos >= bytes.size() || bytes[pos] != 'R') {
            ++i;
            continue;
        }
        if (row == 0 || col == 0) {  // 0 是非法坐标，宁可跳过也不产生"宽度 -1"
            ++i;
            continue;
        }
        out.push_back(CursorPosition{static_cast<std::uint16_t>(row), static_cast<std::uint16_t>(col)});
        i = pos + 1;
    }
    return out;
}

std::uint8_t width_from_columns(std::uint16_t start_column, std::uint16_t reported_column) noexcept {
    if (start_column == 0 || reported_column < start_column) {
        return 0;
    }
    const std::uint16_t delta = static_cast<std::uint16_t>(reported_column - start_column);
    // 超过 8 格说明终端把光标搬到了别处（折行/滚屏/应答错配），不可信。
    if (delta > 8) {
        return 0;
    }
    return static_cast<std::uint8_t>(delta);
}

std::vector<std::uint8_t> run_probe(const ProbeIo& io, std::span<const ProbeCluster> clusters,
                                    std::uint16_t start_column, int per_cluster_timeout_ms) {
    std::vector<std::uint8_t> widths(clusters.size(), 0);
    if (!io.valid() || clusters.empty()) {
        return widths;
    }
    const std::string sequence = probe_sequence(clusters, start_column);
    if (io.write(io.ctx, sequence.data(), sequence.size()) != sequence.size()) {
        return widths;
    }

    std::string reply;
    reply.reserve(clusters.size() * 8);
    std::array<char, 256> buffer{};
    int idle_rounds = 0;
    // 空转两轮（≈ 2 × timeout）就放弃：真终端应答通常在毫秒级，
    // 无应答的终端（管道/不支持 CPR）不该把调用方卡住。
    while (idle_rounds < 2 && reply.size() < 4096) {
        const std::size_t got = io.read(io.ctx, buffer.data(), buffer.size(), per_cluster_timeout_ms);
        if (got == 0) {
            ++idle_rounds;
            continue;
        }
        idle_rounds = 0;
        reply.append(buffer.data(), got);
        if (parse_position_reports(reply).size() >= clusters.size()) {
            break;
        }
    }

    const std::vector<CursorPosition> reports = parse_position_reports(reply);
    const std::size_t count = reports.size() < clusters.size() ? reports.size() : clusters.size();
    for (std::size_t i = 0; i < count; ++i) {
        widths[i] = width_from_columns(start_column, reports[i].col);
    }
    return widths;
}

std::uint8_t WidthProbeCache::lookup(const ProbeKey& key, std::string_view cluster_name) const {
    const auto entry = entries_.find(encode_probe_key(key));
    if (entry == entries_.end()) {
        return 0;
    }
    const auto item = entry->second.find(std::string(cluster_name));
    if (item == entry->second.end()) {
        return 0;
    }
    return item->second;
}

void WidthProbeCache::remember(const ProbeKey& key, std::string_view cluster_name,
                               std::uint8_t cell_width) {
    entries_[encode_probe_key(key)][std::string(cluster_name)] = cell_width;
}

void WidthProbeCache::remember_all(const ProbeKey& key, std::span<const ProbeCluster> clusters,
                                   std::span<const std::uint8_t> widths) {
    const std::size_t count = widths.size() < clusters.size() ? widths.size() : clusters.size();
    for (std::size_t i = 0; i < count; ++i) {
        remember(key, clusters[i].name, widths[i]);
    }
}

bool WidthProbeCache::has(const ProbeKey& key) const {
    return entries_.find(encode_probe_key(key)) != entries_.end();
}

void WidthProbeCache::clear() noexcept { entries_.clear(); }

std::size_t WidthProbeCache::size() const noexcept { return entries_.size(); }

}  // namespace termchart::term
