// font_validate.cpp —— 字体结构校验（sfnt/TTC/WOFF/WOFF2）
#include "termchart/font/transform/font_validate.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/woff2_font.hpp"
#include "src/font/parse/woff_font.hpp"
#include "src/font/parse/zlib_inflate.hpp"

namespace termchart::font::transform {
namespace {

constexpr std::uint32_t kTagCmap = 0x636D6170u;
constexpr std::uint32_t kTagHead = 0x68656164u;
constexpr std::uint32_t kTagHhea = 0x68686561u;
constexpr std::uint32_t kTagHmtx = 0x686D7478u;
constexpr std::uint32_t kTagMaxp = 0x6D617870u;
constexpr std::uint32_t kTagName = 0x6E616D65u;
constexpr std::uint32_t kTagOs2 = 0x4F532F32u;
constexpr std::uint32_t kTagPost = 0x706F7374u;
constexpr std::uint32_t kTagGlyf = 0x676C7966u;
constexpr std::uint32_t kTagLoca = 0x6C6F6361u;
constexpr std::uint32_t kTagCff = 0x43464620u;
constexpr std::uint32_t kTagCff2 = 0x43464632u;
constexpr std::uint32_t kTagTtcf = 0x74746366u;
constexpr std::uint32_t kWoff1 = 0x774F4646u;
constexpr std::uint32_t kWoff2 = 0x774F4632u;

std::uint16_t rd16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::uint32_t rd32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

std::string hex32(std::uint32_t value) {
    static const char* kHex = "0123456789ABCDEF";
    std::string hex = "0x";
    for (int i = 7; i >= 0; --i) {
        hex.push_back(kHex[(value >> (i * 4)) & 0xFu]);
    }
    return hex;
}

std::string describe_tag(std::uint32_t tag) {
    bool printable = true;
    char buf[8] = {'\'', 0, 0, 0, 0, '\'', 0, 0};
    for (int i = 0; i < 4; ++i) {
        const std::uint8_t c = static_cast<std::uint8_t>((tag >> (8 * (3 - i))) & 0xFF);
        if (c < 0x20 || c > 0x7E) {
            printable = false;
            break;
        }
        buf[1 + i] = static_cast<char>(c);
    }
    return printable ? std::string(buf) : hex32(tag);
}

std::uint32_t sum32(const std::uint8_t* data, std::size_t len) noexcept {
    std::uint32_t sum = 0;
    std::size_t pos = 0;
    while (pos + 4 <= len) {
        sum += rd32(data + pos);
        pos += 4;
    }
    if (pos < len) {
        std::uint8_t tail[4] = {0, 0, 0, 0};
        for (std::size_t i = 0; pos + i < len; ++i) {
            tail[i] = data[pos + i];
        }
        sum += rd32(tail);
    }
    return sum;
}

void add(std::vector<FontIssue>& issues, FontIssueSeverity severity, std::uint32_t tag,
         std::string message) {
    FontIssue issue;
    issue.severity = severity;
    issue.table_tag = tag;
    issue.message = std::move(message);
    issues.push_back(std::move(issue));
}

using TableMap = std::map<std::uint32_t, std::vector<std::uint8_t>>;

const std::vector<std::uint8_t>* find_table(const TableMap& tables, std::uint32_t tag) noexcept {
    const auto it = tables.find(tag);
    return it == tables.end() ? nullptr : &it->second;
}

void validate_cmap_structure(const std::vector<std::uint8_t>& data,
                             std::vector<FontIssue>& issues) {
    if (data.size() < 4) {
        add(issues, FontIssueSeverity::Error, kTagCmap, "cmap 表长度不足 4 字节");
        return;
    }
    if (rd16(data.data()) != 0) {
        add(issues, FontIssueSeverity::Error, kTagCmap, "cmap 版本号不是 0");
    }
    const std::size_t count = rd16(data.data() + 2);
    if (count == 0) {
        add(issues, FontIssueSeverity::Error, kTagCmap, "cmap 子表数量为 0");
        return;
    }
    if (4 + 8 * count > data.size()) {
        add(issues, FontIssueSeverity::Error, kTagCmap, "cmap 编码记录越界");
        return;
    }
    bool has_unicode = false;
    for (std::size_t i = 0; i < count; ++i) {
        const std::uint8_t* rec = data.data() + 4 + 8 * i;
        const std::uint16_t platform = rd16(rec);
        const std::uint16_t encoding = rd16(rec + 2);
        const std::uint32_t offset = rd32(rec + 4);
        if ((platform == 0) || (platform == 3 && (encoding == 1 || encoding == 10))) {
            has_unicode = true;
        }
        if (offset > data.size() || data.size() - offset < 2) {
            add(issues, FontIssueSeverity::Error, kTagCmap,
                "cmap 子表偏移越界（platform=" + std::to_string(platform) +
                    " encoding=" + std::to_string(encoding) + "）");
            continue;
        }
        const std::uint16_t format = rd16(data.data() + offset);
        std::uint64_t sub_len = 0;
        const std::size_t avail = data.size() - offset;
        if (format == 0 || format == 2 || format == 4 || format == 6) {
            if (avail < 4) {
                add(issues, FontIssueSeverity::Error, kTagCmap,
                    "cmap format " + std::to_string(format) + " 子表头越界");
                continue;
            }
            sub_len = rd16(data.data() + offset + 2);
        } else if (format == 8 || format == 10 || format == 12 || format == 13) {
            if (avail < 8) {
                add(issues, FontIssueSeverity::Error, kTagCmap,
                    "cmap format " + std::to_string(format) + " 子表头越界");
                continue;
            }
            sub_len = rd32(data.data() + offset + 4);
        } else if (format == 14) {
            if (avail < 6) {
                add(issues, FontIssueSeverity::Error, kTagCmap, "cmap format 14 子表头越界");
                continue;
            }
            sub_len = rd32(data.data() + offset + 2);
        } else {
            add(issues, FontIssueSeverity::Warning, kTagCmap,
                "cmap 子表使用了未识别的 format " + std::to_string(format));
            continue;
        }
        if (sub_len < 4 || sub_len > avail) {
            add(issues, FontIssueSeverity::Error, kTagCmap,
                "cmap format " + std::to_string(format) + " 子表长度越界（声明 " +
                    std::to_string(sub_len) + "，可用 " + std::to_string(avail) + "）");
        }
    }
    if (!has_unicode) {
        add(issues, FontIssueSeverity::Warning, kTagCmap, "cmap 未包含 Unicode 子表");
    }
}

void validate_name_structure(const std::vector<std::uint8_t>& data,
                             std::vector<FontIssue>& issues) {
    if (data.size() < 6) {
        add(issues, FontIssueSeverity::Error, kTagName, "name 表长度不足 6 字节");
        return;
    }
    const std::uint16_t format = rd16(data.data());
    if (format != 0 && format != 1) {
        add(issues, FontIssueSeverity::Error, kTagName, "name 表版本号非法");
    }
    const std::size_t count = rd16(data.data() + 2);
    const std::size_t storage = rd16(data.data() + 4);
    if (6 + 12 * count > data.size()) {
        add(issues, FontIssueSeverity::Error, kTagName, "name 记录区越界");
        return;
    }
    if (storage < 6 + 12 * count || storage > data.size()) {
        add(issues, FontIssueSeverity::Error, kTagName, "name 字符串区偏移越界");
        return;
    }
    for (std::size_t i = 0; i < count; ++i) {
        const std::uint8_t* rec = data.data() + 6 + 12 * i;
        const std::size_t len = rd16(rec + 8);
        const std::size_t off = rd16(rec + 10);
        if (storage + off + len > data.size()) {
            add(issues, FontIssueSeverity::Error, kTagName,
                "name 记录 " + std::to_string(i) + " 的字符串越界");
            return;
        }
    }
    if (format == 1) {
        const std::size_t lang_start = 6 + 12 * count;
        if (lang_start + 2 > data.size()) {
            add(issues, FontIssueSeverity::Error, kTagName, "name format 1 语言标签区越界");
            return;
        }
        const std::size_t lang_count = rd16(data.data() + lang_start);
        if (lang_start + 2 + 4 * lang_count > storage) {
            add(issues, FontIssueSeverity::Error, kTagName, "name format 1 语言标签记录越界");
        }
    }
}

void validate_tables(const TableMap& tables, std::uint32_t flavor,
                     std::vector<FontIssue>& issues) {
    const bool tt_outline = flavor == 0x00010000u || flavor == 0x74727565u || flavor == 0x74797031u;
    const bool cff_outline = flavor == 0x4F54544Fu;
    const std::uint32_t required_common[] = {kTagCmap, kTagHead, kTagHhea, kTagHmtx,
                                             kTagMaxp, kTagName, kTagOs2,  kTagPost};
    for (std::uint32_t tag : required_common) {
        if (find_table(tables, tag) == nullptr) {
            add(issues, FontIssueSeverity::Error, tag, "缺少必需表 " + describe_tag(tag));
        }
    }
    if (tt_outline) {
        for (std::uint32_t tag : {kTagGlyf, kTagLoca}) {
            if (find_table(tables, tag) == nullptr) {
                add(issues, FontIssueSeverity::Error, tag,
                    "TrueType 轮廓缺少必需表 " + describe_tag(tag));
            }
        }
    } else if (cff_outline) {
        if (find_table(tables, kTagCff) == nullptr && find_table(tables, kTagCff2) == nullptr) {
            add(issues, FontIssueSeverity::Error, kTagCff, "OTTO 字体缺少 CFF/CFF2 表");
        }
    }

    std::uint16_t num_glyphs = 0;
    std::uint16_t num_hmetrics = 0;
    bool has_head = false;
    bool has_maxp = false;
    bool has_hhea = false;
    int loc_format = -1;

    if (const auto* head = find_table(tables, kTagHead)) {
        if (head->size() < 54) {
            add(issues, FontIssueSeverity::Error, kTagHead,
                "head 表长度不足 54 字节（实际 " + std::to_string(head->size()) + "）");
        } else {
            has_head = true;
            if (rd32(head->data() + 12) != 0x5F0F3CF5u) {
                add(issues, FontIssueSeverity::Error, kTagHead, "head.magicNumber 错误");
            }
            const std::uint16_t upem = rd16(head->data() + 18);
            if (upem < 16 || upem > 16384) {
                add(issues, FontIssueSeverity::Error, kTagHead,
                    "head.unitsPerEm 超出 [16,16384]（实际 " + std::to_string(upem) + "）");
            }
            loc_format = rd16(head->data() + 50);
            if (loc_format != 0 && loc_format != 1) {
                add(issues, FontIssueSeverity::Error, kTagHead,
                    "head.indexToLocFormat 非法（实际 " + std::to_string(loc_format) + "）");
                loc_format = -1;
            }
        }
    }

    if (const auto* maxp = find_table(tables, kTagMaxp)) {
        if (maxp->size() < 6) {
            add(issues, FontIssueSeverity::Error, kTagMaxp, "maxp 表长度不足 6 字节");
        } else {
            has_maxp = true;
            const std::uint32_t version = rd32(maxp->data());
            num_glyphs = rd16(maxp->data() + 4);
            if (version == 0x00010000u && maxp->size() < 32) {
                add(issues, FontIssueSeverity::Warning, kTagMaxp, "maxp v1.0 表长度不足 32 字节");
            } else if (version != 0x00010000u && version != 0x00005000u) {
                add(issues, FontIssueSeverity::Warning, kTagMaxp, "maxp 版本未知");
            }
            if (num_glyphs == 0) {
                add(issues, FontIssueSeverity::Error, kTagMaxp, "maxp.numGlyphs 为 0");
            }
        }
    }

    if (const auto* hhea = find_table(tables, kTagHhea)) {
        if (hhea->size() < 36) {
            add(issues, FontIssueSeverity::Error, kTagHhea, "hhea 表长度不足 36 字节");
        } else {
            has_hhea = true;
            num_hmetrics = rd16(hhea->data() + 34);
            if (num_hmetrics == 0) {
                add(issues, FontIssueSeverity::Error, kTagHhea, "hhea.numberOfHMetrics 为 0");
            }
        }
    }

    if (const auto* hmtx = find_table(tables, kTagHmtx)) {
        if (has_maxp && has_hhea && num_hmetrics > 0 && num_hmetrics <= num_glyphs) {
            const std::size_t expected = static_cast<std::size_t>(num_hmetrics) * 4 +
                                         static_cast<std::size_t>(num_glyphs - num_hmetrics) * 2;
            if (hmtx->size() < expected) {
                add(issues, FontIssueSeverity::Error, kTagHmtx,
                    "hmtx 表长度不足（期望至少 " + std::to_string(expected) + "，实际 " +
                        std::to_string(hmtx->size()) + "）");
            } else if (hmtx->size() != expected) {
                add(issues, FontIssueSeverity::Warning, kTagHmtx,
                    "hmtx 表长度与 maxp/hhea 计算值不一致");
            }
        }
    }
    if (has_maxp && has_hhea && num_hmetrics > num_glyphs) {
        add(issues, FontIssueSeverity::Error, kTagHhea,
            "hhea.numberOfHMetrics 大于 maxp.numGlyphs");
    }

    const auto* loca = find_table(tables, kTagLoca);
    const auto* glyf = find_table(tables, kTagGlyf);
    if (loca != nullptr && glyf != nullptr && has_head && has_maxp && loc_format >= 0) {
        const std::size_t entry = loc_format == 0 ? 2u : 4u;
        const std::size_t need = (static_cast<std::size_t>(num_glyphs) + 1u) * entry;
        if (loca->size() < need) {
            add(issues, FontIssueSeverity::Error, kTagLoca,
                "loca 表长度不足（期望至少 " + std::to_string(need) + "，实际 " +
                    std::to_string(loca->size()) + "）");
        } else {
            std::uint32_t prev = 0;
            for (std::uint32_t g = 0; g <= num_glyphs; ++g) {
                const std::uint32_t off =
                    loc_format == 0
                        ? static_cast<std::uint32_t>(rd16(loca->data() + g * 2)) * 2u
                        : rd32(loca->data() + g * 4);
                if (off < prev) {
                    add(issues, FontIssueSeverity::Error, kTagLoca,
                        "loca 偏移非单调（glyph " + std::to_string(g) + "）");
                    break;
                }
                if (static_cast<std::size_t>(off) > glyf->size()) {
                    add(issues, FontIssueSeverity::Error, kTagLoca,
                        "loca 偏移超出 glyf 表范围（glyph " + std::to_string(g) + "）");
                    break;
                }
                prev = off;
            }
        }
    }

    if (const auto* cmap = find_table(tables, kTagCmap)) {
        validate_cmap_structure(*cmap, issues);
    }
    if (const auto* name = find_table(tables, kTagName)) {
        validate_name_structure(*name, issues);
    }
    if (const auto* post = find_table(tables, kTagPost)) {
        if (post->size() < 32) {
            add(issues, FontIssueSeverity::Error, kTagPost, "post 表长度不足 32 字节");
        } else {
            const std::uint32_t v = rd32(post->data());
            if (v != 0x00010000u && v != 0x00020000u && v != 0x00025000u &&
                v != 0x00030000u && v != 0x00040000u) {
                add(issues, FontIssueSeverity::Warning, kTagPost, "post 版本未知");
            }
        }
    }
    if (const auto* os2 = find_table(tables, kTagOs2)) {
        if (os2->size() < 2) {
            add(issues, FontIssueSeverity::Error, kTagOs2, "OS/2 表长度不足 2 字节");
        } else {
            const std::uint16_t version = rd16(os2->data());
            std::size_t min_len = 78;
            if (version == 1) {
                min_len = 86;
            } else if (version == 2 || version == 3 || version == 4) {
                min_len = 96;
            } else if (version == 5) {
                min_len = 100;
            } else if (version > 5) {
                add(issues, FontIssueSeverity::Warning, kTagOs2, "OS/2 版本未知");
            }
            if (os2->size() < min_len) {
                add(issues, FontIssueSeverity::Error, kTagOs2,
                    "OS/2 表长度不足（version " + std::to_string(version) + " 需要 " +
                        std::to_string(min_len) + "，实际 " + std::to_string(os2->size()) + "）");
            }
        }
    }
    if (const auto* cff = find_table(tables, kTagCff)) {
        if (cff->size() < 4) {
            add(issues, FontIssueSeverity::Error, kTagCff, "CFF 表长度不足 4 字节");
        } else if ((*cff)[0] != 1) {
            add(issues, FontIssueSeverity::Error, kTagCff, "CFF 主版本号不是 1");
        }
    }
    if (const auto* cff2 = find_table(tables, kTagCff2)) {
        if (cff2->size() < 5) {
            add(issues, FontIssueSeverity::Error, kTagCff2, "CFF2 表长度不足 5 字节");
        } else if ((*cff2)[0] != 2) {
            add(issues, FontIssueSeverity::Error, kTagCff2, "CFF2 主版本号不是 2");
        }
    }
}

struct RawRecord {
    std::uint32_t tag = 0;
    std::uint32_t checksum = 0;
    std::uint32_t offset = 0;
    std::uint32_t length = 0;
    bool usable = false;
};

std::string face_prefix(bool is_collection, std::uint32_t face_index) {
    if (!is_collection) {
        return {};
    }
    return "face " + std::to_string(face_index) + ": ";
}

void validate_sfnt_face(const std::uint8_t* data, std::size_t size, std::size_t base,
                        std::uint32_t face_index, bool is_collection, bool decoded_woff2,
                        std::vector<FontIssue>& issues) {
    const std::string prefix = face_prefix(is_collection, face_index);
    if (base > size || size - base < 12) {
        add(issues, FontIssueSeverity::Error, 0, prefix + "offset table 越界");
        return;
    }
    const std::uint32_t flavor = rd32(data + base);
    const bool valid_flavor = flavor == 0x00010000u || flavor == 0x74727565u ||
                              flavor == 0x74797031u || flavor == 0x4F54544Fu;
    if (!valid_flavor) {
        add(issues, FontIssueSeverity::Error, 0,
            prefix + "sfnt flavor 非法（" + hex32(flavor) + "）");
    }
    const std::size_t n = rd16(data + base + 4);
    if (n == 0) {
        add(issues, FontIssueSeverity::Error, 0, prefix + "numTables 为 0");
        return;
    }
    const std::size_t dir_size = 12u + 16u * n;
    if (dir_size > size - base) {
        add(issues, FontIssueSeverity::Error, 0, prefix + "表目录越界（numTables=" +
                                                       std::to_string(n) + "）");
        return;
    }
    // searchRange / entrySelector / rangeShift 与 numTables 的一致性。
    std::uint16_t entry_selector = 0;
    std::uint16_t search_range = 16;
    while (static_cast<std::size_t>(search_range) * 2 <= n * 16u) {
        search_range = static_cast<std::uint16_t>(search_range * 2);
        ++entry_selector;
    }
    const std::uint16_t range_shift = static_cast<std::uint16_t>(n * 16u - search_range);
    if (rd16(data + base + 6) != search_range || rd16(data + base + 8) != entry_selector ||
        rd16(data + base + 10) != range_shift) {
        add(issues, FontIssueSeverity::Warning, 0, prefix + "offset table 的 searchRange 参数不符");
    }

    std::vector<RawRecord> records;
    records.reserve(n);
    std::map<std::uint32_t, std::size_t> seen_tags;
    bool sorted = true;
    std::uint32_t prev_tag = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint8_t* rec = data + base + 12 + 16 * i;
        RawRecord r;
        r.tag = rd32(rec);
        r.checksum = rd32(rec + 4);
        r.offset = rd32(rec + 8);
        r.length = rd32(rec + 12);
        if (i > 0 && r.tag <= prev_tag) {
            sorted = false;
        }
        prev_tag = r.tag;
        if (seen_tags.count(r.tag) != 0) {
            add(issues, FontIssueSeverity::Error, r.tag,
                prefix + "表目录中存在重复 tag " + describe_tag(r.tag));
        } else {
            seen_tags.emplace(r.tag, i);
        }
        bool printable = true;
        for (int k = 0; k < 4; ++k) {
            const std::uint8_t c = static_cast<std::uint8_t>((r.tag >> (8 * k)) & 0xFF);
            if (c < 0x20 || c > 0x7E) {
                printable = false;
                break;
            }
        }
        if (!printable) {
            add(issues, FontIssueSeverity::Warning, r.tag,
                prefix + "表 tag 含不可打印字符 " + describe_tag(r.tag));
        }
        if (r.length == 0) {
            add(issues, FontIssueSeverity::Error, r.tag,
                prefix + "表 " + describe_tag(r.tag) + " 长度为 0");
        } else if (r.offset < base + dir_size) {
            add(issues, FontIssueSeverity::Error, r.tag,
                prefix + "表 " + describe_tag(r.tag) + " 偏移与表目录重叠");
        } else if (r.offset > size || static_cast<std::size_t>(r.length) > size - r.offset) {
            add(issues, FontIssueSeverity::Error, r.tag,
                prefix + "表 " + describe_tag(r.tag) + " 数据越界");
        } else {
            if ((r.offset & 3u) != 0) {
                add(issues, FontIssueSeverity::Warning, r.tag,
                    prefix + "表 " + describe_tag(r.tag) + " 偏移未按 4 字节对齐");
            }
            r.usable = true;
        }
        records.push_back(r);
    }
    if (!sorted) {
        add(issues, decoded_woff2 ? FontIssueSeverity::Warning : FontIssueSeverity::Error, 0,
            prefix + "表目录记录未按 tag 严格升序排列");
    }

