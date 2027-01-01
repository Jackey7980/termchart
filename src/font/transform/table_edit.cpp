// table_edit.cpp —— L06 字体写侧：表级编辑（P6）
//
// 薄封装：load_face/save_face 复用 read_tables/write_sfnt；rename_family 做唯一
// 的表内改写（name 表 format 0）。不引入第二套解析。
#include "termchart/font/transform/table_edit.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "src/font/transform/sfnt_builders.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"

namespace termchart::font::transform {

namespace {

using detail::put16;
using detail::read_be16;

constexpr std::uint32_t kNameTag = font_tag("name");

/// name 表记录（字符串按记录内偏移截取后的原始字节）。
struct NameRecord {
    std::uint16_t platform_id = 0;
    std::uint16_t encoding_id = 0;
    std::uint16_t language_id = 0;
    std::uint16_t name_id = 0;
    std::vector<std::uint8_t> bytes{};
};

[[nodiscard]] bool is_unicode_platform(std::uint16_t platform) noexcept {
    return platform == 0 || platform == 3;
}

/// ASCII 编码（platform 1）：非 ASCII 字符以 '?' 记入。
[[nodiscard]] std::vector<std::uint8_t> ascii_encode(std::string_view text) {
    std::vector<std::uint8_t> out;
    out.reserve(text.size());
    for (const char ch : text) {
        const auto c = static_cast<unsigned char>(ch);
        out.push_back(c < 0x80u ? c : static_cast<std::uint8_t>('?'));
    }
    return out;
}

/// PostScript 名安全化：非 ASCII/空白/控制字符 → '-'；折叠连续 '-'；
/// 截断至 63 字符；空结果回退 "TermChart"。
[[nodiscard]] std::string ps_sanitize(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const char ch : text) {
        const auto c = static_cast<unsigned char>(ch);
        const bool ok = c > 0x20u && c < 0x7Fu && c != '[' && c != ']' && c != '(' &&
                        c != ')' && c != '{' && c != '}' && c != '<' && c != '>' &&
                        c != '%' && c != '/' && c != '\\';
        if (ok) {
            out.push_back(ch);
        } else if (!out.empty() && out.back() != '-') {
            out.push_back('-');
        }
    }
    while (!out.empty() && out.back() == '-') {
        out.pop_back();
    }
    if (out.size() > 63) {
        out.resize(63);
    }
    if (out.empty()) {
        out = "TermChart";
    }
    return out;
}

/// 按 (platformID, platEncID, langID, nameID) 稳定排序比较器。
[[nodiscard]] bool record_less(const NameRecord& a, const NameRecord& b) noexcept {
    if (a.platform_id != b.platform_id) return a.platform_id < b.platform_id;
    if (a.encoding_id != b.encoding_id) return a.encoding_id < b.encoding_id;
    if (a.language_id != b.language_id) return a.language_id < b.language_id;
    return a.name_id < b.name_id;
}

/// 把记录列表重编码为 name 表字节（format 0；字符串区紧跟记录区）。
[[nodiscard]] std::vector<std::uint8_t> encode_name_table(
    const std::vector<NameRecord>& records) {
    std::vector<std::uint8_t> out;
    const std::size_t count = records.size();
    const std::size_t string_off = 6 + 12 * count;
    put16(out, 0);  // format
    put16(out, static_cast<std::uint32_t>(count));
    put16(out, static_cast<std::uint32_t>(string_off));
    std::size_t off = 0;
    for (const NameRecord& r : records) {
        put16(out, r.platform_id);
        put16(out, r.encoding_id);
        put16(out, r.language_id);
        put16(out, r.name_id);
        put16(out, static_cast<std::uint32_t>(r.bytes.size()));
        put16(out, static_cast<std::uint32_t>(off));
        off += r.bytes.size();
    }
    for (const NameRecord& r : records) {
        out.insert(out.end(), r.bytes.begin(), r.bytes.end());
    }
    return out;
}

/// 解析 name 表（format 0）；损坏返回 false（err 置 ParseError）。
[[nodiscard]] bool parse_name_table(const std::vector<std::uint8_t>& data,
                                    std::vector<NameRecord>& records,
                                    ErrorCode& err) noexcept {
    if (data.size() < 6) {
        err = ErrorCode::ParseError;
        return false;
    }
    const std::uint16_t format = read_be16(data.data());
    if (format != 0) {
        err = ErrorCode::ParseError;
        return false;
    }
    const std::uint16_t count = read_be16(data.data() + 2);
    const std::uint16_t string_off = read_be16(data.data() + 4);
    if (static_cast<std::size_t>(string_off) > data.size() ||
        6 + 12u * count > string_off) {
        err = ErrorCode::ParseError;
        return false;
    }
    records.reserve(count);
    for (std::uint16_t i = 0; i < count; ++i) {
        const std::size_t rec = 6 + 12u * i;
        NameRecord r;
        r.platform_id = read_be16(data.data() + rec);
        r.encoding_id = read_be16(data.data() + rec + 2);
        r.language_id = read_be16(data.data() + rec + 4);
        r.name_id = read_be16(data.data() + rec + 6);
        const std::uint16_t len = read_be16(data.data() + rec + 8);
        const std::uint16_t off = read_be16(data.data() + rec + 10);
        const std::size_t abs = static_cast<std::size_t>(string_off) + off;
        if (static_cast<std::size_t>(len) > data.size() - std::min<std::size_t>(abs, data.size()) ||
            abs + len > data.size()) {
            err = ErrorCode::ParseError;
            return false;
        }
        r.bytes.assign(data.begin() + static_cast<std::ptrdiff_t>(abs),
                       data.begin() + static_cast<std::ptrdiff_t>(abs + len));
        records.push_back(std::move(r));
    }
    return true;
}

/// 无 name 表时新建最小 name 表：Windows (3,1) 与 Mac (1,0) 各一组 nameID 1/4/6。
[[nodiscard]] std::vector<std::uint8_t> make_minimal_name_table(std::string_view family,
                                                                bool& utf_ok) {
    bool fam_ok = true;
    bool full_ok = true;
    bool ps_ok = true;
    const std::vector<std::uint8_t> fam_w = detail::to_utf16be_strict(family, fam_ok);
    const std::vector<std::uint8_t> full_w =
        detail::to_utf16be_strict(std::string(family) + " Regular", full_ok);
    const std::vector<std::uint8_t> ps_w =
        detail::to_utf16be_strict(ps_sanitize(family), ps_ok);
    utf_ok = fam_ok && full_ok && ps_ok;
    const std::vector<std::uint8_t> fam_a = ascii_encode(family);
    const std::vector<std::uint8_t> full_a = ascii_encode(std::string(family) + " Regular");
    const std::vector<std::uint8_t> ps_a = ascii_encode(ps_sanitize(family));
    std::vector<NameRecord> records;
    for (const std::uint16_t id : {1u, 4u, 6u}) {
        const std::vector<std::uint8_t>& w = id == 1 ? fam_w : (id == 4 ? full_w : ps_w);
        const std::vector<std::uint8_t>& a = id == 1 ? fam_a : (id == 4 ? full_a : ps_a);
        records.push_back(NameRecord{3, 1, 0x0409u, id, w});
        records.push_back(NameRecord{1, 0, 0, id, a});
    }
    std::stable_sort(records.begin(), records.end(), record_less);
    return encode_name_table(records);
}

/// 校验 UTF-8 合法性（复用 sfnt_builders 的严格转换，丢弃结果）。
[[nodiscard]] bool valid_utf8(std::string_view text) noexcept {
    bool ok = true;
    static_cast<void>(detail::to_utf16be_strict(text, ok));
    return ok;
}

/// 提取记录文本（platform 0/3 按 UTF-16BE 解码，platform 1 按 ASCII，其余原样
/// Latin-1 展开为 UTF-8），失败返回空串。
[[nodiscard]] std::string record_text(const NameRecord& r) {
    if (is_unicode_platform(r.platform_id)) {
        bool ok = true;
        const std::string text = detail::from_utf16be(r.bytes.data(), r.bytes.size(), ok);
        return ok ? text : std::string{};
    }
    std::string text;
    text.reserve(r.bytes.size());
    for (const std::uint8_t b : r.bytes) {
        text.push_back(static_cast<char>(b));
    }
    return text;
}

/// 把文本按记录平台编码为字符串字节。
[[nodiscard]] std::vector<std::uint8_t> encode_record_text(const NameRecord& r,
                                                           std::string_view text) {
    if (is_unicode_platform(r.platform_id)) {
        bool ok = true;
        std::vector<std::uint8_t> bytes = detail::to_utf16be_strict(text, ok);
        if (!ok) {
            bytes = ascii_encode(text);
        }
        return bytes;
    }
    if (r.platform_id == 1) {
        return ascii_encode(text);
    }
    return r.bytes;
}

}  // namespace