    // 表数据区间重叠检查（仅对可用记录）。
    std::vector<std::pair<std::uint64_t, std::uint64_t>> spans;
    std::vector<std::uint32_t> span_tags;
    for (const RawRecord& r : records) {
        if (!r.usable) {
            continue;
        }
        spans.emplace_back(r.offset, static_cast<std::uint64_t>(r.offset) + r.length);
        span_tags.push_back(r.tag);
    }
    // 按起点排序（用简单选择序保持与 tag 的对应关系）。
    std::vector<std::size_t> order(spans.size());
    for (std::size_t i = 0; i < order.size(); ++i) {
        order[i] = i;
    }
    std::stable_sort(order.begin(), order.end(),
                     [&spans](std::size_t a, std::size_t b) { return spans[a].first < spans[b].first; });
    for (std::size_t k = 1; k < order.size(); ++k) {
        const auto& a = spans[order[k - 1]];
        const auto& b = spans[order[k]];
        if (b.first < a.second) {
            add(issues, FontIssueSeverity::Error, span_tags[order[k]],
                prefix + "表 " + describe_tag(span_tags[order[k - 1]]) + " 与 " +
                    describe_tag(span_tags[order[k]]) + " 数据区间重叠");
        }
    }

    std::uint32_t dir_sum = sum32(data + base, dir_size);
    TableMap tables;
    bool head_ok = false;
    std::uint32_t head_adjustment = 0;
    for (const RawRecord& r : records) {
        if (!r.usable) {
            continue;
        }
        std::uint32_t cksum = sum32(data + r.offset, r.length);
        if (r.tag == kTagHead && r.length >= 12) {
            head_adjustment = rd32(data + r.offset + 8);
            cksum -= head_adjustment;
            head_ok = true;
        }
        if (cksum != r.checksum) {
            add(issues, FontIssueSeverity::Error, r.tag,
                prefix + "表 " + describe_tag(r.tag) + " 校验和不符（目录 " +
                    hex32(r.checksum) + "，实际 " + hex32(cksum) + "）");
        }
        dir_sum += cksum;
        if (tables.count(r.tag) == 0) {
            tables.emplace(r.tag, std::vector<std::uint8_t>(data + r.offset,
                                                            data + r.offset + r.length));
        }
    }
    if (head_ok) {
        const std::uint32_t expected = 0xB1B0AFBAu - dir_sum;
        if (expected != head_adjustment) {
            add(issues, FontIssueSeverity::Error, kTagHead,
                prefix + "head.checkSumAdjustment 不符（期望 " + hex32(expected) + "，实际 " +
                    hex32(head_adjustment) + "）");
        }
    }

    validate_tables(tables, flavor, issues);

    auto reader = font::parse::detail::SfntReader::open(data, size, face_index);
    if (!reader.has_value()) {
        add(issues, FontIssueSeverity::Error, 0,
            prefix + "解析层无法打开该 face（" + std::to_string(static_cast<int>(reader.error())) +
                " " + std::string(describe(reader.error())) + "）");
    }
}

void validate_ttc(const std::uint8_t* data, std::size_t size, FontValidation& result) {
    std::vector<FontIssue>& issues = result.issues;
    if (size < 12) {
        add(issues, FontIssueSeverity::Error, 0, "TTC 头长度不足 12 字节");
        return;
    }
    const std::uint32_t version = rd32(data + 4);
    if (version != 0x00010000u && version != 0x00020000u) {
        add(issues, FontIssueSeverity::Error, 0, "TTC 版本号非法（应为 1.0 或 2.0）");
    }
    const std::uint32_t num_fonts = rd32(data + 8);
    if (num_fonts == 0) {
        add(issues, FontIssueSeverity::Error, 0, "TTC numFonts 为 0");
        return;
    }
    const std::size_t header_end = 12u + 4u * num_fonts;
    if (header_end > size) {
        add(issues, FontIssueSeverity::Error, 0, "TTC face 偏移数组越界");
        return;
    }
    result.face_count = num_fonts;
    std::vector<std::uint32_t> offsets;
    offsets.reserve(num_fonts);
    std::map<std::uint32_t, std::uint32_t> offset_owner;
    bool all_ot = true;
    for (std::uint32_t i = 0; i < num_fonts; ++i) {
        const std::uint32_t off = rd32(data + 12 + 4 * i);
        const auto dup = offset_owner.find(off);
        if (dup != offset_owner.end()) {
            add(issues, FontIssueSeverity::Error, 0,
                "face " + std::to_string(i) + " 与 face " + std::to_string(dup->second) +
                    " 指向同一个 offset table");
        } else {
            offset_owner.emplace(off, i);
        }
        if (off < header_end || off > size || size - off < 12) {
            add(issues, FontIssueSeverity::Error, 0,
                "face " + std::to_string(i) + " 的 offset table 偏移越界（" +
                    std::to_string(off) + "）");
            continue;
        }
        if (rd32(data + off) != 0x4F54544Fu) {
            all_ot = false;
        }
        offsets.push_back(off);
    }
    result.format = all_ot ? "OTC" : "TTC";
    for (std::uint32_t i = 0; i < offsets.size(); ++i) {
        validate_sfnt_face(data, size, offsets[i], i, true, false, issues);
    }
}

void validate_woff(const std::uint8_t* data, std::size_t size, FontValidation& result) {
    std::vector<FontIssue>& issues = result.issues;
    result.format = "WOFF 1.0";
    result.face_count = 1;
    if (size < 44) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF 头长度不足 44 字节");
        return;
    }
    const std::uint32_t flavor = rd32(data + 4);
    result.format = flavor == 0x4F54544Fu ? "WOFF 1.0 (OpenType-CFF)" : "WOFF 1.0 (TrueType)";
    const std::uint32_t declared_length = rd32(data + 8);
    if (declared_length < 44) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF length 字段小于 44");
    } else if (declared_length > size) {
        add(issues, FontIssueSeverity::Error, 0,
            "WOFF length 字段（" + std::to_string(declared_length) + "）大于实际字节数（" +
                std::to_string(size) + "）");
    } else if (declared_length != size) {
        add(issues, FontIssueSeverity::Warning, 0, "WOFF length 字段与实际字节数不一致");
    }
    const std::size_t n = rd16(data + 12);
    if (n == 0) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF numTables 为 0");
        return;
    }
    if (rd16(data + 14) != 0) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF reserved 字段非 0");
    }
    if (rd32(data + 16) == 0) {
        add(issues, FontIssueSeverity::Warning, 0, "WOFF totalSfntSize 为 0");
    }
    const std::size_t dir_size = 44u + 20u * n;
    if (dir_size > size) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF 表目录越界");
        return;
    }
    TableMap tables;
    std::map<std::uint32_t, std::size_t> seen;
    std::uint32_t prev_tag = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint8_t* rec = data + 44 + 20 * i;
        const std::uint32_t tag = rd32(rec);
        const std::uint32_t offset = rd32(rec + 4);
        const std::uint32_t comp_len = rd32(rec + 8);
        const std::uint32_t orig_len = rd32(rec + 12);
        const std::uint32_t orig_checksum = rd32(rec + 16);
        if (i > 0 && tag <= prev_tag) {
            add(issues, FontIssueSeverity::Error, tag,
                "WOFF 目录记录未按 tag 严格升序（或重复 " + describe_tag(tag) + "）");
        }
        prev_tag = tag;
        if (seen.count(tag) != 0) {
            add(issues, FontIssueSeverity::Error, tag,
                "WOFF 目录存在重复 tag " + describe_tag(tag));
        }
        seen.emplace(tag, i);
        if (comp_len == 0 || orig_len == 0) {
            add(issues, FontIssueSeverity::Error, tag,
                "WOFF 表 " + describe_tag(tag) + " 的 compLength/origLength 为 0");
            continue;
        }
        if (comp_len > orig_len) {
            add(issues, FontIssueSeverity::Error, tag,
                "WOFF 表 " + describe_tag(tag) + " 的 compLength 大于 origLength");
            continue;
        }
        if (offset < dir_size || (offset & 3u) != 0) {
            add(issues, FontIssueSeverity::Error, tag,
                "WOFF 表 " + describe_tag(tag) + " 偏移未对齐或与目录重叠");
            continue;
        }
        if (offset > size || static_cast<std::size_t>(comp_len) > size - offset) {
            add(issues, FontIssueSeverity::Error, tag,
                "WOFF 表 " + describe_tag(tag) + " 压缩数据越界");
            continue;
        }
        std::vector<std::uint8_t> raw;
        if (comp_len == orig_len) {
            raw.assign(data + offset, data + offset + comp_len);
        } else {
            auto inflated = font::parse::detail::zlib_inflate(
                data + offset, comp_len, static_cast<std::size_t>(orig_len));
            if (!inflated.has_value()) {
                add(issues, FontIssueSeverity::Error, tag,
                    "WOFF 表 " + describe_tag(tag) + " zlib 解压失败：" +
                        describe(inflated.error()));
                continue;
            }
            raw = std::move(*inflated);
            if (raw.size() != orig_len) {
                add(issues, FontIssueSeverity::Error, tag,
                    "WOFF 表 " + describe_tag(tag) + " 解压后长度与 origLength 不符（" +
                        std::to_string(raw.size()) + " != " + std::to_string(orig_len) + "）");
                continue;
            }
        }
        std::uint32_t cksum = sum32(raw.data(), raw.size());
        if (tag == kTagHead && raw.size() >= 12) {
            cksum -= rd32(raw.data() + 8);
        }
        if (cksum != orig_checksum) {
            add(issues, FontIssueSeverity::Error, tag,
                "WOFF 表 " + describe_tag(tag) + " origChecksum 不符");
        }
        tables.emplace(tag, std::move(raw));
    }
    validate_tables(tables, flavor, issues);
    auto un = font::parse::detail::unwoff(data, size);
    if (!un.has_value()) {
        add(issues, FontIssueSeverity::Error, 0,
            "WOFF 解包为 sfnt 失败：" + std::string(describe(un.error())));
    } else {
        auto reader = font::parse::detail::SfntReader::open(un->data(), un->size(), 0);
        if (!reader.has_value()) {
            add(issues, FontIssueSeverity::Error, 0,
                "WOFF 解包后的 sfnt 无法被解析层打开：" +
                    std::string(describe(reader.error())));
        }
    }
}