Result<SfntFace> load_face(const std::uint8_t* data, std::size_t size,
                           std::uint32_t face_index) noexcept {
    SfntFace face;
    const auto tables = read_tables(data, size, face_index, &face.flavor);
    if (!tables) {
        return Unexpected<ErrorCode>(tables.error());
    }
    face.tables = std::move(*tables);
    return face;
}

Result<std::vector<std::uint8_t>> save_face(const SfntFace& face,
                                            const SfntWriteOptions& options) noexcept {
    return write_sfnt(face.flavor, face.tables, options);
}

const SfntTable* find_table(const SfntFace& face, std::uint32_t tag) noexcept {
    return detail::find_src_table(face.tables, tag);
}

Status replace_table(SfntFace& face, std::uint32_t tag, std::vector<std::uint8_t> bytes) noexcept {
    if (tag == 0 || bytes.empty()) {
        return ErrorCode::InvalidArgument;
    }
    std::size_t hits = 0;
    std::size_t at = face.tables.size();
    for (std::size_t i = 0; i < face.tables.size(); ++i) {
        if (face.tables[i].tag == tag) {
            ++hits;
            at = i;
        }
    }
    if (hits > 1) {
        return ErrorCode::ParseError;
    }
    if (hits == 1) {
        face.tables[at].data = std::move(bytes);
        return ErrorCode::Ok;
    }
    face.tables.push_back(SfntTable{tag, std::move(bytes)});
    return ErrorCode::Ok;
}