void validate_woff2_inner(const std::uint8_t* data, std::size_t size, FontValidation& result);

void validate_woff2(const std::uint8_t* data, std::size_t size, FontValidation& result) {
    std::vector<FontIssue>& issues = result.issues;
    result.format = "WOFF 2.0";
    result.face_count = 1;
    if (size < 48) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF2 头长度不足 48 字节");
        return;
    }
    const std::uint32_t flavor = rd32(data + 4);
    result.format = flavor == 0x4F54544Fu   ? "WOFF 2.0 (OpenType-CFF)"
                    : flavor == 0x74746366u ? "WOFF 2.0 (Collection)"
                                            : "WOFF 2.0 (TrueType)";
    const std::uint32_t declared_length = rd32(data + 8);
    if (declared_length < 48) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF2 length 字段小于 48");
    } else if (declared_length > size) {
        add(issues, FontIssueSeverity::Error, 0,
            "WOFF2 length 字段(" + std::to_string(declared_length) + ")大于实际字节数(" +
                std::to_string(size) + ")");
    } else if (declared_length != size) {
        add(issues, FontIssueSeverity::Warning, 0, "WOFF2 length 字段与实际字节数不一致");
    }
    if (rd16(data + 12) == 0) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF2 numTables 为 0");
    }
    if (rd16(data + 14) != 0) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF2 reserved 字段非 0");
    }
    if (rd32(data + 16) == 0) {
        add(issues, FontIssueSeverity::Warning, 0, "WOFF2 totalSfntSize 为 0");
    }
    const std::uint32_t total_compressed = rd32(data + 20);
    if (total_compressed == 0 || static_cast<std::size_t>(total_compressed) > size - 48u) {
        add(issues, FontIssueSeverity::Error, 0,
            "WOFF2 totalCompressedSize 非法（" + std::to_string(total_compressed) + "）");
        return;
    }
    const std::uint32_t meta_offset = rd32(data + 24);
    const std::uint32_t meta_length = rd32(data + 28);
    const std::uint32_t meta_orig_length = rd32(data + 32);
    const std::uint32_t priv_offset = rd32(data + 36);
    const std::uint32_t priv_length = rd32(data + 40);
    if ((meta_offset == 0) != (meta_length == 0) || (meta_offset == 0) != (meta_orig_length == 0)) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF2 meta 字段组合不合法");
    }
    if (meta_offset != 0 && (meta_offset > size || meta_length > size - meta_offset)) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF2 meta 区越界");
    }
    if ((priv_offset == 0) != (priv_length == 0)) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF2 priv 字段组合不合法");
    }
    if (priv_offset != 0 && (priv_offset > size || priv_length > size - priv_offset)) {
        add(issues, FontIssueSeverity::Error, 0, "WOFF2 priv 区越界");
    }
    validate_woff2_inner(data, size, result);
}

void validate_woff2_inner(const std::uint8_t* data, std::size_t size, FontValidation& result) {
    auto decoded = font::parse::detail::unwoff2(data, size);
    if (!decoded.has_value()) {
        add(result.issues, FontIssueSeverity::Error, 0,
            "WOFF2 解码失败：" + std::string(describe(decoded.error())));
        return;
    }
    // 解码结果若是 TTC 则校验集合，否则校验单字体；避免重复追加容器级诊断。
    FontValidation inner;
    const std::uint8_t* bytes = decoded->data();
    const std::size_t len = decoded->size();
    if (len >= 4 && rd32(bytes) == kTagTtcf) {
        validate_ttc(bytes, len, inner);
    } else {
        inner.format = "TrueType";
        inner.face_count = 1;
        validate_sfnt_face(bytes, len, 0, 0, false, true, inner.issues);
    }
    // 合并解码后字体的诊断（表级/校验和问题）。
    for (FontIssue& issue : inner.issues) {
        result.issues.push_back(std::move(issue));
    }
}

}  // namespace

FontValidation validate_font(const std::uint8_t* data, std::size_t size) noexcept {
    FontValidation result;
    if (data == nullptr || size < 4) {
        add(result.issues, FontIssueSeverity::Error, 0, "输入为空或长度不足以识别格式");
        result.format = "Unknown";
        result.ok = false;
        return result;
    }
    const std::uint32_t sig = rd32(data);
    if (sig == kWoff1) {
        validate_woff(data, size, result);
    } else if (sig == kWoff2) {
        validate_woff2(data, size, result);
    } else if (sig == kTagTtcf) {
        validate_ttc(data, size, result);
    } else {
        const bool otto = sig == 0x4F54544Fu;
        result.format = otto ? "OpenType-CFF" : "TrueType";
        result.face_count = 1;
        validate_sfnt_face(data, size, 0, 0, false, false, result.issues);
    }
    result.ok = !result.has_errors();
    return result;
}

FontValidation validate_font(const std::vector<std::uint8_t>& bytes) noexcept {
    return validate_font(bytes.data(), bytes.size());
}

std::string format_validation(const FontValidation& result) {
    std::string out;
    for (const FontIssue& issue : result.issues) {
        const char sev = issue.severity == FontIssueSeverity::Error
                             ? 'E'
                             : (issue.severity == FontIssueSeverity::Warning ? 'W' : 'I');
        out.push_back(sev);
        out += " [";
        out += describe_tag(issue.table_tag);
        out += "] ";
        out += issue.message;
        out.push_back('\n');
    }
    return out;
}

}  // namespace termchart::font::transform