Status remove_table(SfntFace& face, std::uint32_t tag) noexcept {
    std::size_t hits = 0;
    for (const SfntTable& t : face.tables) {
        if (t.tag == tag) {
            ++hits;
        }
    }
    if (hits > 1) {
        return ErrorCode::ParseError;
    }
    if (hits == 0) {
        return ErrorCode::InvalidArgument;
    }
    face.tables.erase(std::remove_if(face.tables.begin(), face.tables.end(),
                                     [tag](const SfntTable& t) { return t.tag == tag; }),
                      face.tables.end());
    return ErrorCode::Ok;
}

Status rename_family(SfntFace& face, std::string_view family) noexcept {
    if (family.empty() || !valid_utf8(family)) {
        return ErrorCode::InvalidArgument;
    }
    const SfntTable* src = detail::find_src_table(face.tables, kNameTag);
    if (src == nullptr) {
        bool ok = true;
        std::vector<std::uint8_t> fresh = make_minimal_name_table(family, ok);
        if (!ok) {
            return ErrorCode::InvalidArgument;
        }
        return replace_table(face, kNameTag, std::move(fresh));
    }

    std::vector<NameRecord> records;
    ErrorCode err = ErrorCode::Ok;
    if (!parse_name_table(src->data, records, err)) {
        return err;
    }

    // 现有 subfamily（nameID 2 或 17 的首条 Unicode/ASCII 记录），缺省 Regular。
    std::string subfamily = "Regular";
    for (const NameRecord& r : records) {
        if (r.name_id != 2 && r.name_id != 17) {
            continue;
        }
        std::string text = record_text(r);
        if (!text.empty()) {
            subfamily = std::move(text);
            break;
        }
    }
    const std::string full = std::string(family) + " " + subfamily;
    const std::string ps =
        ps_sanitize(family) + "-" + ps_sanitize(subfamily);
    const std::string ps_final = ps.size() > 63 + 1 + 63 ? ps.substr(0, 127) : ps;

    for (NameRecord& r : records) {
        const bool replace = r.name_id == 1 || r.name_id == 16 || r.name_id == 4 ||
                             r.name_id == 6;
        if (!replace) {
            continue;
        }
        // 只改写 Unicode / Mac 平台记录；其余平台记录原样保留（不做猜测编码）。
        if (!is_unicode_platform(r.platform_id) && r.platform_id != 1) {
            continue;
        }
        std::string_view text = family;
        if (r.name_id == 4) {
            text = full;
        } else if (r.name_id == 6) {
            text = ps_final;
        }
        r.bytes = encode_record_text(r, text);
    }

    // 缺失的家族记录（nameID 1/4/6）补建 Windows (3,1) 与 Mac (1,0) 两组——
    // rename 的语义是"改完之后家族相关记录一定存在"，而不是只改碰巧存在的那些。
    const auto has_id = [&records](std::uint16_t id) {
        return std::any_of(records.begin(), records.end(),
                           [id](const NameRecord& r) { return r.name_id == id; });
    };
    const auto push_new = [&](std::uint16_t id, std::string_view text) {
        bool ok = true;
        const std::vector<std::uint8_t> utf16 = detail::to_utf16be_strict(text, ok);
        if (!ok) {
            return;
        }
        records.push_back(NameRecord{3, 1, 0x0409u, id, utf16});
        records.push_back(NameRecord{1, 0, 0, id, ascii_encode(text)});
    };
    if (!has_id(1)) {
        push_new(1, family);
    }
    if (!has_id(4)) {
        push_new(4, full);
    }
    if (!has_id(6)) {
        push_new(6, ps_final);
    }

    std::stable_sort(records.begin(), records.end(), record_less);
    return replace_table(face, kNameTag, encode_name_table(records));
}

}  // namespace termchart::font::transform
